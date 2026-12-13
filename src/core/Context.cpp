#include "tglmt/Context.h"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <unordered_set>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <cstring>
#endif
namespace tglmt {
thread_local Context* Context::tCurrent_ = nullptr;

// Log mặc định ra stderr (launcher thu vào latestlog) để diagnostic
// tạo-device không bao giờ câm, kể cả khi app chưa gắn debug callback.
static void CtxLog(const std::string& m) { fprintf(stderr, "[TGLMT] %s\n", m.c_str()); }

// Symbolication vòng sau: raw PC trong glerr# lines cần slide để trừ ra
// file-offset rồi tra nm trên dylib unstripped (giữ ở build-ios-pkg).
// Log 1 lần khi tạo Context đầu tiên.
static void LogSelfSlide() {
#if defined(__APPLE__)
    static bool done = false;
    if (done) return;
    done = true;
    uint32_t n = _dyld_image_count();
    for (uint32_t i = 0; i < n; ++i) {
        const char* nm = _dyld_get_image_name(i);
        if (nm && strstr(nm, "libtglmt") != nullptr) {
            intptr_t slide = _dyld_get_image_vmaddr_slide(i);
            fprintf(stderr, "[TGLMT] symslide lib=%s slide=0x%lx\n", nm, (long)slide);
            fflush(stderr);
            return;
        }
    }
    fprintf(stderr, "[TGLMT] symslide libtglmt NOT FOUND in %u images\n", n);
    fflush(stderr);
#endif
}

Context::Context(const std::string& backend) : backendName(backend) {
    LogSelfSlide();
    opt = LoadOptions();
    // KHR_no_error (ROADMAP M8): extension này KHÔNG có hàm mới — nó là context flag
    // mà app chọn lúc tạo context (EGL_CONTEXT_NO_ERROR_KHR). TGLMT không có EGL
    // nên đường "bật" đúng duy nhất là env (launcher setenv trước khi nạp dylib).
    // Khi bật: validation bị bỏ + hàng đợi lỗi được xoá (spec cho phép UB).
    // Mặc định TẮT — bật mù sẽ che mất bug thật.
    if (const char* e = std::getenv("TGLMT_NO_ERROR")) {
        if (e[0] == '1' || e[0] == 'y' || e[0] == 'Y' || e[0] == 't' || e[0] == 'T') {
            errors.SetNoError(true);
            CtxLog("KHR_no_error ENABLED (TGLMT_NO_ERROR): validation OFF, glGetError "
                   "luôn trả NO_ERROR");
        }
    }
    device = metal::CreateDevice(backend, CtxLog);
    if (!device) { // vd apple backend nhưng máy không có MTLDevice → fallback Null, ghi rõ
        backendName = backend + "(fallback:null,no-MTL-device)";
        device = metal::CreateDevice("null", CtxLog);
    } else if (backend == "apple" && device->isNull()) {
        // CreateDevice không bao giờ trả null (tự Null fallback) nên nhánh
        // trên không tới được — tag tên để chẩn đoán phân biệt dylib build
        // thiếu Apple backend vs MTLCreateSystemDefaultDevice nil trên máy.
        backendName = backend + "(null-fallback)";
    }
    // Đếm command buffer để biết GPU còn frame nào đang bay (thay cho
    // commitAndWait mỗi frame — xem Context::ThrottleGpu). TRUYỀN shared_ptr:
    // bridge (completed handler) giữ bản sao và ghi vào atomic qua shared_ptr
    // nên atomic sống đúng bằng device — không còn UAF khi Context chết trước
    // khi CB đang bay complete (handler cũ ghi vào raw pointer &member đã bị
    // phá: counters khai báo sau device nên chết trước device).
    if (device) device->setCommandBufferCounters(cbCommitted, cbCompleted);
    // Dựng gate mask mặc định (4.6 Core, khớp glMajor/glMinor/glProfile/
    // glVersionSlot mặc định). KHÔNG có bước này thì mọi Context tạo trực tiếp
    // (Renderer/GLFWShim, fallback context, tests) có glGateMask toàn 0 ⇒
    // extern "C" wrapper nào cũng ghi GL_INVALID_OPERATION và bỏ qua lời gọi ⇒
    // LWJGL thấy glGetError()!=0, majorVersion=0 ⇒
    // "There is no OpenGL context current in the current thread".
    // tglmtCreateContextAttribs gọi lại hàm này với version/profile thật sau
    // khi tạo context — hàm idempotent (dựng lại mask từ đầu) nên không hỏng gì.
    SetVersionProfile(glMajor, glMinor, glProfile, glContextFlags);
}
Context::~Context() {
    // Deferred IR owns an open MTLRenderCommandEncoder until a flush point.
    // Tests and embeddings may destroy the Context without EndFrame; close it
    // here so Metal never sees an encoder released without endEncoding.
    // FlushPendingEncoder tự FlushPendingCompute(false) trước.
    FlushPendingEncoder();
    FlushPendingCompute(false);
    if (device) {
        // Clear dồn trong CB chưa commit (p7) phải commit TRƯỚC khi xét
        // in-flight: chính việc flush này tạo CB mới (committed tăng).
        device->flushClearBatch();
        // UAF KILLER: đường deferred đã flush+commit NoWait từ lâu và
        // pendingEncoder/pendingCompute đều nullptr ⇒ xét "hadWork" cũ bỏ qua
        // chờ — CB đang bay ghi completed vào atomic nằm trong Context này.
        // Giờ: còn CB đang bay (committed > completed qua shared counters)
        // thì barrier commitAndWait VÔ ĐIỀU KIỆN trước khi phá device.
        // completed handler vẫn còn sống nhờ shared_ptr, nhưng chờ ở đây để
        // không có CB nào của device này chạy qua lúc device bị phá.
        if (cbCommitted && cbCompleted &&
            cbCommitted->load(std::memory_order_relaxed) >
                cbCompleted->load(std::memory_order_relaxed)) {
            device->commitAndWait();
        }
    }
    // Nếu context này đang current trên thread phá nó: gỡ current + owner để
    // PeekCurrent/current không treo con trỏ tới Context đã chết.
    if (tCurrent_ == this) tCurrent_ = nullptr;
    ownerThreadId_.store(0, std::memory_order_relaxed);
}
// Đọc cấu hình runtime từ env (launcher setenv trước khi tạo Context).
// Không hợp lệ/để trống → giữ mặc định compile-time; luôn kẹp [1..8] để không
// bao giờ biến thành vòng lặp throttle hoặc pool vô hạn.
Context::Options Context::LoadOptions() {
    Options o;
    if (const char* e = std::getenv("TGLMT_FRAMES_IN_FLIGHT")) {
        int v = std::atoi(e);
        if (v >= 1 && v <= 8) o.framesInFlight = (uint32_t)v;
    }
    if (const char* e = std::getenv("TGLMT_BUF_POOL")) {
        int v = std::atoi(e);
        if (v >= 1 && v <= 8) o.bufPoolSlots = (size_t)v;
    }
    // Trần pool MB (0 = không giới hạn). Dùng strtol + endptr vì atoi("abc") = 0
    // sẽ hiểu nhầm chuỗi rác thành "không giới hạn".
    if (const char* e = std::getenv("TGLMT_POOL_MB")) {
        char* end = nullptr;
        long v = std::strtol(e, &end, 10);
        if (end && *end == '\0' && v >= 0 && v <= 1024) o.poolBudgetMB = (size_t)v;
    }
#if !defined(TGLMT_FORCE_DIAG)
    if (const char* e = std::getenv("TGLMT_DIAG"))
        o.diag = (e[0] == '1' || e[0] == 'y' || e[0] == 'Y' || e[0] == 't' ||
                  e[0] == 'T');
#endif
    // P1 deferred compute escape hatch: TGLMT_COMPUTE_SYNC=1 → mỗi dispatch
    // commit+wait ngay (hành vi cũ). Mặc định deferred (dồn 1 CB/dispatch chain).
    if (const char* e = std::getenv("TGLMT_COMPUTE_SYNC"))
        o.computeSync = (e[0] == '1' || e[0] == 'y' || e[0] == 'Y' || e[0] == 't' ||
                         e[0] == 'T');
    return o;
}
Context& Context::Current() {
    if (tCurrent_) return *tCurrent_;
    // Fallback THEO THREAD: trước đây là static dùng chung mọi thread +
    // unordered_map không khoá (race khi 2 thread cùng gọi mà chưa
    // MakeCurrent). Giờ mỗi thread giữ fallback Null riêng của mình.
    thread_local std::unique_ptr<Context> fallback;
    if (!fallback) fallback.reset(new Context("null"));
    return *fallback;
}
static uint64_t ThisThreadKey() {
    return (uint64_t)std::hash<std::thread::id>{}(std::this_thread::get_id());
}
void Context::MakeCurrent(Context* ctx) {
    const uint64_t me = ThisThreadKey();
    if (!ctx) {
        // Gỡ current của thread này + trả owner (chỉ khi chính thread này giữ).
        if (tCurrent_ && tCurrent_->ownerThreadId_.load(std::memory_order_relaxed) == me)
            tCurrent_->ownerThreadId_.store(0, std::memory_order_relaxed);
        tCurrent_ = nullptr;
        return;
    }
    uint64_t owner = ctx->ownerThreadId_.load(std::memory_order_relaxed);
    if (owner != 0 && owner != me) {
        // Đang current ở thread khác: không đổi current của thread gọi
        // (tương đương "trả false" — chữ ký void). Đường single-thread/laucher
        // hiện tại luôn cùng thread nên không chạm nhánh này.
        return;
    }
    // Chuyển current trong cùng thread: trả owner của context cũ (không thì
    // nó bị giữ vô hạn dù không còn current ở đâu).
    if (tCurrent_ && tCurrent_ != ctx &&
        tCurrent_->ownerThreadId_.load(std::memory_order_relaxed) == me)
        tCurrent_->ownerThreadId_.store(0, std::memory_order_relaxed);
    if (owner == 0 &&
        !ctx->ownerThreadId_.compare_exchange_strong(owner, me,
                                                     std::memory_order_relaxed)) {
        // Thread khác vừa chiếm owner giữa chừng (race hiếm): tôn trọng owner đó.
        return;
    }
    tCurrent_ = ctx;
}

// Đặt version/profile cho context.
// Quy tắc (theo GL 4.6 Core spec App. K §K.3.3.66 + App. E + §22.2):
//  - version phải nằm trong 1.0..4.6.
//  - Core Profile và Compatibility Profile chỉ hợp lệ từ 3.2 trở lên.
//  - Dưới 3.2 không có khái niệm profile ⇒ ép về Legacy (một bộ API duy nhất).
//  - Compatibility Profile không được là forward-compatible (spec: forward
//    compatible đòi core profile; compat + forward là mâu thuẫn).
//  - Cờ NO_ERROR chỉ hợp lệ với Debug context (KHR_no_error).
bool Context::SetVersionProfile(int major, int minor, GlProfile profile, uint32_t flags) {
    const int slot = GlVersionSlotIndex(major, minor);
    if (slot < 0) return false;
    if (major < 3 && (flags & 0x1u /*FORWARD_COMPATIBLE*/)) return false;
    // Profile chỉ tồn tại từ GL 3.2. Yêu cầu Core/Compatibility cho version
    // < 3.2 là yêu cầu MÂU THUẪN ⇒ từ chối (không tự ý ép về Legacy, vì
    // như vậy app nghĩ mình có core profile mà thực ra không có). Ngược lại,
    // "Legacy" (mô hình không-profile) ở version >= 3.2 cũng mâu thuẫn.
    const int kSplitSlot = 10;  // index của GL 3.2 trong danh sách version slot
    if (profile == GlProfile::Legacy && slot >= kSplitSlot) return false;
    if (profile != GlProfile::Legacy) {
        if (slot < kSplitSlot) return false;
        if (profile == GlProfile::Compatibility && (flags & 0x1u)) return false;
    }
    if ((flags & 0x8u /*NO_ERROR*/) && !(flags & 0x2u /*DEBUG*/)) return false;
    glMajor = major;
    glMinor = minor;
    glProfile = profile;
    glContextFlags = flags;
    glVersionSlot = slot;
    // Dựng bitmap "entry point nào được phép gọi" cho context này — version-gate
    // sau đó chỉ tốn 1 load + 1 bit-test (không tra bảng mỗi lời gọi).
    for (int i = 0; i < Context::kGateWords; ++i) glGateMask[i] = 0;
    for (int i = 0; i < kVersionGateCount && i < kVersionGateTableCapacity; ++i) {
        if (!VersionGateAllows(i, slot, profile)) continue;
        glGateMask[i >> 6] |= (1ULL << (i & 63));
    }
    if (flags & 0x8u) errors.SetNoError(true);
    return true;
}

const char* Context::ShadingLanguageVersion() const {
    // GL 4.6 spec §22.2: SHADING_LANGUAGE_VERSION trả version GLSL của context.
    // Context < 2.0 không có GLSL ⇒ "none" (ARB_shading_language_100).
    if (glMajor < 2) return "none";
    if (glMajor == 2) return glMinor >= 1 ? "1.20" : "1.10";
    if (glMajor == 3) {
        if (glMinor == 0) return "1.30";
        if (glMinor == 1) return "1.40";
        if (glMinor == 2) return "1.50";
        return "3.30";
    }
    switch (glMinor) {
        case 0: return "4.00";
        case 1: return "4.10";
        case 2: return "4.20";
        case 3: return "4.30";
        case 4: return "4.40";
        case 5: return "4.50";
        default: return "4.60";
    }
}
void Context::LogDebug(GLenum src, GLenum type, GLuint id, GLenum sev, const std::string& msg) {
    if (debugCb) debugCb(src, type, id, sev, (GLsizei)msg.size(), msg.c_str(), debugUser);
}
// IR lowering: flush encoder đang mở (nếu có). Commit KHÔNG đợi để giữ throughput;
// thứ tự đảm bảo bởi cùng queue. Xóa shadow Metal (viewport/cull/...) nhưng GIỮ
// pipeline cache của device và uniform cache (vẫn đúng sau flush).
// P1 deferred compute: xả compute encoder đang dồn.
// wait=true (điểm đọc CPU: glFinish/readback/fence): end + commit + wait.
// wait=false (điểm cần thứ tự GPU: draw/clear/barrier kế tiếp): end + commit
// NoWait — queue Metal in-order + hazard tracking đảm bảo CB sau thấy kết quả.
void Context::FlushPendingCompute(bool wait) {
    if (!pendingCompute) return;
    if (wait) {
        pendingCompute->endAndCommit(); // end + commit + waitUntilCompleted
    } else {
        pendingCompute->endEncodingNoCommit();
        pendingCompute->commitNoWait();
    }
    pendingCompute.reset();
    pendingComputeDispatches = 0;
    ++appleStats.computeCBs;
}
// P1: CPU đọc buffer mà compute có thể đang ghi (map/GetBufferSubData/PBO) →
// chờ GPU thật. Tập computeWriteBuffers được clear trong CommitAndWait (mọi
// đường chờ GPU đi qua đó), nên sau wait contents là coherent.
void Context::SyncComputeWritesTo(GLuint buf) {
    if (!BufferWrittenByCompute(buf)) return;
    if (pendingCompute || GpuBusy()) CommitAndWait();
    else computeWriteBuffers.clear(); // GPU đã execute hết, không cần chờ
}
void Context::FlushPendingEncoder() {
    // Draw/open render pass phải nằm SAU compute CB đang dồn (thứ tự GL draw
    // trước/sau compute). Commit compute trước khi mở render encoder mới.
    FlushPendingCompute(false);
    if (!pendingEncoder) {
        pendingTarget.reset();
        pendingPipeline.reset();
        pendingHasDepth = false;
        pendingDrawFBO = 0xFFFFFFFFu;
        pendingColorTex = 0xFFFFFFFFu;
        pendingColorCount = 0;
        pendingDepthTex = 0;
        pendingDepthLevel = 0;
        pendingDepthLayer = -1;
        pendingDepthPtr = nullptr;
        pendingSamples = 1;
        pendingViewportValid = false;
        pendingCullValid = false;
        pendingDepthClampValid = false;
        pendingBlendValid = false;
        pendingDepthValid = false;
        pendingDepthState.reset();
        pendingFillValid = false;
        pendingScissorValid = false;
        pendingKeep.clear();
        pendingUsedBuffers.clear();
        pendingUsedTextures.clear();
        return;
    }
    // endAndCommitNoWait trả false khi encoder đã fail — vẫn phải xóa để draw sau
    // tạo encoder mới (không kẹt pending hỏng).
    (void)pendingEncoder->endAndCommitNoWait();
    pendingEncoder.reset();
    pendingTarget.reset();
    pendingPipeline.reset();
    pendingHasDepth = false;
    pendingDrawFBO = 0xFFFFFFFFu;
    pendingColorTex = 0xFFFFFFFFu;
    pendingColorCount = 0;
    pendingDepthTex = 0;
    pendingDepthLevel = 0;
    pendingDepthLayer = -1;
    pendingDepthPtr = nullptr;
    pendingSamples = 1;
    pendingViewportValid = false;
    pendingCullValid = false;
    pendingDepthClampValid = false;
    pendingBlendValid = false;
    pendingDepthValid = false;
    pendingDepthState.reset();
    pendingFillValid = false;
    pendingScissorValid = false;
    // Bind state thuộc encoder cũ → encoder mới bắt đầu từ state mặc định
    // Metal ⇒ phải reset để draw sau bind lại (nếu không sẽ đọc texture/buffer
    // của draw trước).
    pendingKeep.clear();
    pendingUsedBuffers.clear();
    pendingUsedTextures.clear();
    // uniformCache giữ trong cùng frame (bytes so sánh vẫn đúng sau flush).
    // Ring buffers giữ sống (triple-buffer, xoay theo frame chứ không theo flush
    // để GPU async vẫn đọc an toàn). Cursor không reset ở đây. Cache bị
    // invalidate ở NextFrame vì buffer+offset thuộc ring của frame cũ.
}
void Context::InvalidatePendingOnTargetChange() {
    // Gọi khi FBO bind đổi: nếu target GPU khác target đang encode → flush.
    // So sánh ở AppleDrawGL bằng con trỏ target thật (chính xác hơn id GL).
    // Ở đây chỉ là hook dự phòng (flush mù) cho các đường đổi FBO chưa soi target.
    (void)0;
}
// Deferred full: diag gate — getenv 1 lần, cache static.
// iOS: app không kế thừa env từ shell → build -DTGLMT_FORCE_DIAG=ON (luôn true).
bool Context::DiagOn() {
#if defined(TGLMT_FORCE_DIAG)
    return true;
#else
    // Đã nạp trong LoadOptions() lúc tạo Context — không getenv lại mỗi draw.
    return opt.diag;
#endif
}
void Context::NoteBufferUsed(GLuint buf) {
    if (!buf) return;
    if (!UsedHas(pendingUsedBuffers, buf)) pendingUsedBuffers.push_back({buf});
}
// GPU đã execute xong mọi command đã commit → buffer đọc trước đó an toàn để
// ghi tại chỗ. Tăng waitGen để FlushBufferStaging phân biệt in-flight.
void Context::CommitAndWait() {
    PhaseTimer pt(appleStats, &AppleStats::nsStall);
    // Render encoder đang mở phải end+commit TRƯỚC barrier: trước đây chỉ
    // flush compute rồi commitAndWait ⇒ barrier commit trước CB draw chưa
    // endEncoding (thứ tự sai, vector/fea). FlushPendingEncoder tự flush
    // compute NoWait trước, nên FlushPendingCompute(true) sau đó là no-op
    // giữ nguyên hợp đồng (mọi readback CPU cần encoder đã đóng).
    FlushPendingEncoder();
    // P1: compute đang dồn phải end+commit+wait trước (mọi readback CPU đi qua
    // đây — map buffer/GetTexImage/ReadPixels/finish cần kết quả compute).
    FlushPendingCompute(true);
    if (device) device->commitAndWait();
    // Mọi CB trước CB vừa wait đã execute xong (queue in-order) → dữ liệu
    // GPU ghi vào buffer đã coherent với CPU.
    computeWriteBuffers.clear();
    ++waitGen;
    if (cbCommitted && cbCompleted)
        cbCompleted->store(cbCommitted->load(std::memory_order_relaxed),
                           std::memory_order_relaxed);
}
// Chặn CPU chỉ khi vượt ngân sách frame đang bay. Trước đây SwapBuffers gọi
// commitAndWait() MỖI frame → CPU và Metal nối tiếp (không pipeline) và mọi
// frame đều phải chờ GPU xong trước khi dựng frame sau ⇒ thêm ~1 frame input
// latency, thấy rõ khi lia cam nhanh. Giờ chỉ chặn khi thực sự tắc.
void Context::ThrottleGpu() {
    if (!device || device->isNull()) return;
    PhaseTimer pt(appleStats, &AppleStats::nsThrottle);
    // p6: chờ ĐÚNG CB CŨ NHẤT thay vì commitAndWait. commitAndWait tạo CB mới
    // rồi đợi ⇒ phải đợi cả (gap+1) frame GPU — p5 đo stall 23.1ms/frame
    // (45% dt) và thr=9592/9600 vì mỗi frame commit ~3 CB (batch+blit+present)
    // mà ngân sách chỉ 2. Đợi CB cũ nhất = đợi đúng 1 frame GPU → CPU chạy
    // song song thật. Vòng lặp + guard giữ nguyên để không bao giờ treo.
    for (int guard = 0; guard < 8; ++guard) {
        if (!cbCommitted || !cbCompleted ||
            (cbCommitted->load(std::memory_order_relaxed) -
             cbCompleted->load(std::memory_order_relaxed)) < opt.framesInFlight)
            return;
        if (!device->waitOldestInflight()) {
            // Không còn handle (site hiếm không push): rơi về barrier cũ cho chắc.
            CommitAndWait();
            ++appleStats.framesThrottled;
            return;
        }
        ++appleStats.framesThrottled;
    }
}

// P0 memory accounting: tách rõ "TGLMT tự giữ thêm bao nhiêu RAM" (shadow CPU)
// khỏi tài nguyên Metal thật. Quy tắc P1: nơi nào ITexture/IBuffer là Shared
// (CPU đọc được) thì shadow là dư — đây là bằng chứng đo trước khi cắt.
static uint64_t TexelBytes(metal::PixelFormat f) {
    // Bảng duy nhất ở MetalInterface.h (PixelFormatBytes) — tránh 2 bảng lệch
    // nhau khi thêm format pack (RGBA16F/SNORM...). Invalid/Stencil8 → 4.
    size_t b = metal::PixelFormatBytes(f);
    return b ? (uint64_t)b : 4;
}

// P1: đọc nguyên level-0 từ GPU (bản tạm). Xem chú thích khai báo trong Context.h.
bool Context::ReadTextureGPU(const TextureObject& tx, std::vector<uint8_t>& out, int face,
                             int level) {
    out.clear();
    if (!tx.gpu || !tx.w || !tx.h || level < 0) return false;
    if (!device || device->isNull()) return false;
    if (!TexReadableFromGPU(tx)) return false;
    // Contract cũ: out = RGBA8 4B/px (caller index i*4). Sau khi map HDR
    // (RGBA16F/RGBA32F...) một texture render-target có thể 8-16B/px; đọc bằng
    // bpr 4*w sẽ TRÀN buffer GPU ghi. Từ chối thay vì trả rác → caller fallback
    // CPU shadow (nullbackend) như trước.
    if (TexelBytes(tx.gpu->pixelFormat()) != 4) {
        if (DiagOn())
            fprintf(stderr, "[TGLMT] ReadTextureGPU: tex=%u bpp!=4 (fmt=%u) → skip\n",
                    (unsigned)tx.id, (unsigned)tx.gpu->pixelFormat());
        return false;
    }
    FlushPendingEncoder(); // IR: commit batch trước khi readback
    FlushAllBufferStaging();
    FlushAllTextureStaging();
    CommitAndWait(); // xả draws NoWait (không stale TBDR)
    const uint32_t lw = (tx.w >> level) ? (tx.w >> level) : 1;
    const uint32_t lh = (tx.h >> level) ? (tx.h >> level) : 1;
    // 2D array: layer count KHÔNG co theo mip (d == layers); 3D: depth co.
    const uint32_t ld = (tx.target == 0x8C1A)
        ? (tx.d ? tx.d : 1)
        : ((tx.d >> level) ? (tx.d >> level) : 1);
    // Cubemap face / array layer: view 2D của (level, layer) rồi readback (cube
    // không readback nguyên texture như 2D). Dùng cho glGetTexImage(cube face)
    // và glReadPixels từ FBO gắn layer/face.
    if (face >= 0) {
        auto slice = tx.gpu->textureLayerView((uint32_t)level, (uint32_t)face);
        if (!slice) return false;
        auto wrapped = device->wrapAsTarget(slice.get(), nullptr);
        if (!wrapped) return false;
        out.assign((size_t)lw * lh * 4, 0);
        if (!wrapped->readback(out.data(), (size_t)lw * 4)) { out.clear(); return false; }
        return true;
    }
    // 2D array: Metal không cho view 3D→2D nhưng array/cube thì được. Đọc từng
    // layer qua textureLayerView để GetTexImage/glReadPixels thấy đủ volume.
    if (tx.d > 1) {
        out.assign((size_t)lw * lh * ld * 4, 0);
        for (uint32_t z = 0; z < ld; ++z) {
            auto slice = tx.gpu->textureLayerView((uint32_t)level, z);
            if (!slice) { out.clear(); return false; }
            auto wrapped = device->wrapAsTarget(slice.get(), nullptr);
            if (!wrapped ||
                !wrapped->readback(out.data() + (size_t)z * lw * lh * 4,
                                   (size_t)lw * 4)) {
                out.clear();
                return false;
            }
        }
        return true;
    }
    std::shared_ptr<metal::ITexture> view;
    if (level > 0)
        view = tx.gpu->textureView(tx.gpu->pixelFormat(), (uint32_t)level, 1, 0, 1);
    auto wrapped = device->wrapAsTarget(view ? view.get() : tx.gpu.get(), nullptr);
    if (!wrapped) return false;
    out.assign((size_t)lw * lh * 4, 0);
    if (!wrapped->readback(out.data(), (size_t)lw * 4)) { out.clear(); return false; }
    return true;
}

void Context::RefreshMemStats() {
    uint64_t tb = 0, mb = 0, fb = 0, gt = 0, nt = 0;
    for (auto& kv : textures) {
        const TextureObject& t = kv.second;
        tb += t.pixels.size();
        for (auto& m : t.mipData) mb += m.second.pixels.size();
        for (auto& fm : t.faceMips)
            for (auto& m : fm) mb += m.second.pixels.size();
        for (auto& f : t.faces) fb += f.size();
        if (t.gpu)
            gt += (uint64_t)t.gpu->width() * (uint64_t)t.gpu->height() *
                  TexelBytes(t.gpu->pixelFormat());
        ++nt;
    }
    uint64_t bsh = 0, gb = 0, gpool = 0, nb = 0, npool = 0, maxb = 0;
    // ĐẾM UNIQUE: sau lần xoay đầu, bo.gpu trỏ vào chính 1 slot của bo.pool
    // (gl_buffer.cpp: `bo.gpu = target`) → cộng cả hai là đếm đôi.
    // Tách pool ra riêng: pool là thứ TGLMT GIỮ THÊM để tránh chờ GPU, còn
    // b.gpu là dữ liệu game thật — biết pool to bao nhiêu mới quyết định cắt.
    std::unordered_set<const metal::IBuffer*> seen;
    for (auto& kv : buffers) {
        const BufferObject& b = kv.second;
        bsh += b.data.size();
        auto addBase = [&](const std::shared_ptr<metal::IBuffer>& p) {
            if (p && seen.insert(p.get()).second) gb += p->length();
        };
        auto addPool = [&](const std::shared_ptr<metal::IBuffer>& p) {
            if (p && seen.insert(p.get()).second) gpool += p->length();
        };
        addBase(b.gpu);
        for (auto& s : b.pool) {
            if (s.buf) ++npool;
            addPool(s.buf);
        }
        if (b.gpu && b.gpu->length() > maxb) maxb = b.gpu->length();
        ++nb;
    }
    uint64_t ring = 0;
    for (auto& r : ringBuf)
        if (r) ring += r->length();
    appleStats.memTexBase = tb;
    appleStats.memTexMip = mb;
    appleStats.memTexFace = fb;
    appleStats.memBufShadow = bsh;
    appleStats.memGpuTex = gt;
    appleStats.memGpuBuf = gb;
    appleStats.memGpuBufPool = gpool;
    appleStats.memGpuRing = ring;
    appleStats.nTextures = nt;
    appleStats.nBuffers = nb;
    appleStats.nBufferStaged = (uint64_t)pendingBufRanges.size();
    appleStats.nPool = npool;
    appleStats.maxBuf = maxb;
}

size_t Context::TrimCachedMemory() {
    size_t freed = 0;
    // Mip/face-mip shadow: chỉ bỏ khi GPU có đúng level (Promote/Storage đã cấp
    // chain). Không có → shadow là nguồn duy nhất, giữ.
    for (auto& kv : textures) {
        TextureObject& t = kv.second;
        if (!t.gpu) continue;
        const uint32_t lv = t.gpu->levelCount();
        auto drop = [&](std::map<GLint, TextureObject::MipLevel>& m) {
            for (auto& mi : m) {
                if (mi.first >= 0 && lv > (uint32_t)mi.first && !mi.second.pixels.empty()) {
                    freed += mi.second.pixels.size();
                    std::vector<uint8_t>().swap(mi.second.pixels);
                }
            }
        };
        drop(t.mipData);
        for (auto& fm : t.faceMips) drop(fm);
        // Cubemap: GPU cube giữ cả 6 face; faces[] chỉ là bản sao CPU (panorama
        // 6×4MB + mirror face 0). Readback ưu tiên GPU → bỏ được.
        if (t.isCube && lv > 0) {
            for (auto& f : t.faces) {
                freed += f.size();
                std::vector<uint8_t>().swap(f);
            }
            freed += t.pixels.size();
            std::vector<uint8_t>().swap(t.pixels);
        }
    }
    // Wrap-target cache: AppleTarget giữ id<MTLTexture> strong → pin attachment
    // texture đã bị xoá (objectGen chỉ làm entry cũ không tái dùng, KHÔNG release).
    for (auto& e : wrapCache) {
        if (e.tgt) e = WrapEntry{};
    }
    // Pool buffer xoay khi GPU bận: dữ liệu game thật nằm ở bo.gpu, pool là bản
    // TGLMT giữ thêm. GPU đang đọc vẫn an toàn (MTLCommandBuffer retain resource).
    for (auto& kv : buffers) {
        BufferObject& b = kv.second;
        if (b.pool.empty()) continue;
        for (auto& sl : b.pool)
            if (sl.buf) freed += sl.buf->length();
        b.pool.clear();
        b.poolNext = 0;
    }
    if (freed >= (4u << 20)) {
        fprintf(stderr, "[TGLMT] trim freed=%.1fMB avail=%.0fMB\n",
                (double)freed / 1048576.0,
                device ? (double)device->availableMemoryBytes() / 1048576.0 : -1.0);
        fflush(stderr);
    }
    return freed;
}

void Context::MaybeTrimForAllocation(size_t needBytes) {
    if (!device || device->isNull() || needBytes < (32u << 20)) return;
    const size_t avail = device->availableMemoryBytes();
    if (avail == (size_t)-1) return;
    // Headroom cho driver/Metal heap + cấu trúc game phát sinh trong frame.
    const size_t headroom = (size_t)256 << 20;
    if (avail < needBytes + headroom) TrimCachedMemory();
}

// Dump texring: 96 call bind gần nhất, chron order (cũ → mới) để thấy chuỗi
// bind dẫn đến divergence (đổ tại bindheal#/shadowmis#).
void Context::DumpTexBindRing(const char* tag) {
    fprintf(stderr, "[TGLMT] texring#%s n=%u\n", tag ? tag : "?", texRingCount);
    uint32_t start = (texRingCount < kTexRingN) ? 0 : texRingHead;
    for (uint32_t i = 0; i < texRingCount; ++i) {
        const TexBindRec& r = texRing[(start + i) % kTexRingN];
        fprintf(stderr, "[TGLMT]   seq=%llu %c unit=%u tex=%u tgt=0x%x\n",
                (unsigned long long)r.seq, r.op ? r.op : '?', r.unit, r.tex, r.target);
    }
    fflush(stderr);
}
void Context::NoteTextureUsed(GLuint tex) {
    if (!tex) return;
    if (!UsedHas(pendingUsedTextures, tex)) pendingUsedTextures.push_back({tex});
}
// Conditional-flush: chỉ flush khi tài nguyên stage đã được dùng trong pass
// đang mở. Stage "lạ" (scratch/PBO/atlas chưa bind) thì giữ batching.
bool Context::MustFlushForBufferStage(GLuint buf) {
    if (!pendingEncoder) return false;
    if (!UsedHas(pendingUsedBuffers, buf)) {
        ++appleStats.flushAvoided;
        return false;
    }
    return true;
}
bool Context::MustFlushForTextureStage(GLuint tex) {
    if (!pendingEncoder) return false;
    if (!UsedHas(pendingUsedTextures, tex)) {
        ++appleStats.flushAvoided;
        return false;
    }
    return true;
}
// Cache target FBO: wrapAsTarget cấp phát AppleTarget + đánh dấu depth-init mỗi
// draw. Cache theo (gen, fbo, color, depth) — gen tăng khi texture/FBO bị xoá
// nên không bao giờ trả nhầm target đã bị giải phóng.
std::shared_ptr<metal::IRenderTarget> Context::WrapTarget(GLuint fbo,
        metal::ITexture* col, metal::ITexture* dep) {
    const metal::ITexture* cols[1] = {col};
    return WrapTarget(fbo, cols, 1, dep);
}
std::shared_ptr<metal::IRenderTarget> Context::WrapTarget(GLuint fbo,
        const metal::ITexture* const* cols, uint32_t nCols, metal::ITexture* dep) {
    if (nCols > 8) nCols = 8;
    if (nCols > 1) {
        for (int i = 0; i < kWrapCacheN; ++i) {
            WrapEntry& e = wrapCache[i];
            if (e.tgt && e.gen == objectGen && e.fbo == fbo && e.nCols == nCols &&
                e.dep == dep) {
                bool same = true;
                for (uint32_t k = 0; k < nCols; ++k)
                    if (e.cols[k] != cols[k]) { same = false; break; }
                if (same) return e.tgt;
            }
        }
        auto tgt = device->wrapAsTarget(cols, nCols, dep);
        WrapEntry& e = wrapCache[wrapNext];
        wrapNext = (wrapNext + 1) % kWrapCacheN;
        e.gen = objectGen; e.fbo = fbo; e.dep = dep; e.tgt = tgt;
        e.nCols = (uint8_t)nCols;
        e.col = cols[0];
        for (uint32_t k = 0; k < nCols; ++k) e.cols[k] = cols[k];
        return tgt;
    }
    metal::ITexture* col = nCols ? const_cast<metal::ITexture*>(cols[0]) : nullptr;
    for (int i = 0; i < kWrapCacheN; ++i) {
        WrapEntry& e = wrapCache[i];
        if (e.tgt && e.gen == objectGen && e.fbo == fbo && e.col == col && e.dep == dep &&
            e.nCols == 0)
            return e.tgt;
    }
    auto tgt = device->wrapAsTarget(col, dep);
    WrapEntry& e = wrapCache[wrapNext];
    wrapNext = (wrapNext + 1) % kWrapCacheN;
    e.gen = objectGen; e.fbo = fbo; e.col = col; e.dep = dep; e.tgt = tgt;
    e.nCols = 0;
    return tgt;
}
// Ring allocator: bump-pointer trên 1 trong 3 buffers, xoay theo frameSeq.
// Mỗi buffer 4MB Shared, align 256 (uniform/index yêu cầu). Khi tràn hoặc
// chưa init hoặc Null backend → trả {nullptr,0} để caller fallback newBuffer.
std::pair<metal::IBuffer*, size_t> Context::RingAlloc(size_t n, size_t align) {
    if (!device || device->isNull() || n == 0 || n > kRingSize / 2) return {nullptr, 0};
    if (align < 16) align = 16;
    uint64_t slot = frameSeq % kRingFrames;
    if (!ringBuf[slot]) {
        ringBuf[slot] = device->newBuffer(kRingSize, metal::StorageMode::Shared);
        ringCursor[slot] = 0;
        if (!ringBuf[slot]) return {nullptr, 0};
    }
    size_t cur = ringCursor[slot];
    size_t aligned = (cur + align - 1) & ~(align - 1);
    if (aligned + n > kRingSize) {
        // Tràn trong cùng frame: xoay sang slot kế tiếp (triple-buffer cho phép
        // vì slot khác frame chưa commit xong? An toàn nhất: fallback newBuffer
        // + đếm wrap để đo áp lực. Không overwrite slot khác đang bay.
        ++appleStats.ringWraps;
        return {nullptr, 0};
    }
    ringCursor[slot] = aligned + n;
    ringUsedGen[slot] =
        cbCommitted ? cbCommitted->load(std::memory_order_relaxed) : 0;
    ++appleStats.ringAllocs;
    return {ringBuf[slot].get(), aligned};
}
void Context::NextFrame() {
    ++frameSeq;
    // uniformCache chỉ an toàn TRONG một frame: buffer+offset trỏ vào ring của
    // frame trước, ring đó sẽ bị reset/tái sử dụng sau kRingFrames → shader đọc
    // dữ liệu của draw khác (tint cyan 1.21: GUI tĩnh cache hit mãi, ring slot bị
    // ghi đè bằng uniform fog của world). Invalidate mỗi frame, giữ reuse trong frame.
    uniformCache.valid = false;
    uniformCache.vsBuf.reset();
    uniformCache.fsBuf.reset();
    uint64_t slot = frameSeq % kRingFrames;
    // p6: chỉ tái dùng slot khi GPU đã execute xong frame đã dùng nó. Mốc
    // ringUsedGen ghi ở RingAlloc bằng cbCommitted HIỆN TẠI — tức trước khi
    // CB chứa dữ liệu ring này được commit ⇒ mốc lệch 1 CB về phía thận trọng
    // (gen ghi nhỏ hơn gen của CB đọc thật 1). Guard dưới đây
    // (ringUsedGen <= cbCompleted) do đó có thể reset sớm hơn tối đa 1 CB.
    // Với kRingFrames=16 và framesInFlight ≤ 8 (LoadOptions clamp [1..8]),
    // cùng một slot chỉ được tái dùng sau 16 frame ⇒ CB đọc nó đã xong từ lâu
    // (an toàn thực tế); nếu GPU còn đọc → GIỮ cursor → RingAlloc tràn →
    // fallback newBuffer (đúng, chậm hơn 1 chút nhưng không vỡ).
    if (ringUsedGen[slot] <=
        (cbCompleted ? cbCompleted->load(std::memory_order_relaxed) : 0))
        ringCursor[slot] = 0;
    if (frameSeq > 0 && (frameSeq % kRingFrames) == 0) ++appleStats.ringWraps;
}
// PSO prewarm: đảm bảo program đã có appleVS/FS libraries (MSL compile đắt nhất
// đã xong ở link-time/loading screen). Warm thêm 16 depth states trong bridge
// cache để draw đầu không alloc. KHÔNG tạo pipeline generic vì descriptor phải
// khớp attribs của VAO thật (tạo sai key chỉ tốn compile vô ích + NIL trung thực
// như đã quan sát). Pipeline VAO-specific tạo ở draw đầu (ms, đã có shader warm).
// Launcher gọi sau glLinkProgram cho mỗi vanilla program lúc loading.
bool Context::PrewarmPipelineForProgram(GLuint prog) {
    auto it = programs.find(prog);
    if (it == programs.end() || !it->second.linked) return false;
    if (!device || device->isNull()) return false;
    ProgramObject& pr = it->second;
    if (!pr.appleVS || !pr.appleFS) return false;
    // Warm depth cache (8 funcs × 2 masks). Rẻ, luôn đúng, tránh alloc draw đầu.
    static const uint32_t kFuncs[8] = {0x0200, 0x0201, 0x0202, 0x0203,
                                       0x0204, 0x0205, 0x0206, 0x0207};
    for (uint32_t f : kFuncs) {
        (void)device->makeDepthStencilState(f, true);
        (void)device->makeDepthStencilState(f, false);
    }
    ++appleStats.psoPrewarmed;
    return true;
}
} // namespace tglmt
