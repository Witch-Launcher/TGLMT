// glfw_shim.cpp — xem GLFWShim.h. Phase 1 vanilla boot, A11 tối thiểu.
#include "tglmt/GLFWShim.h"
#include "tglmt/Renderer.h"
#include "tglmt/Context.h"
#include "tglmt/GlProfile.h"
#include "tglmt/gl46.h"
#include "tglmt/gl_context_api.h"
#include "tglmt_buildinfo.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace tglmt {

struct ShimState {
    std::mutex mu;
    std::unique_ptr<Renderer> renderer;
    std::unique_ptr<TGLMT_Window> win;
    std::string backend = "apple";
};

GLFWShim& GLFWShim::Instance() {
    static GLFWShim s;
    return s;
}

namespace {
ShimState& State() {
    static ShimState st;
    return st;
}
} // namespace

TGLMT_Window* GLFWShim::CreateWindow(uint32_t w, uint32_t h, const char* backend, bool depth) {
    auto& st = State();
    std::lock_guard<std::mutex> l(st.mu);
    std::string be = backend ? backend : "apple";
    auto r = std::make_unique<Renderer>();
    // A11: RGBA8Unorm khớp CAMetalLayer.pixelFormat mặc định của launcher.
    // Launcher PHẢI đặt layer.pixelFormat = MTLPixelFormatRGBA8Unorm, nếu không present từ chối.
    if (!r->Init(be, w ? w : 1, h ? h : 1, depth, metal::PixelFormat::RGBA8Unorm))
        return nullptr;
    st.renderer = std::move(r);
    st.backend = be;
    st.win = std::make_unique<TGLMT_Window>();
    st.win->w = w;
    st.win->h = h;
    // BeginFrame ngay để MakeCurrent + default target sẵn cho gl:: đầu tiên
    // (tránh rơi vào fallback Context — đúng quy ước Renderer.h).
    st.renderer->BeginFrame();
    Context::MakeCurrent(&st.renderer->context());
    return st.win.get();
}

void GLFWShim::DestroyWindow(TGLMT_Window*) {
    auto& st = State();
    std::lock_guard<std::mutex> l(st.mu);
    ClearCurrent();
    st.renderer.reset();
    st.win.reset();
}

bool GLFWShim::MakeCurrent(TGLMT_Window* w) {
    auto& st = State();
    if (!w || !st.renderer || st.win.get() != w) return false;
    // Mỗi thread gọi MakeCurrent riêng (thread_local). Launcher serialize bằng mutex ngoài
    // khi chunk thread + render thread xen kẽ (phase 1 đơn context).
    st.renderer->BeginFrame();
    Context::MakeCurrent(&st.renderer->context());
    return true;
}

void GLFWShim::ClearCurrent() {
    Context::MakeCurrent(nullptr);
}

// Trim yêu cầu từ thread khác (iOS memory warning / launcher) — Context là
// thread_local và state GL không reentrant, nên chỉ ghi cờ rồi xử lý ở
// SwapBuffers (render thread). Trễ tối đa 1 frame.
static std::atomic<uint32_t> gTrimRequests{0};

bool GLFWShim::SwapBuffers(TGLMT_Window* w, void* metalLayer) {
    auto& st = State();
    if (!w || !st.renderer || st.win.get() != w) return false;
    Context::MakeCurrent(&st.renderer->context());
    if (gTrimRequests.exchange(0, std::memory_order_relaxed))
        st.renderer->context().TrimCachedMemory();
    // Xả draws NoWait trước present (đúng, không stale trên TBDR A11).
    // IR: flush batch encoder mở trước (nếu không present thiếu hình).
    if (st.renderer->hasRealGPU()) {
        st.renderer->context().FlushPendingEncoder();
        st.renderer->context().FlushAllBufferStaging();
        st.renderer->context().FlushAllTextureStaging();
        // KHÔNG commitAndWait() mỗi frame. Trước đây chờ GPU xong trước khi
        // present ⇒ CPU↔GPU nối tiếp (mất pipeline, tốn ~1 frame input latency,
        // thấy rõ khi lia cam nhanh) và present phải chờ thêm vòng blit.
// Nay chỉ chặn khi số frame đang bay vượt ngân sách (ThrottleGpu). An toàn
    // vì command buffer Metal chạy đúng thứ tự submit trên cùng queue: frame
    // N+1 chỉ ghi FBO 0 sau khi present của frame N đã đọc xong.
        st.renderer->context().ThrottleGpu();
    }
    bool ok = st.renderer->EndFrame(metalLayer);
    if (ok) ++st.renderer->context().appleStats.presentPasses;
    // Chẩn đoán đen màn hình trên máy thật: log counters throttled.
    // drawsEnc < drawsAtt nhiều => pipeline/target rớt ở AppleDrawGL;
    // drawsEnc ~= drawsAtt mà vẫn đen => dữ liệu (vertex/uniform/texture).
    // Treo (không thêm dòng) vs chậm (dt lớn) phân biệt bằng timestamp từng swap
    // đầu + viewport (viewport rỗng => không fragment nào qua).
    // stderr được launcher ghi vào latestlog (dòng [gc] là bằng chứng).
    {
        using clock = std::chrono::steady_clock;
        static uint64_t nSwap = 0;
        static uint64_t pAtt = 0, pEnc = 0;
        static uint64_t pDraw = 0, pClr = 0, pEnd = 0, pStall = 0;
        static clock::time_point pT = clock::now();
        ++nSwap;
        // TGLMT_MEM_EVERY=N: lấy mẫu mem mỗi N frame (mặc định 600). Khi điều
        // tra Jetsam, đặt 60 để có số liệu sát thời điểm chết.
        static const uint64_t kMemEvery = [] {
            const char* e = std::getenv("TGLMT_MEM_EVERY");
            long v = e ? std::strtol(e, nullptr, 10) : 0;
            return (v >= 1 && v <= 100000) ? (uint64_t)v : 600ull;
        }();
        bool first12 = nSwap <= 12;
        // Giai đoạn khởi động (world load + mod như Voxy) là lúc RAM tăng mạnh
        // nhất → lấy mẫu dày (60 frame) tới frame 1800 rồi mới thưa như cũ.
        const uint64_t every = (nSwap < 1800) ? 60ull : kMemEvery;
        if (first12 || nSwap % every == 0) {
            auto now = clock::now();
            long dt = (long)std::chrono::duration_cast<std::chrono::milliseconds>(now - pT).count();
            auto& a = st.renderer->context().appleStats;
            // Phân rã dt theo pha (ms trong cửa sổ này): draw/clear/present/stall.
            // draw+clr+end+stall << dt ⇒ thời gian nằm ngoài TGLMT (game/MobileGlues).
            long msDraw = (long)((a.nsDraw - pDraw) / 1000000);
            long msClr = (long)((a.nsClear - pClr) / 1000000);
            long msEnd = (long)((a.nsEnd - pEnd) / 1000000);
            long msStall = (long)((a.nsStall - pStall) / 1000000);
            uint32_t tw = 0, th = 0;
            auto tgt = st.renderer->context().device->defaultRenderTarget();
            if (tgt) {
                tw = tgt->width();
                th = tgt->height();
            }
            ViewportState vp = st.renderer->context().state.GetViewport(0);
            // Oracle nội dung: đọc pixel giữa default target (xác nhận đen thật
            // hay present sai). glReadPixels đã xả GPU + flip đúng spec.
            // PHẢI bind READ=0 trước: game để READ trỏ FBO scratch sau blit
            // (oracle cũ đọc nhầm buffer rỗng). Xong trả lại READ cũ.
            unsigned center[4] = {0, 0, 0, 0};
            // Oracle ReadPixels = drain toàn GPU mỗi lần chạy (mỗi 60 frame
            // tới frame 1800): chỉ làm khi diag bật hoặc 12 frame đầu (sanity
            // khởi động). Trước đây nó chạy vô điều kiện trong block log này.
            if (st.renderer->context().DiagOn() || first12) {
                unsigned char one[4] = {0, 0, 0, 0};
                GLuint savedRead = 0;
                if (tw > 0 && th > 0) {
                    savedRead = st.renderer->context().state.BoundReadFBO();
                    tglmt::gl::glBindFramebuffer(0x8CA8, 0); // READ_FRAMEBUFFER → default
                    tglmt::gl::glReadPixels((GLint)(tw / 2), (GLint)(th / 2), 1, 1, 0x1908,
                                            0x1401, one);
                    if (savedRead != 0)
                        tglmt::gl::glBindFramebuffer(0x8CA8, savedRead);
                    center[0] = one[0];
                    center[1] = one[1];
                    center[2] = one[2];
                    center[3] = one[3];
                }
                // Diag tint: lưới pixel (button1/panorama/góc) từ default
                // target VÀ từ FBO nguồn của game (savedRead, trước blit của
                // game) — phân định tint sinh ở draw hay ở blit/present.
                // Tại điểm này READ đã được trả lại savedRead ở trên.
                if (tw > 0 && th > 0) {
                    // Nguồn của game: READ lúc swap thường đã về 0 (game blit
                    // xong) → fallback FBO chính hay gặp ở log (fbo=18).
                    const GLuint srcFbo = savedRead ? savedRead : 18;
                    static const float kPts[5][2] = {
                        {0.5f, 0.525f}, // button1 centre (GL y từ đáy)
                        {0.5f, 0.43f},  // button2 centre
                        {0.08f, 0.92f}, // góc trên-trái (panorama)
                        {0.08f, 0.08f}, // góc dưới-trái
                        {0.5f, 0.85f},  // logo area
                    };
                    auto readGrid = [&](const char* tag) {
                        char buf[384] = {};
                        int len = 0;
                        for (auto& p : kPts) {
                            unsigned char q[4] = {0, 0, 0, 0};
                            tglmt::gl::glReadPixels((GLint)(tw * p[0]), (GLint)(th * p[1]),
                                                    1, 1, 0x1908, 0x1401, q);
                            len += snprintf(buf + len, sizeof(buf) - len,
                                            " (%u,%u,%u)", q[0], q[1], q[2]);
                        }
                        fprintf(stderr, "[TGLMT] pxgrid#%llu %s%s\n",
                                (unsigned long long)nSwap, tag, buf);
                    };
                    // READ hiện tại = savedRead (=0: default) — bind nguồn trước.
                    fprintf(stderr, "[TGLMT] pxgridsrc fbo=%u", srcFbo);
                    tglmt::gl::glBindFramebuffer(0x8CA8, srcFbo);
                    readGrid("src=");
                    tglmt::gl::glBindFramebuffer(0x8CA8, 0);
                    readGrid("def=");
                    tglmt::gl::glBindFramebuffer(0x8CA8, savedRead);
                    fflush(stderr);
                }
            }
            // Tag build: force-diag nhận diện được ngay dòng frame=1 trong log
            // (phát hiện sai dylib trên máy — TGLMT_DIAG không set được từ launcher).
            // Cùng nguồn với GL_VERSION (F3) — xem cmake/tglmt_buildinfo.h.in.
            static const char* kBuildTag = TGLMT_BUILD_STRING;
            fprintf(stderr,
                    "[TGLMT] build=%s frame=%llu dt=%ldms dAtt=%llu dEnc=%llu "
                    "att=%llu enc=%llu progs=%zu noProg=%llu noTgt=%llu noPipe=%llu "
                    "misc=%llu clears=%llu blits=%llu copyTex=%llu mipBase=%llu "
                    "range=%llu hazard=%llu uboSmall=%llu uboPad=%llu mipSkip=%llu texWasRTFl=%llu target=%p %ux%u "
                    "vp=%.0fx%.0f@%.0f,%.0f center=(%u,%u,%u,%u) present=%d "
                    "drawMs=%ld clrMs=%ld endMs=%ld stallMs=%ld "
                    "bId=%llu bScl=%llu bLin=%llu bFast=%llu bFail=%llu bCpu=%llu\n",
                    kBuildTag, (unsigned long long)nSwap, dt,
                    (unsigned long long)(a.drawsAttempted - pAtt),
                    (unsigned long long)(a.drawsEncoded - pEnc),
                    (unsigned long long)a.drawsAttempted, (unsigned long long)a.drawsEncoded,
                    a.progEncoded.size(), (unsigned long long)a.noProgram,
                    (unsigned long long)a.noTarget, (unsigned long long)a.noPipeline,
                    (unsigned long long)a.miscFail, (unsigned long long)a.glClears,
                    (unsigned long long)a.blits, (unsigned long long)a.copyTex,
                    (unsigned long long)a.mipBase,
                    (unsigned long long)a.rangeWarn, (unsigned long long)a.hazardWarn,
                    (unsigned long long)a.uboSmall,
                    (unsigned long long)a.uboPad,
                    (unsigned long long)a.mipLevelSkipped, (unsigned long long)a.texWasRTFlush,
                    (const void*)tgt.get(), tw, th, vp.x, vp.y, vp.w, vp.h, center[0],
                    center[1], center[2], center[3], (int)ok,
                    msDraw, msClr, msEnd, msStall,
                    (unsigned long long)a.blitIdentical, (unsigned long long)a.blitScaled,
                    (unsigned long long)a.blitLinear, (unsigned long long)a.blitFast,
                    (unsigned long long)a.blitFastFail, (unsigned long long)a.blitCpu);
            // IR batching counters (riêng 1 dòng để dễ grep trên latestlog):
            // encNew<<draws chứng minh 1 encoder cho N draws; skip/merge >0
            // chứng minh dirty-check + coalesce có chạy trên máy thật.
            Context& cx = st.renderer->context();
            a.cbCommittedNow = cx.cbCommitted ? cx.cbCommitted->load() : 0;
            a.cbCompletedNow = cx.cbCompleted ? cx.cbCompleted->load() : 0;
            a.clearCBs = cx.device ? cx.device->clearBatchCommits() : 0; // p7
            fprintf(stderr,
                    "[TGLMT] ir frame=%llu encNew=%llu encReuse=%llu pipeRe=%llu "
                    "pipeLk=%llu pipeSkip=%llu uniRe=%llu depthRe=%llu stSkip=%llu "
                    "bufCoal=%llu bufFl=%llu texCoal=%llu texFl=%llu "
                    "bufRot=%llu bufCpyMB=%llu bufWait=%llu uboMap=%llu texWasRT=%llu texWait=%llu "
                    "ringAlloc=%llu ringWrap=%llu tempAlloc=%llu thr=%llu "
                    "cbC=%llu cbD=%llu clrFail=%llu pres=%llu clr=%llu clrCB=%llu "
                    "pipeMs=%llu uniMs=%llu uboMs=%llu sampMs=%llu idxMs=%llu thrMs=%llu strExp=%llu hzSplit=%llu\n",
                    (unsigned long long)nSwap, (unsigned long long)a.encodersCreated,
                    (unsigned long long)a.encoderReused, (unsigned long long)a.pipelineReused,
                    (unsigned long long)a.pipelineLookups,
                    (unsigned long long)a.pipelineLookupSkipped,
                    (unsigned long long)a.uniformReused, (unsigned long long)a.depthReused,
                    (unsigned long long)a.stateSkipped, (unsigned long long)a.bufferCoalesced,
                    (unsigned long long)a.bufferFlushes, (unsigned long long)a.texCoalesced,
                    (unsigned long long)a.texFlushes, (unsigned long long)a.bufRotated,
                    (unsigned long long)(a.bufCopyBytes >> 20),
                    (unsigned long long)a.bufWaitStall, (unsigned long long)a.uboFromMap,
                    (unsigned long long)a.texWasRTFlush, (unsigned long long)a.texWaitStall,
                    (unsigned long long)a.ringAllocs, (unsigned long long)a.ringWraps,
                    (unsigned long long)a.tempAllocs, (unsigned long long)a.framesThrottled,
                    (unsigned long long)a.cbCommittedNow, (unsigned long long)a.cbCompletedNow,
                    (unsigned long long)a.clearRegionFails,
                    (unsigned long long)a.presentPasses,
                    (unsigned long long)a.clears, (unsigned long long)a.clearCBs,
                    // Chia pha tích luỹ (ms): pipe/uni/ubo/samp/idx chỉ cộng khi
                    // DiagOn; thr luôn đo. Người đọc log delta theo cửa sổ.
                    (unsigned long long)(a.nsPipe / 1000000ull),
                    (unsigned long long)(a.nsUniform / 1000000ull),
                    (unsigned long long)(a.nsUbo / 1000000ull),
                    (unsigned long long)(a.nsSamp / 1000000ull),
                    (unsigned long long)(a.nsIdx / 1000000ull),
                    (unsigned long long)(a.nsThrottle / 1000000ull),
                    (unsigned long long)a.strideExpanded,
                    (unsigned long long)a.hazardSplits);
            // P0 memory accounting: shadow CPU (cắt được ở P1) vs GPU resource.
            // Quét toàn bộ textures/buffers — chỉ chạy 1 lần / 600 frame.
            cx.RefreshMemStats();
            fprintf(stderr,
                    "[TGLMT] mem frame=%llu shadowMB=%llu (tex=%llu mip=%llu face=%llu buf=%llu) "
                    "gpuMB=%llu (tex=%llu buf=%llu pool=%llu ring=%llu) "
                    "nTex=%llu nBuf=%llu staged=%llu nPool=%llu maxBufMB=%llu bgtMB=%llu\n",
                    (unsigned long long)nSwap,
                    (unsigned long long)((a.memTexBase + a.memTexMip + a.memTexFace +
                                          a.memBufShadow) >>(20)),
                    (unsigned long long)(a.memTexBase >> 20),
                    (unsigned long long)(a.memTexMip >> 20),
                    (unsigned long long)(a.memTexFace >> 20),
                    (unsigned long long)(a.memBufShadow >> 20),
                    (unsigned long long)((a.memGpuTex + a.memGpuBuf + a.memGpuBufPool +
                                          a.memGpuRing) >> 20),
                    (unsigned long long)(a.memGpuTex >> 20),
                    (unsigned long long)(a.memGpuBuf >> 20),
                    (unsigned long long)(a.memGpuBufPool >> 20),
                    (unsigned long long)(a.memGpuRing >> 20),
                    (unsigned long long)a.nTextures, (unsigned long long)a.nBuffers,
                    (unsigned long long)a.nBufferStaged, (unsigned long long)a.nPool,
                    (unsigned long long)(a.maxBuf >> 20),
                    (unsigned long long)cx.opt.poolBudgetMB);
            // progDraw# (chỉ DiagOn): top program theo drawsEncoded luỹ kế —
            // phân biệt CPU-cull (prog terrain ~0 draws) vs GPU-invisible
            // (draws đủ mà không pixels). Release bỏ qua (không log).
            if (cx.DiagOn()) {
                std::vector<std::pair<GLuint, uint64_t>> pv(a.progEncoded.begin(),
                                                            a.progEncoded.end());
                std::sort(pv.begin(), pv.end(),
                          [](const auto& x, const auto& y) { return x.second > y.second; });
                std::string top;
                char pb[48];
                for (size_t pi = 0; pi < pv.size() && pi < 8; ++pi) {
                    snprintf(pb, sizeof(pb), "p%u=%llu ", pv[pi].first,
                             (unsigned long long)pv[pi].second);
                    top += pb;
                }
                fprintf(stderr, "[TGLMT] progDraw# frame=%llu nProg=%zu top %s\n",
                        (unsigned long long)nSwap, pv.size(), top.c_str());
                fflush(stderr);
            }
            // Top hàm gl* nuốt thời gian CPU trong cửa sổ này (delta so với dump
            // trước). cover = % dt mà các call extern "C" GL giải thích được;
            // thấp ⇒ thời gian nằm ngoài GL entry (Java/MobileGlues) hoặc call
            // không đi qua gl_c_exports. Phục vụ câu hỏi "GPU rảnh mà FPS thấp".
            {
                static uint64_t pn[kGlProfileMax] = {0};
                static uint64_t pt[kGlProfileMax] = {0};
                static bool pInit = false;
                struct E { uint64_t ns; uint64_t n; int id; };
                std::vector<E> hits;
                hits.reserve((size_t)gGlProfileN);
                uint64_t totNs = 0, totN = 0;
                for (int i = 0; i < gGlProfileN && i < kGlProfileMax; ++i) {
                    uint64_t dn = 0, ds = 0;
                    if (pInit) {
                        dn = gGlProfile[i].n - pn[i];
                        ds = gGlProfile[i].ns - pt[i];
                    }
                    pn[i] = gGlProfile[i].n;
                    pt[i] = gGlProfile[i].ns;
                    if (dn) { hits.push_back({ds, dn, i}); totNs += ds; totN += dn; }
                }
                pInit = true;
                std::sort(hits.begin(), hits.end(),
                          [](const E& x, const E& y) { return x.ns > y.ns; });
                double cover = 0.0;
                if (dt > 0 && pInit)
                    cover = 100.0 * (double)totNs / (double)((long long)dt * 1000000LL);
                fprintf(stderr,
                        "[TGLMT] gltop frame=%llu dt=%ldms glMs=%ld cover=%.0f%% "
                        "calls=%llu hit=%zu\n",
                        (unsigned long long)nSwap, dt, (long)(totNs / 1000000), cover,
                        (unsigned long long)totN, hits.size());
                for (size_t k = 0; k < hits.size() && k < 10; ++k) {
                    const E& e = hits[k];
                    fprintf(stderr, "[TGLMT] gltop#%zu %s ms=%.1f calls=%llu\n", k + 1,
                            gGlProfileName[e.id] ? gGlProfileName[e.id] : "?",
                            (double)e.ns / 1e6, (unsigned long long)e.n);
                }
            }
            fflush(stderr);
            pAtt = a.drawsAttempted;
            pEnc = a.drawsEncoded;
            pDraw = a.nsDraw;
            pClr = a.nsClear;
            pEnd = a.nsEnd;
            pStall = a.nsStall;
            pT = now;
        }
    }
    // Frame kế tiếp: BeginFrame để target/load sẵn sàng (giữ quy ước Begin→gl→End).
    st.renderer->BeginFrame();
    Context::MakeCurrent(&st.renderer->context());
    return ok;
}

void GLFWShim::SwapInterval(int interval) {
    auto& st = State();
    if (st.win) st.win->swapInterval = interval;
    // A11 vsync thực hiện ở CADisplayLink của launcher (interval 0 = bỏ vsync benchmark).
}

void GLFWShim::Resize(TGLMT_Window* w, uint32_t width, uint32_t height) {
    auto& st = State();
    if (!w || !st.renderer || st.win.get() != w || !width || !height) return;
    if (st.win->w == width && st.win->h == height) return;
    st.win->w = width;
    st.win->h = height;
    st.renderer->Resize(width, height);
}

bool GLFWShim::HasRealGPU() const {
    auto& st = State();
    return st.renderer && st.renderer->hasRealGPU();
}

uint64_t GLFWShim::DrawsEncoded() const {
    auto& st = State();
    return st.renderer ? st.renderer->stats().drawsEncoded : 0;
}

const char* GLFWShim::BackendName() const {
    auto& st = State();
    static thread_local std::string cache;
    if (!st.renderer) return "none";
    cache = st.renderer->backendName();
    return cache.c_str();
}

void* GLFWShim::GetProcAddress(const char* name) {
    if (!name) return nullptr;
    // Bảng tra tối thiểu cho LWJGL vanilla boot (draw/state/texture/shader/program/FBO/sync).
    // Đủ để dlsym không trả null cho path vanilla; mod mở rộng (tess/GS/compute) đã có
    // symbol trong lib (698/698) nhưng GetProcAddress trả null trung thực khi chưa hỗ trợ GPU.
    static const std::unordered_map<std::string, void*> kProc = {
#define TGLMT_PROC(n) {#n, (void*)&tglmt::gl::n},
        TGLMT_PROC(glDrawArrays) TGLMT_PROC(glDrawElements)
        TGLMT_PROC(glDrawArraysInstanced) TGLMT_PROC(glDrawElementsInstanced)
        TGLMT_PROC(glDrawElementsBaseVertex) TGLMT_PROC(glDrawRangeElements)
        TGLMT_PROC(glDrawArraysIndirect) TGLMT_PROC(glDrawElementsIndirect)
        TGLMT_PROC(glMultiDrawArrays) TGLMT_PROC(glMultiDrawElements)
        TGLMT_PROC(glGenBuffers) TGLMT_PROC(glBindBuffer) TGLMT_PROC(glBufferData)
        TGLMT_PROC(glBufferSubData) TGLMT_PROC(glDeleteBuffers)
        TGLMT_PROC(glGenVertexArrays) TGLMT_PROC(glBindVertexArray)
        TGLMT_PROC(glEnableVertexAttribArray) TGLMT_PROC(glVertexAttribPointer)
        TGLMT_PROC(glVertexAttribDivisor) TGLMT_PROC(glBindVertexBuffer)
        TGLMT_PROC(glGenTextures) TGLMT_PROC(glBindTexture) TGLMT_PROC(glTexImage2D)
        TGLMT_PROC(glTexSubImage2D) TGLMT_PROC(glTexParameteri) TGLMT_PROC(glGenerateMipmap)
        TGLMT_PROC(glActiveTexture) TGLMT_PROC(glBindSampler) TGLMT_PROC(glGenSamplers)
        TGLMT_PROC(glCreateShader) TGLMT_PROC(glShaderSource) TGLMT_PROC(glCompileShader)
        TGLMT_PROC(glCreateProgram) TGLMT_PROC(glAttachShader) TGLMT_PROC(glLinkProgram)
        TGLMT_PROC(glUseProgram) TGLMT_PROC(glGetUniformLocation) TGLMT_PROC(glUniform1i)
        TGLMT_PROC(glUniformMatrix4fv) TGLMT_PROC(glUniform3fv) TGLMT_PROC(glUniform4fv)
        TGLMT_PROC(glGenFramebuffers) TGLMT_PROC(glBindFramebuffer)
        TGLMT_PROC(glFramebufferTexture2D) TGLMT_PROC(glCheckFramebufferStatus)
        TGLMT_PROC(glBlitFramebuffer) TGLMT_PROC(glDrawBuffers) TGLMT_PROC(glReadBuffer)
        TGLMT_PROC(glClear) TGLMT_PROC(glClearColor) TGLMT_PROC(glClearDepthf)
        TGLMT_PROC(glEnable) TGLMT_PROC(glDisable) TGLMT_PROC(glBlendFunc)
        TGLMT_PROC(glDepthFunc) TGLMT_PROC(glViewport) TGLMT_PROC(glScissor)
        TGLMT_PROC(glReadPixels) TGLMT_PROC(glGetError) TGLMT_PROC(glGetString)
        TGLMT_PROC(glFenceSync) TGLMT_PROC(glClientWaitSync) TGLMT_PROC(glDeleteSync)
        TGLMT_PROC(glGenQueries) TGLMT_PROC(glBeginQuery) TGLMT_PROC(glEndQuery)
        TGLMT_PROC(glBindBufferBase) TGLMT_PROC(glBindBufferRange)
        TGLMT_PROC(glGetUniformBlockIndex) TGLMT_PROC(glUniformBlockBinding)
#undef TGLMT_PROC
    };
    auto it = kProc.find(name);
    if (it != kProc.end()) return it->second;
    // Bảng đầy đủ (core 1.0–4.6 + legacy fixed-function + extension) — có
    // version-gate theo (version, profile) của context hiện tại.
    return tglmtGetProcAddress(name);
}

extern "C" {
TGLMT_Window* TGLMT_CreateWindow(uint32_t w, uint32_t h, const char* backend, int depth) {
    return GLFWShim::Instance().CreateWindow(w, h, backend, depth != 0);
}
void TGLMT_DestroyWindow(TGLMT_Window* w) { GLFWShim::Instance().DestroyWindow(w); }
int TGLMT_MakeCurrent(TGLMT_Window* w) { return GLFWShim::Instance().MakeCurrent(w) ? 1 : 0; }
void TGLMT_ClearCurrent(void) { GLFWShim::ClearCurrent(); }
int TGLMT_SwapBuffers(TGLMT_Window* w, void* metalLayer) {
    return GLFWShim::Instance().SwapBuffers(w, metalLayer) ? 1 : 0;
}
void TGLMT_SwapInterval(int interval) { GLFWShim::Instance().SwapInterval(interval); }
void* TGLMT_GetProcAddress(const char* name) { return GLFWShim::Instance().GetProcAddress(name); }
int TGLMT_HasRealGPU(void) { return GLFWShim::Instance().HasRealGPU() ? 1 : 0; }
void TGLMT_ResizeWindow(TGLMT_Window* w, uint32_t width, uint32_t height) {
    GLFWShim::Instance().Resize(w, width, height);
}
const char* TGLMT_BackendName(void) { return GLFWShim::Instance().BackendName(); }
// Launcher (WitchMemoryPressure.m) dlsym khi iOS memory warning: trả lại phần
// TGLMT giữ THÊM mà đọc lại được từ GPU (mip shadow, wrap cache, pool buffer).
// Không đụng shadow base/face (có thể là bản duy nhất). Trả số byte đã giải phóng.
size_t TGLMT_TrimMemory(int level) {
    (void)level;
    gTrimRequests.fetch_add(1, std::memory_order_relaxed);
    return 0; // áp dụng ở SwapBuffers kế tiếp (render thread)
}
} // extern "C"

} // namespace tglmt
