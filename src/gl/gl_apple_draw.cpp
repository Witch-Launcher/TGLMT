// gl_apple_draw.cpp — M5b: GL dispatch lái GPU Metal thật (chỉ Apple backend).
// Mỗi glDraw* vừa ghi trace (giữ nguyên hành vi Null/tests) vừa encode thật khi đủ
// điều kiện; thiếu điều kiện → trace-only + debug log (trung thực, không crash).
// Hỗ trợ: VAO→descriptor, program đã link (converter MSL), uniforms gộp buffer(16),
// sampler/texture theo unit, FBO (0=default target, khác=wrap texture), depth,
// blend0, cull, fillMode LINE, scissor, viewport convert, baseVertex, instancing.
// Chưa (trace-only + log): PATCHES-tess/GS, stencil, baseInstance!=0, indirect GPU.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "tglmt/GLConvert.h"
#include "tglmt/GeometryEmulation.h"
#include "tglmt/LegacyDraw.h"
#include "tglmt/uniform_pack.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <unordered_map>
#include <set>
#include <tuple>
#include <vector>

namespace tglmt {

// kind sampler → target GL tương ứng: resolve binding THEO TARGET (per-target
// slots), không để cube/buffer cùng unit clobber 2D (bug shadow/GUI sample sai).
// P3: '1' (sampler1D) bind bằng GL_TEXTURE_1D → cùng slot 0 với 2D (TexSlotOf),
// '3'/'x'/'y' (sampler3D) bind bằng GL_TEXTURE_3D → slot 4; 'i'/'u' như 2D.
static GLenum KindTarget(char kind) {
    switch (kind) {
        case 'C': return 0x8513; // TEXTURE_CUBE_MAP
        case 'B': case 'I': case 'U': return 0x8C2A; // TEXTURE_BUFFER (float/int/uint)
        case 'A': return 0x8C1A; // TEXTURE_2D_ARRAY
        case '3': case 'x': case 'y': return 0x806F; // TEXTURE_3D
        default: return 0x0DE1;  // TEXTURE_2D (+shadow 'S'/'1'/'i'/'u' approx 2D)
    }
}
static char KindOf(const std::unordered_map<std::string, char>& kinds, const std::string& n) {
    auto it = kinds.find(n);
    return it == kinds.end() ? '2' : it->second;
}

// ARB_sample_locations: vị trí sample là state của draw framebuffer, nhưng Metal
// chỉ nhận trên MTLRenderPassDescriptor trước khi tạo encoder. Gọi mỗi draw để
// target MSAA (persistent) phản ánh đúng FBO/default state hiện tại.
static void SyncTargetSamplePositions(Context& c, metal::IRenderTarget* target) {
    if (!target || target->sampleCount() <= 1) return;
    const std::vector<GLfloat>* table = nullptr;
    bool enabled = false;
    GLuint fboId = c.state.BoundDrawFBO();
    if (fboId) {
        auto it = c.fbos.find(fboId);
        if (it != c.fbos.end()) {
            enabled = it->second.programmableSampleLocations != 0;
            table = &it->second.sampleLocations;
        }
    } else {
        enabled = c.ext.defaultProgrammableSampleLocations != 0;
        table = &c.ext.defaultSampleLocations;
    }
    if (!enabled) { target->setSamplePositions(nullptr, 0); return; }
    GLsizei n = (GLsizei)target->sampleCount();
    std::vector<GLfloat> xy((size_t)n * 2, 0.5f);
    if (table) {
        for (GLsizei i = 0; i < n; ++i) {
            size_t o = (size_t)i * 2;
            if (o + 1 < table->size()) {
                xy[o] = (*table)[o];
                xy[o + 1] = (*table)[o + 1];
            }
        }
    }
    target->setSamplePositions(xy.data(), (uint32_t)n);
}

// Deferred full ring upload: lấy (buf,off) từ Context ring, memcpy + didModify.
// 0 MTLBuffer alloc trong frame. Fallback newBuffer khi ring đầy/Null + đếm tempAllocs.
static size_t RingUpload(Context& c, const void* data, size_t n,
                         metal::IBuffer*& bufOut,
                         std::shared_ptr<metal::IBuffer>& keepOut) {
    bufOut = nullptr;
    if (!data) { data = ""; }
    if (!n) n = 1;
    auto [rb, off] = c.RingAlloc(n, 256);
    if (rb) {
        memcpy((uint8_t*)rb->contents() + off, data, n);
        rb->didModifyRange(off, n);
        bufOut = rb;
        keepOut.reset(); // ring sống theo Context (3 frames), không cần pendingKeep
        return off;
    }
    ++c.appleStats.tempAllocs;
    keepOut = c.device->newBufferWithBytes(data, n, metal::StorageMode::Shared);
    if (!keepOut) return 0;
    c.pendingKeep.push_back(keepOut);
    bufOut = keepOut.get();
    return 0;
}

static std::shared_ptr<metal::IBuffer> TempUpload(Context& c, const void* data, size_t n) {
    // Legacy path (chỉ còn cho fallback ngoài draw-hot): vẫn newBuffer + đếm.
    ++c.appleStats.tempAllocs;
    return c.device->newBufferWithBytes(data, n ? n : 1, metal::StorageMode::Shared);
}

// Fallback chống GPU fault trên A11 (status=5 SubmissionsIgnored đã quan sát):
// argument texture/buffer KHÔNG BAO GIỜ được để trống — GL quy định incomplete
// texture = (0,0,0,1), UBO unbound = undefined (ta chọn 0, an toàn hơn fault).
// Cache theo device (thread_local như SamplerForUnit). Khoá = deviceSerial()
// (contract bridge: 0 = backend không có serial, Apple có serial thật,
// Null=1) — KHÔNG key bằng IDevice* trần (allocator tái dùng địa chỉ sau khi
// device cũ chết ⇒ cache trả texture/buffer của device cũ cho device mới).
// Backend serial=0 (không có serial thật): rơi về con trỏ device để hai
// device serial-less khác nhau không bao giờ dùng chung entry.
static uint64_t DeviceKey(Context& c) {
    uint64_t s = c.device ? c.device->deviceSerial() : 0;
    return s ? s : (uint64_t)(uintptr_t)c.device.get();
}
// R5: gate cho probe NẶNG (readback GPU / quét mỗi draw). TGLMT_DIAG=1 (launcher
// bật trên máy) KHÔNG đủ — probe chỉ chạy khi TGLMT_DIAG_PROBE=1 hoặc build
// TGLMT_FORCE_DIAG (cùng điều kiện cứng như Context::DiagOn). Đọc env 1 lần.
static bool DiagProbeEnabled(Context& c) {
    (void)c;
#if defined(TGLMT_FORCE_DIAG)
    return true;
#else
    static const bool on = [] {
        const char* e = std::getenv("TGLMT_DIAG_PROBE");
        return e && std::strcmp(e, "1") == 0;
    }();
    return on;
#endif
}
static std::shared_ptr<metal::ITexture> FallbackBlackTex(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::ITexture>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    uint8_t black[4] = {0, 0, 0, 255};
    auto t = c.device->newTextureWithBytes(1, 1, metal::PixelFormat::RGBA8Unorm, black, 4);
    if (t) cache[dk] = t;
    return t;
}
// Depth 1x1 cho sampler2DShadow unbound: MSL param depth2d → Metal BẮT texture
// depth; bind RGBA8 vào depth2d = validation fail/GPU fault. Nội dung Private
// chưa init (coi như 0) — GL incomplete shadow tex cũng trả 0.
static std::shared_ptr<metal::ITexture> FallbackShadowTex(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::ITexture>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    auto t = c.device->newDepthTexture(1, 1, metal::PixelFormat::Depth32Float);
    if (t) {
        // Texture Private MỚI TẠO chứa rác (chưa init) ≠ 0 — GL incomplete
        // shadow tex phải trả 0. Ghi 0 qua đường upload sẵn có của bridge
        // (updateTexture: staging+blit cho Private, cùng queue ⇒ draw sau
        // thấy 0). Bridge không có clearTexture/memset chuyên dụng (đã đọc
        // MetalInterface.h) — updateTexture là đường rẻ nhất sẵn có; nếu
        // backend từ chối thì giữ texture như cũ + LogDebug 1 lần (rủi ro
        // còn lại: đọc rác thay vì 0 trên backend đó).
        float zero = 0.0f; // Depth32Float texel = 4B
        if (!c.device->updateTexture(t.get(), 0, 0, 1, 1, &zero, 4)) {
            static bool loggedShadowClear = false;
            if (!loggedShadowClear) {
                loggedShadowClear = true;
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawGL: fallback shadow texture khong clear duoc "
                           "qua updateTexture (backend tu choi) — giu nguyen noi dung");
            }
        }
        cache[dk] = t;
    }
    return t;
}
static std::shared_ptr<metal::ITexture> FallbackBlackCube(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::ITexture>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    auto t = c.device->newCubeTexture(1, metal::PixelFormat::RGBA8Unorm);
    if (t) {
        uint8_t black[4] = {0, 0, 0, 255};
        for (uint32_t f = 0; f < 6; ++f)
            c.device->updateCubeFace(t.get(), f, black, 4);
        cache[dk] = t;
    }
    return t;
}

static std::shared_ptr<metal::ITexture> FallbackBlackArray(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::ITexture>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    auto t = c.device->newTexture2DArray(1, 1, 1, metal::PixelFormat::RGBA8Unorm);
    if (t) {
        uint8_t black[4] = {0, 0, 0, 255};
        c.device->updateTexture3DLevel(t.get(), 0, 0, 0, 0, 1, 1, black, 4);
        cache[dk] = t;
    }
    return t;
}
static std::shared_ptr<metal::ITexture> FallbackBlack3D(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::ITexture>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    auto t = c.device->newTexture3D(1, 1, 1, metal::PixelFormat::RGBA8Unorm);
    if (t) {
        uint8_t black[4] = {0, 0, 0, 255};
        c.device->updateTexture3DLevel(t.get(), 0, 0, 0, 0, 1, 1, black, 4);
        cache[dk] = t;
    }
    return t;
}
static std::shared_ptr<metal::ITexture> FallbackForKind(Context& c, char kind) {
    switch (kind) {
        case 'C': return FallbackBlackCube(c);
        case 'S': return FallbackShadowTex(c);
        case 'A': return FallbackBlackArray(c);
        case '3': case 'x': case 'y': return FallbackBlack3D(c);
        // 'B'/'I'/'U' (samplerBuffer): MSL là texture_buffer theo phần tử, KHÔNG
        // có API tạo buffer-texture trong MetalInterface (đã đọc header + bridge:
        // không newBufferTexture) ⇒ rơi xuống RGBA8 2D như cũ. Đây là fallback
        // SAI LOẠI (shader đọc sẽ ra dữ liệu đen/undefined) nhưng không fault;
        // cần bridge thêm API mới — ghi nhận là rủi ro còn lại, không tự chế.
        default: return FallbackBlackTex(c);
    }
}
// Zero buffer cho block thiếu/bind thừa: kích thước theo nhu cầu THẬT của block
// (trueSize từ reflection) — trước đây dùng chung 1 buffer 256B cho MỌI block:
// block lớn hơn đọc vượt MTLBuffer đã bind = validation fault trên A11.
// Cache theo (deviceKey, size đã làm tròn lên lũy thừa 2, tối thiểu 256B).
static std::shared_ptr<metal::IBuffer> FallbackZeroBuf(Context& c, size_t needBytes = 256) {
    size_t rounded = 256;
    while (rounded < needBytes) rounded <<= 1;
    static thread_local std::map<std::pair<uint64_t, size_t>,
                                  std::shared_ptr<metal::IBuffer>> cache;
    const auto key = std::make_pair(DeviceKey(c), rounded);
    auto it = cache.find(key);
    if (it != cache.end() && it->second) return it->second;
    std::vector<uint8_t> z(rounded, 0);
    auto b = c.device->newBufferWithBytes(z.data(), z.size(), metal::StorageMode::Shared);
    if (b) cache[key] = b;
    return b;
}
// Đóng dấu pool slot của buffer bằng gen CB sắp chứa draw này
// (cbCommitted+1). FlushBufferStaging chỉ tái dùng slot khi CB đó đã
// complete; đóng dấu lúc flush (trước khi draw encode) lệch tối thiểu 1 CB
// nên slot có thể bị ghi đè trong khi CB đọc nó vẫn đang bay → texture/
// hình chớp. MỌI điểm bind bo.gpu vào encoder đang mở đều phải đóng dấu:
// vertex, index fast-path, SSBO, atomic (trước đây chỉ vertex có).
// Gen dự đoán này chỉ đúng khi CB của encoder là commit KẾ TIẾP: commit
// xen giữa (clear-batch/blit/compute/present) làm lệch → slot bị tái dùng
// sớm. Vì vậy đồng thời ghi (bufId, slot) vào pendingPoolStamps để
// FlushPendingEncoder đóng lại bằng gen thật ngay sau commit.
static void StampBufferPoolGen(Context& c, GLuint bufId, BufferObject& bo) {
    if (!bo.gpu) return;
    const uint64_t nextGen =
        c.cbCommitted ? c.cbCommitted->load(std::memory_order_relaxed) + 1 : 1;
    for (auto& sl : bo.pool) {
        if (sl.buf == bo.gpu) {
            sl.usedGen = nextGen;
            if (c.pendingEncoder && bufId)
                c.pendingPoolStamps.push_back({bufId, bo.gpu});
            break;
        }
    }
}
// Zero buffer 4MB cho attribute "fill": Metal BẮT vertex descriptor chứa mọi
// attribute mà vertex shader đọc (probe: "Vertex attribute ent(2) is missing from
// the vertex descriptor" → tạo pipeline fail). Attribute shader có mà GL array tắt
// — Iris bind theo format của draw (MixinVertexFormat.bindAttributesIris: iris_Entity
// + format POSITION_TEX) — được trỏ vào buffer zero này (đọc ra 0 như desktop khi
// array tắt). 4MB phủ stride 16B × 262k đỉnh (U16 index trần 65k ⇒ ~1MB; batch
// non-indexed của MC hiếm khi vượt 262k). Cùng cách MoltenVK (auxiliary zero buffer).
static std::shared_ptr<metal::IBuffer> VertexFillZeroBuf(Context& c) {
    static thread_local std::map<uint64_t, std::shared_ptr<metal::IBuffer>> cache;
    const uint64_t dk = DeviceKey(c);
    auto it = cache.find(dk);
    if (it != cache.end() && it->second) return it->second;
    std::vector<uint8_t> z(4u << 20, 0);
    auto b = c.device->newBufferWithBytes(z.data(), z.size(), metal::StorageMode::Shared);
    if (b) cache[dk] = b;
    return b;
}

// Kích thước block theo tên (cho zero-fallback đúng cỡ, xem FallbackZeroBuf):
// UBO lấy trueSize (fallback minSize), SSBO lấy size đã reflection. Không thấy
// tên → 256 (tối thiểu của FallbackZeroBuf).
static size_t BlockNeedBytes(const ProgramObject& pr, const std::string& name) {
    for (auto& b : pr.uniformBlocks)
        if (b.name == name) return b.trueSize ? b.trueSize : b.minSize;
    for (auto& b : pr.storageBlocks)
        if (b.name == name) return b.size;
    return 256;
}

// Khoá cache sampler: TOÀN BỘ tham số ảnh hưởng MTLSamplerDescriptor + device.
// Trước đây đóng gói bằng XOR chồng bit vào 1 uint64 (minF<<48, magF<<52,
// wrap 4 bit, lod dời bit, border hash 16 bit...) ⇒ va chạm THẬT: hai bộ tham
// số khác nhau (vd wrap khác nhau) cho cùng khoá ⇒ sampler cũ bị tái dùng.
// Đổi sang struct so sánh đầy đủ + FNV hash trên mọi field (đơn giản, đúng).
struct SamplerKey {
    uint64_t device = 0;
    uint64_t texId = 0;
    uint64_t sid = 0; // 0 = dùng texture params (không có sampler object)
    uint32_t minF = 0, magF = 0, sW = 0, tW = 0, rW = 0, cmpFunc = 0;
    uint32_t anisoBits = 0, lodMinBits = 0, lodMaxBits = 0;
    uint32_t borderBits[4] = {0, 0, 0, 0};
    bool cmpOn = false, noMip = false, shadow = false;
    bool operator==(const SamplerKey& o) const {
        return device == o.device && texId == o.texId && sid == o.sid &&
               minF == o.minF && magF == o.magF && sW == o.sW && tW == o.tW &&
               rW == o.rW && cmpFunc == o.cmpFunc && anisoBits == o.anisoBits &&
               lodMinBits == o.lodMinBits && lodMaxBits == o.lodMaxBits &&
               borderBits[0] == o.borderBits[0] && borderBits[1] == o.borderBits[1] &&
               borderBits[2] == o.borderBits[2] && borderBits[3] == o.borderBits[3] &&
               cmpOn == o.cmpOn && noMip == o.noMip && shadow == o.shadow;
    }
};
struct SamplerKeyHash {
    size_t operator()(const SamplerKey& k) const noexcept {
        uint64_t h = 1469598103934665603ull;
        auto mix = [&h](uint64_t v) { h ^= v; h *= 1099511628211ull; };
        mix(k.device); mix(k.texId); mix(k.sid);
        mix(k.minF); mix(k.magF); mix(k.sW); mix(k.tW); mix(k.rW); mix(k.cmpFunc);
        mix(k.anisoBits); mix(k.lodMinBits); mix(k.lodMaxBits);
        for (int i = 0; i < 4; ++i) mix(k.borderBits[i]);
        mix(k.cmpOn ? 1u : 0u); mix(k.noMip ? 1u : 0u); mix(k.shadow ? 1u : 0u);
        return (size_t)h;
    }
};

// Sampler state cho 1 unit: SamplerObject đã bind, else dựng từ TextureObject.params
// (glTexParameter), else default LINEAR/REPEAT. Cache theo khóa đơn giản.
static std::shared_ptr<metal::ISamplerState> SamplerForUnit(Context& c, GLuint unit,
                                                             const TextureObject& tex,
                                                             bool shadowSampler = false) {
    // unordered_map (hash) + last-key hit: game bind lặp cùng texture/sampler
    // liên tục; std::map cây cũ tốn pointer-chase mỗi draw (samp ~3.6us).
    static thread_local std::unordered_map<SamplerKey, std::shared_ptr<metal::ISamplerState>,
                                           SamplerKeyHash> cache;
    static thread_local SamplerKey lastKey;
    static thread_local std::shared_ptr<metal::ISamplerState> lastVal;
    GLuint sid = c.state.BoundSampler(unit);
    uint32_t minF = 0x2601, magF = 0x2601, sW = 0x2901, tW = 0x2901, rW = 0x2901;
    float aniso = 1.0f, lodMin = 0.0f, lodMax = 1000.0f;
    bool cmpOn = false;
    uint32_t cmpFunc = 0x0203; // GL_LEQUAL mặc định của compare sampler
    auto fromParams = [&](const std::unordered_map<GLenum, GLint>& p) {
        auto g = [&](GLenum k, uint32_t d) {
            auto it = p.find(k);
            return it == p.end() ? d : (uint32_t)it->second;
        };
        minF = g(0x2801, minF); magF = g(0x2800, magF);
        sW = g(0x2802, sW); tW = g(0x2803, tW);
        // GL_TEXTURE_WRAP_R = 0x8072 (gl46_types.h) — LƯU Ý 0x2802 là WRAP_S,
        // không phải WRAP_R. Bridge set rAddressMode từ SamplerDesc.rWrap.
        rW = g(0x8072, rW);
        // sampler2DShadow: GL_COMPARE_REF_TO_TEXTURE (0x884E) → Metal
        // compareFunction. Thiếu → sample_compare sai (mất bóng shadowtex*).
        // Chỉ bật compare khi MSL param là depth2d ('S'): cùng GL sampler/texture
        // còn có thể được khai báo sampler2D (MakeUp final.fsh) → Metal sampler
        // KHÔNG compare để .sample() vẫn trả raw depth như GL. 'S' LUÔN compare
        // (MSL emit sample_compare; compare mode GL=NONE trên shadow là undefined).
        if (shadowSampler) cmpOn = true;
        cmpFunc = g(0x884D, cmpFunc);
    };
    // LOD clamp: GL_TEXTURE_MIN_LOD (0x813A) / MAX_LOD (0x813B) đọc được cả từ
    // params int (glTexParameteri/SamplerParameteri) VÀ fparams float
    // (glTexParameterf cho MIN/MAX_LOD là float theo spec) — sampler object
    // và texture object đều có thể chứa. + GL_TEXTURE_BASE_LEVEL/MAX_LEVEL
    // (texture). Minecraft set MAX_LOD=0 cho sampler không mipmap và
    // BASE/MAX_LEVEL=0 cho texture ở MỌI draw → phải tôn trọng, nếu không Metal
    // tự clamp 0..1000 và đọc ngoài atlas.
    auto lodMinFrom = [](const std::unordered_map<GLenum, GLint>& ip,
                         const std::unordered_map<GLenum, GLfloat>& fp, float def) {
        auto f = fp.find(0x813A); // GL_TEXTURE_MIN_LOD (float param)
        if (f != fp.end()) return f->second;
        auto i = ip.find(0x813A);
        return (i != ip.end()) ? (float)i->second : def;
    };
    auto lodMaxFrom = [](const std::unordered_map<GLenum, GLint>& ip,
                         const std::unordered_map<GLenum, GLfloat>& fp, float def) {
        auto f = fp.find(0x813B); // GL_TEXTURE_MAX_LOD (float param)
        if (f != fp.end()) return f->second;
        auto i = ip.find(0x813B);
        return (i != ip.end()) ? (float)i->second : def;
    };
    // GL_ARB_texture_border_clamp: GL_TEXTURE_BORDER_COLOR (0x1004) là float[4].
    // fparams giữ 1 float/pname → 4 thành phần nằm ở 0x1004..0x1007.
    // Metal chỉ dùng màu này khi address mode = clamp-to-border; bỏ qua thì
    // viền lấy mặc định (0,0,0,0) ≠ màu app đặt trong GL.
    float border[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    auto readBorder = [&](const std::unordered_map<GLenum, GLfloat>& p) {
        auto r = p.find(0x1004);
        if (r == p.end()) return false;
        border[0] = r->second;
        bool full = true;
        for (int i = 1; i < 4; ++i) {
            auto it = p.find(0x1004 + i);
            if (it == p.end()) { full = false; break; }
            border[i] = it->second;
        }
        // Set path (glTexParameterfv) chỉ giữ component đầu → nhân bản cho
        // G/B/A để border đen/trắng (case phổ biến) ra đúng màu.
        if (!full) border[1] = border[2] = border[3] = border[0];
        return true;
    };
    readBorder(tex.fparams);
    bool useSamplerObj = false;
    auto sit = c.samplers.find(sid);
    if (sid && sit != c.samplers.end()) {
        useSamplerObj = true;
        fromParams(sit->second.iparams);
        auto ff = sit->second.fparams.find(0x84FE); // TEXTURE_MAX_ANISOTROPY
        if (ff != sit->second.fparams.end()) aniso = ff->second;
        // Sampler object: MIN/MAX_LOD lấy từ sampler (int hoặc float param);
        // texture BASE/MAX_LEVEL bị bỏ qua khi có sampler object (đúng GL:
        // sampler thay toàn bộ sampler state của texture).
        lodMin = lodMinFrom(sit->second.iparams, sit->second.fparams, 0.0f);
        lodMax = lodMaxFrom(sit->second.iparams, sit->second.fparams, 1000.0f);
        // Sampler object ghi đè texture param (cùng quy tắc với filter/wrap).
        readBorder(sit->second.fparams);
        // Khoá cache chứa TOÀN BỘ params (xem SamplerKey): game đổi filter
        // runtime qua glSamplerParameteri trên CÙNG sampler id thì vẫn ra
        // sampler Metal mới (không còn key sid-only trả sampler cũ).
    } else {
        fromParams(tex.params);
        // Texture (không sampler object): MIN_LOD từ texture param (int/float),
        // BASE_LEVEL (nếu app đặt) vẫn thắng làm lodMin như hành vi cũ.
        lodMin = lodMinFrom(tex.params, tex.fparams, 0.0f);
        lodMax = lodMaxFrom(tex.params, tex.fparams, 1000.0f);
        auto bl = tex.params.find(0x813C); // GL_TEXTURE_BASE_LEVEL
        auto xl = tex.params.find(0x813D); // GL_TEXTURE_MAX_LEVEL
        if (bl != tex.params.end()) lodMin = (float)bl->second;
        if (xl != tex.params.end()) lodMax = (float)xl->second;
        // GL_ARB_texture_filter_anisotropic: TEXTURE_MAX_ANISOTROPY là
        // TEXTURE param (glTexParameterf trên texture target) — đây là cách
        // dùng chuẩn. Trước đây draw path chỉ đọc sampler object nên
        // anisotropy set trên texture KHÔNG BAO GIỜ có tác dụng.
        auto af = tex.fparams.find(0x84FE); // TEXTURE_MAX_ANISOTROPY
        if (af != tex.fparams.end()) aniso = af->second;
    }
    // Texture 1 level + minfilter mipmap (logo/widgets/sprite/blur-src UI):
    // tắt lọc mip để A11 không fetch LOD>0 (fault SubmissionsIgnored/đen).
    // Sampler cache phải phân biệt (cùng texture, khác noMip).
    bool singleLevel = !tex.gpu || tex.gpu->levelCount() <= 1;
    bool mipMin = (minF == 0x2700 || minF == 0x2701 || minF == 0x2702 || minF == 0x2703);
    // Compare sampler: Metal buộc NotMipmapped; compareFunc đặt trong desc.
    bool noMip = singleLevel || cmpOn;
    // Dựng khoá đầy đủ (device + tex/sampler identity + mọi tham số + noMip).
    SamplerKey key;
    key.device = DeviceKey(c);
    key.texId = tex.id;
    key.sid = useSamplerObj ? sid : 0;
    key.minF = minF; key.magF = magF; key.sW = sW; key.tW = tW; key.rW = rW;
    key.cmpFunc = cmpFunc;
    memcpy(&key.anisoBits, &aniso, 4);
    memcpy(&key.lodMinBits, &lodMin, 4);
    memcpy(&key.lodMaxBits, &lodMax, 4);
    for (int i = 0; i < 4; ++i) memcpy(&key.borderBits[i], &border[i], 4);
    key.cmpOn = cmpOn; key.noMip = noMip; key.shadow = shadowSampler;
    if (noMip && mipMin) {
        ++c.appleStats.mipBase; // đếm để frame log chứng minh fix có chạy trên máy
        static std::set<uint32_t> loggedMip;
        if (loggedMip.size() < 16 && loggedMip.insert(tex.id).second) {
            char b[128];
            snprintf(b, sizeof(b), "AppleDrawGL: mip->base tex#%u min=0x%x (1 level)",
                     tex.id, minF);
            c.LogDebug(0, 0, 0, 0, b);
        }
    }
    if (key == lastKey && lastVal) return lastVal;
    auto it = cache.find(key);
    if (it != cache.end()) {
        lastKey = key;
        lastVal = it->second;
        return it->second;
    }
    metal::SamplerDesc d;
    d.minFilter = minF; d.magFilter = magF; d.sWrap = sW; d.tWrap = tW; d.rWrap = rW;
    d.maxAniso = aniso;
    d.noMip = noMip;
    d.lodMin = lodMin; d.lodMax = lodMax;
    d.compareFunc = cmpOn ? cmpFunc : 0;
    // GL_ARB_texture_border_clamp: màu viền cho CLAMP_TO_BORDER (Metal chỉ đọc
    // borderColor khi address mode = clamp-to-border).
    for (int i = 0; i < 4; ++i) d.borderColor[i] = border[i];
    auto s = c.device->makeSampler(d);
    if (s) {
        cache[key] = s;
        lastKey = key;
        lastVal = s;
    }
    // Diag bắt flip nước (fix12): sampler MỚI cho texture nhiều level là dấu
    // hiệu lodMin/lodMax/noMip đổi giữa chừng — log kèm levelCount thật.
    if (c.DiagOn()) {
        static int budgetSampNew = 300;
        // Chỉ texture cỡ atlas (≥512×256): atlas blocks thật có thể chỉ 1 level
        // khi Mipmaps=0 (log fix13: tex1272 lv=1) nên lọc theo levelCount>=4
        // sẽ bỏ sót đúng texture cần soi. Log kèm levelCount thật.
        if (budgetSampNew > 0 && tex.gpu && tex.w >= 512 && tex.h >= 256) {
            --budgetSampNew;
            fprintf(stderr,
                    "[TGLMT] sampnew tex#%u %ux%u sid=%u lod=%.3g..%.3g noMip=%d min=0x%x "
                    "gpuLv=%u texLv=%d frame=%llu\n",
                    tex.id, tex.w, tex.h, useSamplerObj ? sid : 0u, (double)d.lodMin,
                    (double)d.lodMax, d.noMip ? 1 : 0, minF,
                    tex.gpu->levelCount(), (int)tex.levels,
                    (unsigned long long)c.frameSeq);
            fflush(stderr);
        }
    }
    return s;
}

// Clear đã xảy ra ngay (immediate) → dọn deferred còn treo: draw kế tiếp không
// được clear thêm lần nữa với mask/color cũ (deferred chỉ dành cho fallback Null).
static inline void ConsumeDeferredClear(Context& c) {
    c.applePendingClear = false;
    c.appleClearMask = 0;
    c.appleClearColorSlots = 0;
    c.appleClearColorAll = false;
}

// EXT_texture_swizzle: trả texture sẽ bind. Swizzle != identity → view
// MTLTextureSwizzle (giữ sống trong `keep` suốt scope caller — setXxxTexture
// của Metal giữ retain, nhưng giữ thủ công an toàn hơn); identity hoặc backend
// không hỗ trợ (Null) → texture gốc.
static metal::ITexture* SwzOrBase(const TextureObject& tx,
                                  std::shared_ptr<metal::ITexture>& keep) {
    if (!tx.gpu) return nullptr;
    if (tx.swz[0] == 2 && tx.swz[1] == 3 && tx.swz[2] == 4 && tx.swz[3] == 5)
        return tx.gpu.get();
    keep = tx.gpu->swizzledView(tx.swz[0], tx.swz[1], tx.swz[2], tx.swz[3]);
    return keep ? keep.get() : tx.gpu.get();
}

// glClear NGAY TRÊN FBO ĐANG BIND (đúng GL: clear không phụ thuộc draw tiêu thụ).
// Thay thế cơ chế deferred cũ (applePendingClear): deferred bị ghi đè khi 2 glClear
// liên tiếp (clear đầu mất) và bị áp lên draw FBO khác (clrmiss) → sky transparent,
// sprite/item atlas bị wipe, blur source rỗng.
// Trả false → caller giữ deferred (Null backend / chưa có target / encoder fail).
//
// MRT: fbo != 0 → wrap MỌI slot glDrawBuffers và clear từng attachment có texture.
// slotOnly >= 0 (glClearBufferfv(COLOR, d)) → chỉ clear attachment tại slot d
// (GL_NONE/chưa attach → no-op đúng spec); slotRGBA = màu riêng slot, nullptr →
// c.clearColor (glClear dùng 1 màu chung cho mọi buffer enabled).
// View một mip level của texture (FBO attach level>0). Cache sống trong texture.
static metal::ITexture* LevelView(TextureObject& tx, GLint level, GLint layer = -1) {
    if (!tx.gpu) return nullptr;
    if (level < 0) level = 0;
    if (layer < 0) {
        if (level == 0) return tx.gpu.get();
        if (tx.gpu->levelCount() <= (uint32_t)level) return nullptr;
        auto it = tx.levelViews.find(level);
        if (it != tx.levelViews.end()) return it->second.get();
        auto v = tx.gpu->textureView(tx.gpu->pixelFormat(), (uint32_t)level, 1, 0, 1);
        if (!v) return nullptr;
        tx.levelViews[level] = v;
        return v.get();
    }
    auto key = std::make_pair(level, layer);
    auto it = tx.layerViews.find(key);
    if (it != tx.layerViews.end()) return it->second.get();
    if (level > 0 && tx.gpu->levelCount() <= (uint32_t)level) return nullptr;
    auto v = tx.gpu->textureLayerView((uint32_t)level, (uint32_t)layer);
    if (!v) return nullptr;
    tx.layerViews[key] = v;
    return v.get();
}
// MSAA 2D array target dùng chung 1 AppleTarget cho mọi layer; chọn slice
// trước khi mở pass (color + depth của target đều là MultisampleArray).
static void SyncMSAATargetLayer(Context& c, GLuint fbo, metal::IRenderTarget* target) {
    if (!target) return;
    auto fit = c.fbos.find(fbo);
    if (fit == c.fbos.end()) return;
    GLint layer = 0;
    auto ci = fit->second.colorLayer.find(0);
    if (ci != fit->second.colorLayer.end() && ci->second >= 0) layer = ci->second;
    target->setColorAttachmentLayer(0, (uint32_t)layer);
    GLint depthLayer = 0;
    if (fit->second.depthTex && fit->second.depthLayer >= 0)
        depthLayer = fit->second.depthLayer;
    target->setDepthAttachmentLayer((uint32_t)depthLayer);
}

static bool AppleClearNowCore(GLbitfield m, GLuint fbo, GLint slotOnly,
                              const float* slotRGBA) {
    Context& c = Context::Current();
    if (!m || !c.device || c.device->isNull()) return false;
    // Resolve target (mượn đúng logic AppleDrawGL): FBO 0 → default, khác → wrap
    // các slot glDrawBuffers (+depth nếu có).
    std::shared_ptr<metal::IRenderTarget> target;
    bool hasDepthAny = false;
    bool anyCol = true; // default FB luôn có color attachment
    if (fbo == 0) {
        if (slotOnly >= 0 && c.CurrentDrawBuffer((GLuint)slotOnly) == 0x0000) {
            // DRAW_BUFFERd = GL_NONE → không clear gì (đúng GL).
            ConsumeDeferredClear(c);
            return true;
        }
        target = c.device->defaultRenderTarget();
    } else {
        auto fit = c.fbos.find(fbo);
        if (fit == c.fbos.end()) return false;
        const auto& dbs = fit->second.drawBuffers;
        // slotOnly = CHỈ SỐ DRAW BUFFER của glClearBufferfv(COLOR, d) — resolve
        // attachment tương ứng; d = GL_NONE hoặc ngoài danh sách → không clear gì.
        if (slotOnly >= 0 &&
            (slotOnly >= (GLint)dbs.size() ||
             DrawBufferAttachmentIndex(dbs[(size_t)slotOnly]) < 0)) {
            ConsumeDeferredClear(c);
            return true;
        }
        // Metal attachment i ↔ GL fragment color i ↔ slot i của DRAW_BUFFERi.
        // Attachment i của pass = attachment (DRAW_BUFFERi − COLOR_ATTACHMENT0);
        // slot NONE/thiếu → attachment nil (hợp lệ trong Metal pass).
        auto buildOne = [&](uint32_t s) -> metal::ITexture* {
            GLint a = DrawBufferAttachmentIndex(dbs[s]);
            if (a < 0) return nullptr;
            auto cit = fit->second.colorTex.find(a);
            if (cit == fit->second.colorTex.end()) return nullptr;
            auto tit = c.textures.find(cit->second);
            if (tit == c.textures.end() || !tit->second.gpu) return nullptr;
            // Như AppleDrawGL: clear vào mip view level>0 của texture 1-level là
            // no-op (tránh clear NHẦM level 0 = wipe atlas). Tiêu thụ deferred.
            auto lit = fit->second.colorLevel.find(a);
            GLint fboLevel = (lit == fit->second.colorLevel.end()) ? 0 : lit->second;
            auto layit = fit->second.colorLayer.find(a);
            GLint fboLayer = (layit == fit->second.colorLayer.end()) ? -1 : layit->second;
            metal::ITexture* lv = LevelView(tit->second, fboLevel, fboLayer);
            if (!lv) ++c.appleStats.mipLevelSkipped;
            return lv;
        };
        uint32_t nSlots = (uint32_t)std::min<size_t>(dbs.size(), 8);
        metal::ITexture* colPtrs[8] = {};
        if (slotOnly >= 0) {
            colPtrs[slotOnly] = buildOne((uint32_t)slotOnly);
            nSlots = (uint32_t)slotOnly + 1;
            if (!colPtrs[slotOnly]) {
                // d trỏ attachment thiếu texture/không có mip view: không clear gì.
                ConsumeDeferredClear(c);
                return true;
            }
        } else {
            for (uint32_t s = 0; s < nSlots; ++s) colPtrs[s] = buildOne(s);
        }
        metal::ITexture* dep = nullptr;
        if (slotOnly < 0 && fit->second.depthTex) {
            auto dit = c.textures.find(fit->second.depthTex);
            if (dit != c.textures.end() && dit->second.gpu)
                dep = LevelView(dit->second, fit->second.depthLevel, fit->second.depthLayer);
        }
        anyCol = false;
        for (uint32_t s = 0; s < nSlots; ++s) if (colPtrs[s]) { anyCol = true; break; }
        // Không attachment màu nào hợp lệ (draw buffers toàn NONE) mà cũng
        // không có depth: không có gì để clear — NO-OP, tuyệt đối không trả
        // false (false → deferred áp lên draw kế tiếp fbo khác = clrmiss#).
        if (!anyCol && !dep) { ConsumeDeferredClear(c); return true; }
        hasDepthAny = (dep != nullptr);
        // MSAA FBO: clear vào multisample target + depth MSAA, không clear resolve.
        bool msaaClear = false;
        if (nSlots == 1) {
            GLint a0 = DrawBufferAttachmentIndex(dbs[0]);
            auto cit = (a0 >= 0) ? fit->second.colorTex.find(a0)
                                 : fit->second.colorTex.end();
            if (cit != fit->second.colorTex.end()) {
                auto tit = c.textures.find(cit->second);
                if (tit != c.textures.end() && tit->second.samples > 1 && tit->second.msaaTarget) {
                    auto* ct = tit->second.msaaTarget->colorTexture(0);
                    if (ct) {
                        target = tit->second.msaaTarget;
                        colPtrs[0] = ct;
                        SyncMSAATargetLayer(c, fbo, target.get());
                        msaaClear = true;
                    }
                }
            }
        }
        if (!msaaClear) target = c.WrapTarget(fbo, colPtrs, nSlots, dep);
        if (!target) return false;
    }
    if (fbo == 0 && target) hasDepthAny = target->hasDepth();
    if (!target) return false;
    // Color clear chỉ hợp lệ khi CÓ attachment màu (GL: fragment color không
    // attachment không được ghi). Không có → Load (không clear), KHÔNG deferred.
    metal::LoadOp cl = ((m & 0x00004000u) && anyCol) ? metal::LoadOp::Clear
                                                     : metal::LoadOp::Load;
    metal::LoadOp dl = ((m & 0x00000100u) && slotOnly < 0) ? metal::LoadOp::Clear
                                                           : metal::LoadOp::Load;
    metal::LoadOp sl = ((m & 0x00000400u) && slotOnly < 0) ? metal::LoadOp::Clear
                                                           : metal::LoadOp::Load;
    // glClear tôn trọng color mask (GL: clear chịu ảnh hưởng của color mask
    // như mọi phép ghi màu). Metal loadAction=Clear không có writeMask ở
    // tầng pass ⇒ clear ghi cả 4 kênh bất kể mask: mask tắt kênh R mà vẫn
    // clear = xoá dữ liệu hợp lệ (chữ trắng nhân màu xoá đỏ → cyan).
    // Bảo thủ: mask của bất kỳ slot màu nào != 0xF ⇒ bỏ clear màu (mask=0
    // đúng spec tuyệt đối; mask từng phần: kênh bật không được clear lần
    // này — sai lệch có ghi nhận ở PROGRESS, thà thiếu còn hơn phá dữ liệu
    // GPU). Chỉ áp cho glClear (slotOnly<0); glClearBuffer* là lệnh clear
    // tường minh từng buffer, giữ nguyên.
    if (cl == metal::LoadOp::Clear && slotOnly < 0) {
        bool maskFull = true;
        uint32_t nColSlots = target->colorCount();
        if (nColSlots == 0) nColSlots = 1;
        for (uint32_t s = 0; s < nColSlots && s < 8; ++s)
            if (c.state.ColorMask(s) != 0xF) { maskFull = false; break; }
        if (!maskFull) {
            cl = metal::LoadOp::Load;
            if (c.DiagOn()) {
                static int nMaskSkip = 0;
                if (nMaskSkip++ < 8)
                    fprintf(stderr,
                            "[TGLMT] clrmask# bỏ clear màu vì colorMask!=0xF "
                            "(mask0=0x%x fbo=%u)\n",
                            c.state.ColorMask(0), fbo);
            }
        }
    }
    // Màu clear: slotRGBA (glClearBufferfv) ưu tiên, else clearColor chung (glClear).
    metal::ClearColor cc{(double)c.clearColor[0], (double)c.clearColor[1],
                         (double)c.clearColor[2], (double)c.clearColor[3]};
    if (slotRGBA) cc = metal::ClearColor{(double)slotRGBA[0], (double)slotRGBA[1],
                                         (double)slotRGBA[2], (double)slotRGBA[3]};
    // Scissor: GL clear tôn trọng SCISSOR_TEST (GuiItemAtlas clear vùng slot).
    // Metal loadAction=Clear KHÔNG clip theo setScissorRect (đã kiểm chứng
    // integration test) → color clear theo vùng qua fillRegionColor (blit);
    // depth clear full (vô hại: mỗi slot clear ngay trước draw của nó).
    // fill fail (MSAA/sRGB/format lạ) → fallback clear toàn attachment + diag.
    // fillRegionColor chỉ ghi attachment slot 0 → dùng khi đích là slot 0/đơn.
    metal::ScissorRect sc{};
    const metal::ScissorRect* scp = nullptr;
    if (c.state.IsEnabled(0x0C11) && slotOnly <= 0 && target->colorCount() == 1) {
        // Clear luôn dùng scissor box của viewport 0 (spec §14.9.2: "For buffer
        // clears, the scissor rectangle numbered zero is used").
        auto s = c.state.GetScissor(0);
        bool upper = c.state.ClipOrigin() == 0x8CA2;
        sc = GLScissorToMetal(s.x, s.y, s.w, s.h, (int)target->height(), upper);
        if (sc.x >= target->width() || sc.y >= target->height()) { ConsumeDeferredClear(c); return true; }
        if (sc.x + sc.w > target->width()) sc.w = target->width() - sc.x;
        if (sc.y + sc.h > target->height()) sc.h = target->height() - sc.y;
        if (sc.w == 0 || sc.h == 0) { ConsumeDeferredClear(c); return true; }
        scp = &sc;
    }
    // Thứ tự Metal: upload staged phải nằm TRƯỚC clear (queue order = commit order).
    c.FlushAllBufferStaging();
    c.FlushAllTextureStaging();
    if (c.pendingEncoder) c.EndPendingEncoderOnly(); // draw trước end trước clear (batch CB nối tiếp, clear encoder vào cùng batch)
    // P1: compute đang dồn phải commit trước CB clear (queue in-order) — clear
    // kế tiếp compute thấy kết quả, và compute thấy ghi trước đó.
    c.FlushPendingCompute(false);
    metal::LoadOp clEff = cl, dlEff = dl;
    if (scp && cl == metal::LoadOp::Clear) {
        // Region clear + depth clear gộp 1 command buffer (GuiItemAtlas ~300
        // lần/frame — 2 CB/ô là quá nhiều command buffer).
        const bool wantDepth = (dl == metal::LoadOp::Clear) && hasDepthAny;
        bool done = wantDepth ? c.device->fillRegionColorAndDepth(
                                    target.get(), scp->x, scp->y, scp->w, scp->h, cc,
                                    c.clearDepth)
                              : c.device->fillRegionColor(target.get(), scp->x, scp->y,
                                                          scp->w, scp->h, cc);
        if (done) {
            clEff = metal::LoadOp::Load; // color đã ghi đúng vùng
            if (wantDepth) dlEff = metal::LoadOp::Load;
        } else {
            // KHÔNG bao giờ fallback sang clear TOÀN attachment: GuiItemAtlas clear
            // 1 ô/item/frame vào CÙNG 1 texture — clear cả texture xoá sạch các
            // ô đã bake trước đó ⇒ "túi đồ mất texture, chỉ vài cái còn". Bỏ clear
            // màu (ô sắp được vẽ đè) an toàn hơn nhiều so với mất cả atlas.
            ++c.appleStats.clearRegionFails;
            clEff = metal::LoadOp::Load;
            static uint64_t nFb = 0;
            if (++nFb <= 8)
                fprintf(stderr,
                        "[TGLMT] fillregionfail#%llu fbo=%u (%ux%u @ %u,%u) → giữ nội dung, "
                        "KHÔNG clear cả atlas\n",
                        (unsigned long long)nFb, (uint32_t)fbo, scp->w, scp->h, scp->x, scp->y);
        }
    }
    if (clEff == metal::LoadOp::Load && dlEff == metal::LoadOp::Load &&
        sl == metal::LoadOp::Load) {
        ConsumeDeferredClear(c); // color scissor fill xong + không depth/stencil → xong
        return true;
    }
    auto enc = c.device->makeClearEncoder(target.get(), cc, c.clearDepth, clEff, dlEff,
                                          nullptr, (double)c.clearStencil, sl);
    if (!enc) {
        if (c.DiagOn()) {
            static int nClrNil = 0;
            if (++nClrNil <= 8)
                fprintf(stderr, "[TGLMT] encnilclr# fbo=%u cl=%d dl=%d\n",
                        (unsigned)fbo, (int)clEff, (int)dlEff);
        }
        return false;
    }
    (void)enc->endAndCommitNoWait(); // clear-only: end ngay, KHÔNG để pending
    ++c.appleStats.clears; // p7: đếm để log tỉ lệ dồn clear→CB (clears/clearCBs)
    // Clear đã xảy ra NGAY → bỏ deferred còn treo (Renderer wildcard / fallback
    // cũ) để draw kế tiếp không clear thêm lần nữa với mask/color cũ.
    ConsumeDeferredClear(c);
    return true;
}
bool AppleClearNow(GLbitfield m) {
    // Thứ tự GL: glEnd đã sinh pixel ⇒ glClear sau đó phải XOÁ chúng. Batch
    // immediate-mode đang chờ phải được VẼ TRƯỚC clear, nếu không thì clear
    // sẽ xoá mất hình vừa vẽ (hoặc hình bị vẽ đè lên clear → sai thứ tự).
    gl::LegacyFlushPendingImmediate(Context::Current());
    return AppleClearNowCore(m, Context::Current().state.BoundDrawFBO(), -1, nullptr);
}
bool AppleClearBufferImage(GLuint fbo, GLint slot, const float rgba[4]) {
    gl::LegacyFlushPendingImmediate(Context::Current());
    return AppleClearNowCore(0x00004000u, fbo, slot, rgba);
}

// --- p6: cache viết lại index cho baseVertex ----------------------------------
// Metal drawIndexed KHÔNG có baseVertex ⇒ TGLMT cộng baseVertex vào từng index
// rồi ring-upload. Trước đây MỖI call đều std::vector alloc + giải mã/ghi lại
// từng byte → gltop#1 ở p5: 6.5–11.1s/600 (~115 call/frame × 0.1ms =
// 11–18ms CPU/frame). Giờ cache theo (ebo, off, count, bv, contentGen): hit
// = chỉ RingUpload (memcpy). Chỉ cache khi eboId != 0 — client pointer không
// có contentGen nên không invalidate được.
struct IdxRewriteEnt {
    GLuint ebo = 0;
    size_t off = 0;
    GLsizei count = 0;
    GLint bv = 0;
    size_t elem = 0;
    uint64_t gen = 0;
    int64_t maxNv = 0; // max(index+baseVertex) lúc store — cache-hit khỏi prescan
    std::vector<uint8_t> bytes;
};
static std::unordered_map<uint64_t, IdxRewriteEnt> gIdxRewrite;
static size_t gIdxRewriteBytes = 0;
static const size_t kIdxRewriteMaxBytes = 8u * 1024u * 1024u;
static uint64_t IdxRewriteKey(GLuint ebo, size_t off, GLsizei count, GLint bv,
                              size_t elem, uint64_t gen) {
    uint64_t h = 0x9E3779B97F4A7C15ull;
    auto mix = [&h](uint64_t v) { h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2); };
    mix(ebo); mix(off); mix((uint64_t)(uint32_t)count);
    mix((uint64_t)(uint32_t)bv); mix(elem); mix(gen);
    return h ? h : 1;
}
static IdxRewriteEnt* IdxRewriteLookup(GLuint ebo, size_t off, GLsizei count, GLint bv,
                                       size_t elem, uint64_t gen) {
    auto it = gIdxRewrite.find(IdxRewriteKey(ebo, off, count, bv, elem, gen));
    if (it == gIdxRewrite.end()) return nullptr;
    IdxRewriteEnt& e = it->second;
    // Check full key: va chạm hash chỉ được coi là miss (không bao giờ dùng sai).
    if (e.ebo != ebo || e.off != off || e.count != count || e.bv != bv ||
        e.elem != elem || e.gen != gen)
        return nullptr;
    return &e;
}
static void IdxRewriteStore(GLuint ebo, size_t off, GLsizei count, GLint bv,
                            size_t elem, uint64_t gen, const std::vector<uint8_t>& b,
                            int64_t maxNv) {
    if (gIdxRewriteBytes + b.size() > kIdxRewriteMaxBytes) {
        gIdxRewrite.clear();
        gIdxRewriteBytes = 0;
    }
    uint64_t k = IdxRewriteKey(ebo, off, count, bv, elem, gen);
    auto it = gIdxRewrite.find(k);
    if (it != gIdxRewrite.end()) {
        if (gIdxRewriteBytes >= it->second.bytes.size())
            gIdxRewriteBytes -= it->second.bytes.size();
        else
            gIdxRewriteBytes = 0;
        gIdxRewrite.erase(it);
    }
    IdxRewriteEnt e;
    e.ebo = ebo; e.off = off; e.count = count; e.bv = bv;
    e.elem = elem; e.gen = gen; e.maxNv = maxNv; e.bytes = b;
    gIdxRewriteBytes += b.size();
    gIdxRewrite.emplace(k, std::move(e));
}

// R3/R6: memo ring-upload TRONG FRAME (idx-phase ~0.77-1.0ms/f + UBO VS/FS trùng
// mỗi draw). Epoch = Context::frameSeq (tăng mỗi NextFrame): ring slot cursor
// chỉ reset trong NextFrame khi GPU đã xong dùng slot (Context.cpp NextFrame),
// nên cùng frameSeq thì region ring đã cấp KHÔNG bao giờ bị cấp lại cho dữ liệu
// khác (cursor đơn điệu trong frame; tràn -> fallback newBuffer) — tái dùng
// (buf,off) cho nội dung trùng khoá là an toàn kể cả qua hazard-split đổi
// encoder trong cùng frame. Đây là marker mạnh hơn con trỏ pendingEncoder
// (địa chỉ encoder có thể được allocator tái dùng sau flush -> false-hit).
// Khoá kèm ctx + DeviceKey + contentGen; hit còn kiểm buffer vẫn là ring slot
// của Context hiện tại (chặn entry thread_local sót qua Context/device khác).
// Chỉ memo đường RING: fallback newBuffer bỏ qua (hiếm; giữ shared_ptr ở memo
// sẽ giữ buffer tạm sống quá vòng đời pendingKeep của nó).
// Hit/miss đếm bằng counter thread_local tại file này — AppleStats chưa có field
// (đề xuất khi được sửa Context.h: idxRingMemoHit/Miss, uboRingMemoHit/Miss);
// ringAllocs giảm tự nhiên khi hit (không gọi RingAlloc) là tín hiệu sẵn có.
struct IdxRingMemoEnt {
    const Context* ctx = nullptr;
    uint64_t frame = 0, devKey = 0, gen = 0, age = 0;
    GLuint ebo = 0;
    size_t off = 0, finalElem = 0, ringOff = 0;
    GLsizei count = 0;
    GLint bv = 0;
    metal::IBuffer* raw = nullptr;
    std::shared_ptr<metal::IBuffer> keep; // ring slot shared_ptr
};
static thread_local IdxRingMemoEnt gIdxRingMemo[8] = {};
static thread_local uint64_t gIdxRingMemoTick = 0;
static thread_local uint64_t gIdxRingMemoHit = 0, gIdxRingMemoMiss = 0;
static bool RingSlotStillOurs(Context& c, metal::IBuffer* raw) {
    if (!raw) return false;
    for (size_t i = 0; i < Context::kRingFrames; ++i)
        if (c.ringBuf[i] && c.ringBuf[i].get() == raw) return true;
    return false;
}
static IdxRingMemoEnt* IdxRingMemoLookup(Context& c, GLuint ebo, size_t off,
                                         GLsizei count, GLint bv, size_t finalElem,
                                         uint64_t gen) {
    const uint64_t dk = DeviceKey(c);
    for (auto& e : gIdxRingMemo) {
        if (e.ctx == &c && e.frame == c.frameSeq && e.devKey == dk &&
            e.ebo == ebo && e.off == off && e.count == count && e.bv == bv &&
            e.finalElem == finalElem && e.gen == gen && e.raw && e.keep &&
            e.keep.get() == e.raw && RingSlotStillOurs(c, e.raw)) {
            e.age = ++gIdxRingMemoTick;
            ++gIdxRingMemoHit;
            return &e;
        }
    }
    ++gIdxRingMemoMiss;
    return nullptr;
}
static void IdxRingMemoStore(Context& c, GLuint ebo, size_t off, GLsizei count,
                             GLint bv, size_t finalElem, uint64_t gen,
                             metal::IBuffer* raw, size_t ringOff,
                             const std::shared_ptr<metal::IBuffer>& keep) {
    if (!raw || !keep || keep.get() != raw) return;
    IdxRingMemoEnt* victim = &gIdxRingMemo[0];
    for (auto& e : gIdxRingMemo) {
        if (e.ctx == &c && e.ebo == ebo && e.off == off && e.count == count &&
            e.bv == bv && e.finalElem == finalElem && e.gen == gen) { victim = &e; break; }
        if (e.age < victim->age) victim = &e;
    }
    victim->ctx = &c; victim->frame = c.frameSeq; victim->devKey = DeviceKey(c);
    victim->gen = gen; victim->ebo = ebo; victim->off = off;
    victim->finalElem = finalElem; victim->ringOff = ringOff;
    victim->count = count; victim->bv = bv; victim->raw = raw; victim->keep = keep;
    victim->age = ++gIdxRingMemoTick;
}
struct UboRingMemoEnt {
    const Context* ctx = nullptr;
    uint64_t frame = 0, devKey = 0, gen = 0, age = 0;
    GLuint buf = 0;
    size_t off = 0, len = 0, padded = 0, ringOff = 0;
    metal::IBuffer* raw = nullptr;
    std::shared_ptr<metal::IBuffer> keep;
    std::vector<uint8_t> small; // bản sao nguồn khi len<=4096: memcmp chặn gen sót
};
static thread_local UboRingMemoEnt gUboRingMemo[16] = {};
static thread_local uint64_t gUboRingMemoTick = 0;
static thread_local uint64_t gUboRingMemoHit = 0, gUboRingMemoMiss = 0;
static UboRingMemoEnt* UboRingMemoLookup(Context& c, GLuint buf, size_t off,
                                         size_t len, size_t padded, uint64_t gen) {
    const uint64_t dk = DeviceKey(c);
    for (auto& e : gUboRingMemo) {
        if (e.ctx == &c && e.frame == c.frameSeq && e.devKey == dk &&
            e.buf == buf && e.off == off && e.len == len && e.padded == padded &&
            e.gen == gen && e.raw && e.keep && e.keep.get() == e.raw &&
            RingSlotStillOurs(c, e.raw)) {
            e.age = ++gUboRingMemoTick;
            ++gUboRingMemoHit;
            return &e;
        }
    }
    ++gUboRingMemoMiss;
    return nullptr;
}
static void UboRingMemoStore(Context& c, GLuint buf, size_t off, size_t len,
                             size_t padded, uint64_t gen, metal::IBuffer* raw,
                             size_t ringOff,
                             const std::shared_ptr<metal::IBuffer>& keep,
                             const uint8_t* src, size_t srcLen) {
    if (!raw || !keep || keep.get() != raw) return;
    UboRingMemoEnt* victim = &gUboRingMemo[0];
    for (auto& e : gUboRingMemo) {
        if (e.ctx == &c && e.buf == buf && e.off == off && e.len == len &&
            e.padded == padded && e.gen == gen) { victim = &e; break; }
        if (e.age < victim->age) victim = &e;
    }
    victim->ctx = &c; victim->frame = c.frameSeq; victim->devKey = DeviceKey(c);
    victim->gen = gen; victim->buf = buf; victim->off = off;
    victim->len = len; victim->padded = padded; victim->ringOff = ringOff;
    victim->raw = raw; victim->keep = keep;
    victim->small.clear();
    if (src && srcLen == len && len <= 4096)
        victim->small.assign(src, src + srcLen);
    victim->age = ++gUboRingMemoTick;
}

// Thực thi 1 draw GL trên Apple backend. Trả true nếu đã encode thật
// (trace vẫn do EmitDraw ghi riêng).
// first: vertexStart cho non-indexed (chunk mesh first!=0 nhiều).
// Ghép program pipeline (SSO) thành ProgramObject tạm cho draw. Chỉ nhận
// VS+FS tách rời; GS/tess vẫn trace-only. Uniform FS được dời offset + location
// để không đè VS, và copy giá trị hiện tại của từng program.
static bool BuildPipelineProgram(Context& c, GLuint pipId, ProgramObject& out,
                                 GLuint& drawProg) {
    auto pit = c.pipelines.find(pipId);
    if (pit == c.pipelines.end()) return false;
    auto vsIt = pit->second.stagePrograms.find(0x1);
    auto fsIt = pit->second.stagePrograms.find(0x2);
    if (vsIt == pit->second.stagePrograms.end() ||
        fsIt == pit->second.stagePrograms.end() || !vsIt->second || !fsIt->second)
        return false;
    auto vp = c.programs.find(vsIt->second);
    auto fp = c.programs.find(fsIt->second);
    if (vp == c.programs.end() || fp == c.programs.end() ||
        !vp->second.linked || !fp->second.linked) return false;
    const ProgramObject& vs = vp->second;
    const ProgramObject& fs = fp->second;
    if (!vs.appleVS || !fs.appleFS) return false;
    if (vs.hasTessStages || vs.hasGeometryStage ||
        fs.hasTessStages || fs.hasGeometryStage) return false;
    out = vs; // nền tảng VS: attribFill, vsSamplers, uniformLayout VS...
    out.linked = true;
    out.separable = true;
    out.appleVS = vs.appleVS;
    out.appleFS = fs.appleFS;
    out.appleFSMasked = fs.appleFSMasked;
    out.fragmentMSL = fs.fragmentMSL;
    out.vsUBSize = vs.vsUBSize;
    out.fsUBSize = fs.fsUBSize;
    out.pipelineVS = &vs;
    out.pipelineFS = &fs;
    // FS uniform: stage-local offset + location mới, chép giá trị hiện tại.
    const size_t fsBase = (out.vsUBSize + 15) & ~((size_t)15);
    const size_t fsSrcBase = (fs.vsUBSize + 15) & ~((size_t)15);
    GLint nextLoc = 0;
    for (auto& kv : out.uniforms) nextLoc = std::max(nextLoc, kv.first + 1);
    for (auto e : fs.uniformLayout) {
        if (e.isVS) continue;
        size_t srcOff = (e.offset >= fsSrcBase) ? e.offset - fsSrcBase : e.offset;
        e.offset = fsBase + srcOff;
        e.isVS = false;
        GLint oldLoc = e.loc;
        e.loc = nextLoc++;
        if (oldLoc >= 0) {
            auto ui = fs.uniforms.find(oldLoc);
            if (ui != fs.uniforms.end()) out.uniforms[e.loc] = ui->second;
        }
        out.uniformLayout.push_back(e);
    }
    // out = vs (ở trên) nên uniformGen đang là của VS — FS-only change sẽ
    // không phá staging cache theo drawProg (genHit ở AppleDrawGL bỏ dựng
    // lại staging). Gộp gen của cả hai stage.
    out.uniformGen = vs.uniformGen * 0x9E3779B97F4A7C15ull ^ fs.uniformGen;
    out.fragOutputs = fs.fragOutputs;
    out.fsSamplers = fs.fsSamplers;
    out.fsBlocks = fs.fsBlocks;
    out.fsShaderBlocks = fs.fsShaderBlocks;
    out.fsImages = fs.fsImages;
    for (auto& kv : fs.samplerUnits) out.samplerUnits[kv.first] = kv.second;
    for (auto& kv : fs.samplerKind) out.samplerKind[kv.first] = kv.second;
    for (auto& kv : fs.samplerSlots) out.samplerSlots[kv.first] = kv.second;
    for (auto& b : fs.uniformBlocks) {
        bool dup = false;
        for (auto& ob : out.uniformBlocks) if (ob.name == b.name) { dup = true; break; }
        if (!dup) out.uniformBlocks.push_back(b);
    }
    for (auto& b : fs.storageBlocks) {
        bool dup = false;
        for (auto& ob : out.storageBlocks) if (ob.name == b.name) { dup = true; break; }
        if (!dup) out.storageBlocks.push_back(b);
    }
    drawProg = 0x80000000u | pipId;
    return true;
}

// P-Tess T4a/T4b: draw GL_PATCHES bằng Metal tessellation thật.
// TCS chạy như compute pass (factors + control-point outputs), rồi render pass
// dùng post-tessellation vertex (TES) + drawPatches. Subset: triangles,
// T4a: VS không attribute / TCS không in. T4b: VS capture compute + attribute +
// gl_in + indexed/baseVertex + uniform/sampler/UBO/SSBO/image. Atomic counter và
// FBO khác default vẫn bị chặn rõ (T4b stage 2d/3).
// float → IEEE half (tess factor mặc định; giá trị GL thường 1..64).
static uint16_t FloatToHalfBits(float f) {
    if (!(f > 0.0f)) return 0;
    int e = 0;
    float m = std::frexp(f, &e); // f = m*2^e, m in [0.5,1)
    int exp = e - 1;
    if (exp > 15) return 0x7C00;
    if (exp < -14) {
        float scaled = f * 16777216.0f; // 2^24
        if (scaled >= 1024.0f) return 0x03FF;
        return (uint16_t)(scaled + 0.5f);
    }
    uint32_t mant = (uint32_t)((m * 2.0f - 1.0f) * 1024.0f + 0.5f);
    if (mant >= 1024) { mant = 0; ++exp; }
    return (uint16_t)(((exp + 15) << 10) | mant);
}

static size_t TessTypeSize(const std::string& t) {
    if (t == "float" || t == "int" || t == "uint") return 4;
    if (t == "vec2" || t == "ivec2" || t == "uvec2" ||
        t == "float2" || t == "int2" || t == "uint2") return 8;
    if (t == "vec3" || t == "ivec3" || t == "uvec3" ||
        t == "float3" || t == "int3" || t == "uint3") return 16; // MSL float3 = 16B
    if (t == "vec4" || t == "ivec4" || t == "uvec4" ||
        t == "float4" || t == "int4" || t == "uint4") return 16;
    return 0;
}
struct TGLMTTessAttrDesc {
    uint32_t type, size, normalized, stride, offset, binding, divisor, pad;
    float current[4];
};
struct TGLMTTessDrawInfo {
    uint32_t indexed, indexType;
    int32_t first, baseVertex;
    uint32_t count, baseInstance, instanceCount, pad1;
};
static bool AppleDrawTess(Context& c, ProgramObject& pr, metal::IRenderTarget* target,
                          GLenum mode, GLsizei count, bool indexed, GLenum indexType,
                          const void* indexData, size_t indexByteOff, GLuint eboId,
                          GLint baseVertex, GLint first, GLsizei inst,
                          GLuint baseInstance) {
    if (mode != 0x000E /*PATCHES*/) return false;
    if (inst == 0) return true;
    if (inst < 0) return false;
    if (!pr.appleTCS || !pr.appleTCSPipeline || !pr.appleTES || !pr.appleFS) return false;
    const uint32_t outputCP = (pr.tessControlPoints > 0) ? (uint32_t)pr.tessControlPoints : 3u;
    const uint32_t inputCP = (uint32_t)(c.state.PatchVertices() > 0 ? c.state.PatchVertices() : 3);
    if (count <= 0 || count % (GLsizei)inputCP != 0) return true;
    const uint32_t patchCount = (uint32_t)(count / (GLsizei)inputCP);
    const uint32_t totalPatches = patchCount * (uint32_t)inst;
    const uint32_t inputVerts = (uint32_t)count * (uint32_t)inst;
    const uint32_t outputVerts = totalPatches * outputCP;
    const size_t factorStride = (pr.tessPatchType == 4) ? 12u : 8u;
    // Control point / patch outputs: 1 buffer mỗi slot, dùng chung TCS↔TES.
    std::vector<std::shared_ptr<metal::IBuffer>> keep;
    std::map<std::string, metal::IBuffer*> byName;   // TCS/TES outputs
    std::map<std::string, metal::IBuffer*> captureByName; // VS prepass (TCS/TES gl_in)
    std::map<std::string, metal::IBuffer*> tcsInByName;
    std::map<int, metal::IBuffer*> bySlot;
    auto alloc = [&](size_t bytes) -> metal::IBuffer* {
        auto b = c.device->newBuffer(bytes ? bytes : 16, metal::StorageMode::Shared);
        if (!b) return nullptr;
        keep.push_back(b);
        return b.get();
    };
    // T4b stage 2: mỗi stage có TGLMTUniforms riêng. Copy đúng byte đã set qua
    // glUniform* (pr.uniforms[loc]) vào buffer stage-local; chưa set = zero (GL).
    auto makeUniformBuffer = [&](const std::vector<ProgramObject::StageUniform>& list,
                                 size_t bytes) -> metal::IBuffer* {
        size_t sz = std::max<size_t>(16, (bytes + 15u) & ~size_t(15));
        std::vector<uint8_t> data(sz, 0);
        for (auto& e : list) {
            auto lit = pr.uniformLoc.find(e.name);
            if (lit == pr.uniformLoc.end()) continue;
            auto uit = pr.uniforms.find(lit->second);
            if (uit == pr.uniforms.end() || uit->second.bytes.empty()) continue;
            // Ma trận: GL column-major chặt → MSL cột stride 16 (xem draw path).
            int mcols = 0, mrows = 0;
            if (!e.glslType.empty() && GlslMatrixDims(e.glslType, mcols, mrows)) {
                const size_t tight = (size_t)mcols * (size_t)mrows * sizeof(float);
                const size_t mslMat = MslMatrixSize(e.glslType);
                const size_t count = (e.arraySize > 0) ? (size_t)e.arraySize : 1;
                if (e.offset + mslMat * count > data.size()) continue;
                if (uit->second.bytes.size() < tight * count) continue;
                for (size_t i = 0; i < count; ++i)
                    PackGlslMatrixToMsl(e.glslType,
                                        uit->second.bytes.data() + i * tight, tight,
                                        data.data() + e.offset + i * mslMat, mslMat);
                continue;
            }
            size_t n = e.size < uit->second.bytes.size() ? e.size : uit->second.bytes.size();
            if (e.offset + n <= data.size()) memcpy(data.data() + e.offset, uit->second.bytes.data(), n);
        }
        auto b = c.device->newBufferWithBytes(data.data(), data.size(),
                                              metal::StorageMode::Shared);
        if (!b) return nullptr;
        keep.push_back(b);
        return b.get();
    };
    metal::IBuffer* vsUB = makeUniformBuffer(pr.vsUniforms, pr.vsUniformBytes);
    metal::IBuffer* tcsUB = makeUniformBuffer(pr.tcsUniforms, pr.tcsUniformBytes);
    metal::IBuffer* tesUB = makeUniformBuffer(pr.tesUniforms, pr.tesUniformBytes);
    metal::IBuffer* fsUB = makeUniformBuffer(pr.fsUniforms, pr.fsUniformBytes);
    if (!vsUB || !tcsUB || !tesUB || !fsUB) return false;
    // T4b stage 2: sampler theo unit GL → texture/sampler slot của từng stage.
    // Thiếu/không khớp → fallback đen (giống draw path thường), không bỏ trống.
    c.FlushAllTextureStaging();
    c.FlushAllBufferStaging();
    auto resolveSampler = [&](const ProgramObject::StageSampler& s,
                              std::shared_ptr<metal::ITexture>& hold,
                              std::shared_ptr<metal::ISamplerState>& ss) -> metal::ITexture* {
        auto uit = pr.samplerUnits.find(s.name);
        GLuint unit = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
        const TextureObject* txp = nullptr;
        metal::ITexture* gpu = nullptr;
        if (unit < 32) {
            GLuint texId = c.state.BoundTexture(unit, KindTarget(s.kind));
            auto tit = c.textures.find(texId);
            if (tit != c.textures.end() && tit->second.gpu) {
                txp = &tit->second;
                gpu = txp->gpu.get();
                // Đánh dấu texture đang được GPU đọc (guard in-flight write ở
                // gl_texture: upload replaceRegion phải chờ khi gen này còn).
                c.StampTextureRead(tit->second, texId);
                c.NoteTextureUsed(texId);
            }
        }
        if (!gpu) {
            hold = FallbackForKind(c, s.kind);
            gpu = hold.get();
            if (!gpu) return nullptr;
            static thread_local TextureObject dummy;
            ss = SamplerForUnit(c, 0, dummy, s.kind == 'S');
        } else {
            ss = SamplerForUnit(c, unit, *txp, s.kind == 'S');
        }
        return gpu;
    };
    auto bindComputeSamplers = [&](metal::IComputeEncoder* ce,
                                   const std::vector<ProgramObject::StageSampler>& list) {
        for (auto& s : list) {
            std::shared_ptr<metal::ITexture> hold;
            std::shared_ptr<metal::ISamplerState> ss;
            auto* gpu = resolveSampler(s, hold, ss);
            if (!gpu) continue;
            ce->setTexture(gpu, (uint32_t)s.texSlot);
            if (ss && s.sampSlot >= 0) ce->setSamplerState(ss.get(), (uint32_t)s.sampSlot);
        }
    };
    auto bindVertexSamplers = [&](metal::IRenderEncoder* enc,
                                  const std::vector<ProgramObject::StageSampler>& list) {
        for (auto& s : list) {
            std::shared_ptr<metal::ITexture> hold;
            std::shared_ptr<metal::ISamplerState> ss;
            auto* gpu = resolveSampler(s, hold, ss);
            if (!gpu) continue;
            enc->setVertexTexture(gpu, (uint32_t)s.texSlot);
            if (ss && s.sampSlot >= 0) enc->setVertexSamplerState(ss.get(), (uint32_t)s.sampSlot);
        }
    };
    auto bindFragmentSamplers = [&](metal::IRenderEncoder* enc,
                                    const std::vector<ProgramObject::StageSampler>& list) {
        for (auto& s : list) {
            std::shared_ptr<metal::ITexture> hold;
            std::shared_ptr<metal::ISamplerState> ss;
            auto* gpu = resolveSampler(s, hold, ss);
            if (!gpu) continue;
            enc->setFragmentTexture(gpu, (uint32_t)s.texSlot);
            if (ss && s.sampSlot >= 0) enc->setFragmentSamplerState(ss.get(), (uint32_t)s.sampSlot);
        }
    };
    auto resolveImage = [&](const ProgramObject::ImageSlot& im) -> metal::ITexture* {
        auto bit = c.imageBindPoints.find((GLuint)im.binding);
        if (bit != c.imageBindPoints.end() && bit->second.texture) {
            auto tit = c.textures.find(bit->second.texture);
            if (tit != c.textures.end() && tit->second.gpu) {
                c.StampTextureRead(tit->second, bit->second.texture); // image load đọc texture này
                c.NoteTextureUsed(bit->second.texture);
                return tit->second.gpu.get();
            }
        }
        auto fb = FallbackBlackTex(c);
        return fb ? fb.get() : nullptr;
    };
    auto bindComputeImages = [&](metal::IComputeEncoder* ce,
                                 const std::vector<ProgramObject::ImageSlot>& list) {
        for (auto& im : list) if (auto* gpu = resolveImage(im)) ce->setTexture(gpu, (uint32_t)im.slot);
    };
    auto bindVertexImages = [&](metal::IRenderEncoder* enc,
                                const std::vector<ProgramObject::ImageSlot>& list) {
        for (auto& im : list) if (auto* gpu = resolveImage(im)) enc->setVertexTexture(gpu, (uint32_t)im.slot);
    };
    auto bindFragmentImages = [&](metal::IRenderEncoder* enc,
                                  const std::vector<ProgramObject::ImageSlot>& list) {
        for (auto& im : list) if (auto* gpu = resolveImage(im)) enc->setFragmentTexture(gpu, (uint32_t)im.slot);
    };
    struct TessAtomicBind { metal::IBuffer* buf = nullptr; size_t off = 0; };
    auto resolveAtomic = [&](const ProgramObject::AtomicSlot& as) -> TessAtomicBind {
        TessAtomicBind r;
        auto it = c.atomicBindPoints.find((GLuint)as.binding);
        if (it == c.atomicBindPoints.end() || !it->second.buffer) return r;
        auto bt = c.buffers.find(it->second.buffer);
        if (bt == c.buffers.end() || !bt->second.gpu) return r;
        r.buf = bt->second.gpu.get();
        r.off = (size_t)it->second.offset + (size_t)as.offset;
        StampBufferPoolGen(c, it->second.buffer, bt->second);
        c.NoteBufferUsed(it->second.buffer);
        c.NoteComputeWriter(it->second.buffer);
        return r;
    };
    auto bindComputeAtomics = [&](metal::IComputeEncoder* ce,
                                  const std::vector<ProgramObject::AtomicSlot>& list) {
        for (auto& as : list) {
            auto r = resolveAtomic(as);
            if (r.buf) ce->setBuffer(r.buf, (uint32_t)as.slot, r.off);
            else {
                auto zb = FallbackZeroBuf(c, (size_t)as.offset + 4);
                if (zb) ce->setBuffer(zb.get(), (uint32_t)as.slot);
            }
        }
    };
    auto bindVertexAtomics = [&](metal::IRenderEncoder* enc,
                                 const std::vector<ProgramObject::AtomicSlot>& list) {
        for (auto& as : list) {
            auto r = resolveAtomic(as);
            if (r.buf) enc->setVertexBuffer(r.buf, r.off, (uint32_t)as.slot);
            else {
                auto zb = FallbackZeroBuf(c, (size_t)as.offset + 4);
                if (zb) enc->setVertexBuffer(zb.get(), 0, (uint32_t)as.slot);
            }
        }
    };
    auto bindFragmentAtomics = [&](metal::IRenderEncoder* enc,
                                   const std::vector<ProgramObject::AtomicSlot>& list) {
        for (auto& as : list) {
            auto r = resolveAtomic(as);
            if (r.buf) enc->setFragmentBuffer(r.buf, r.off, (uint32_t)as.slot);
            else {
                auto zb = FallbackZeroBuf(c, (size_t)as.offset + 4);
                if (zb) enc->setFragmentBuffer(zb.get(), 0, (uint32_t)as.slot);
            }
        }
    };
    // T4b stage 2b: UBO bind theo GL binding point; thiếu/ngắn hơn block thật →
    // zero fallback (tránh OOB A11), đúng tinh thần draw path thường.
    struct TessUboBind { metal::IBuffer* buf = nullptr; size_t off = 0; };
    auto resolveBlock = [&](const ProgramObject::StageBlockSlot& sb) -> TessUboBind {
        TessUboBind r;
        GLuint binding = 0;
        size_t need = 0;
        if (sb.isStorage) {
            bool found = false;
            for (auto& b : pr.storageBlocks)
                if (b.name == sb.name) {
                    binding = pr.EffectiveSsboBinding(b.name, b.layoutBinding);
                    need = b.size;
                    found = true;
                    break;
                }
            if (!found) return r;
            auto bit = c.storageBindPoints.find(binding);
            if (bit == c.storageBindPoints.end() || !bit->second.buffer) return r;
            auto t = c.buffers.find(bit->second.buffer);
            if (t == c.buffers.end() || !t->second.gpu) return r;
            r.buf = t->second.gpu.get();
            r.off = bit->second.offset;
            c.NoteComputeWriter(bit->second.buffer);
        } else {
            const ProgramObject::UniformBlock* ub = nullptr;
            for (auto& b : pr.uniformBlocks) if (b.name == sb.name) { ub = &b; break; }
            if (!ub) return r;
            auto bit = c.uniformBindPoints.find(ub->binding);
            if (bit == c.uniformBindPoints.end() || !bit->second.buffer) return r;
            auto t = c.buffers.find(bit->second.buffer);
            if (t == c.buffers.end() || !t->second.gpu) return r;
            need = ub->trueSize ? ub->trueSize : ub->minSize;
            if (BufferLen(t->second) < bit->second.offset + need) return r;
            r.buf = t->second.gpu.get();
            r.off = bit->second.offset;
            c.NoteBufferUsed(bit->second.buffer);
        }
        return r;
    };
    auto bindComputeBlocks = [&](metal::IComputeEncoder* ce,
                                 const std::vector<ProgramObject::StageBlockSlot>& list) {
        for (auto& sb : list) {
            if (sb.slot < 0 || sb.slot > 30) {
                ++c.appleStats.miscFail;
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawTess: block " + sb.name + " slot>30 bo qua (khong bind duoc)");
                continue;
            }
            auto r = resolveBlock(sb);
            if (r.buf) ce->setBuffer(r.buf, (uint32_t)sb.slot, r.off);
            else {
                auto zb = FallbackZeroBuf(c, BlockNeedBytes(pr, sb.name));
                if (zb) ce->setBuffer(zb.get(), (uint32_t)sb.slot);
            }
        }
    };
    auto bindVertexBlocks = [&](metal::IRenderEncoder* enc,
                                const std::vector<ProgramObject::StageBlockSlot>& list) {
        for (auto& sb : list) {
            if (sb.slot < 0 || sb.slot > 30) {
                ++c.appleStats.miscFail;
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawTess: block " + sb.name + " slot>30 bo qua (khong bind duoc)");
                continue;
            }
            auto r = resolveBlock(sb);
            if (r.buf) enc->setVertexBuffer(r.buf, r.off, (uint32_t)sb.slot);
            else {
                auto zb = FallbackZeroBuf(c, BlockNeedBytes(pr, sb.name));
                if (zb) enc->setVertexBuffer(zb.get(), 0, (uint32_t)sb.slot);
            }
        }
    };
    auto bindFragmentBlocks = [&](metal::IRenderEncoder* enc,
                                  const std::vector<ProgramObject::StageBlockSlot>& list) {
        for (auto& sb : list) {
            if (sb.slot < 0 || sb.slot > 30) {
                ++c.appleStats.miscFail;
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawTess: block " + sb.name + " slot>30 bo qua (khong bind duoc)");
                continue;
            }
            auto r = resolveBlock(sb);
            if (r.buf) enc->setFragmentBuffer(r.buf, r.off, (uint32_t)sb.slot);
            else {
                auto zb = FallbackZeroBuf(c, BlockNeedBytes(pr, sb.name));
                if (zb) enc->setFragmentBuffer(zb.get(), 0, (uint32_t)sb.slot);
            }
        }
    };
    for (auto& s : pr.tessSlots) {
        if (!s.isControl || s.isInput) continue;
        size_t es = TessTypeSize(s.type);
        if (!es) return false;
        size_t per = (size_t)(s.isPatch ? (s.count > 0 ? s.count : 1) : outputCP);
        metal::IBuffer* b = alloc((size_t)totalPatches * per * es);
        if (!b) return false;
        bySlot[s.slot] = b;
        byName[s.name] = b; // cả per-vertex và patch: TES đọc patch[pid]
    }
    // GL_PATCH_DEFAULT_OUTER/INNER_LEVEL: TCS có thể chỉ ghi một phần level;
    // các level còn lại giữ default (mặc định 1.0). Metal không tự điền.
    std::vector<uint16_t> fdata((size_t)totalPatches * (factorStride / 2), 0);
    const float* dOuter = c.state.PatchDefaultOuter();
    const float* dInner = c.state.PatchDefaultInner();
    for (uint32_t p = 0; p < totalPatches; ++p) {
        uint16_t* dst = fdata.data() + (size_t)p * (factorStride / 2);
        if (pr.tessPatchType == 4) {
            for (int i = 0; i < 4; ++i) dst[i] = FloatToHalfBits(dOuter[i]);
            for (int i = 0; i < 2; ++i) dst[4 + i] = FloatToHalfBits(dInner[i]);
        } else {
            for (int i = 0; i < 3; ++i) dst[i] = FloatToHalfBits(dOuter[i]);
            dst[3] = FloatToHalfBits(dInner[0]);
        }
    }
    auto factorsSp = c.device->newBufferWithBytes(fdata.data(), fdata.size() * sizeof(uint16_t),
                                                  metal::StorageMode::Shared);
    if (!factorsSp) return false;
    keep.push_back(factorsSp);
    auto* factors = factorsSp.get();
    // D-014 Phase 3: buffer nội bộ TCS/TES (SPIRV-Cross): spvOut 28,
    // spvPatchOut 27, spvIndirectParams 29; TES đọc spvIn 22 / spvPatchIn 20.
    metal::IBuffer* rawOut = nullptr;
    metal::IBuffer* rawPatchOut = nullptr;
    metal::IBuffer* rawIndirect = nullptr;
    metal::IBuffer* rawIn = nullptr;
    if (pr.rawTess) {
        if (pr.rawTessReadsInput) {
            const size_t inStride = pr.rawTessInStride ? pr.rawTessInStride : 16;
            rawIn = alloc((size_t)inputVerts * inStride);
            if (!rawIn) return false;
        }
        const size_t outStride = pr.rawTessOutStride ? pr.rawTessOutStride : 16;
        rawOut = alloc((size_t)totalPatches * outputCP * outStride);
        if (!rawOut) return false;
        if (pr.rawTessHasPatchOut) {
            const size_t ps = pr.rawTessPatchOutStride ? pr.rawTessPatchOutStride : 16;
            rawPatchOut = alloc((size_t)totalPatches * ps);
            if (!rawPatchOut) return false;
        }
        uint32_t counts[2] = {inputCP, totalPatches};
        auto ib = c.device->newBufferWithBytes(counts, sizeof(counts),
                                               metal::StorageMode::Shared);
        if (!ib) return false;
        keep.push_back(ib);
        rawIndirect = ib.get();
    }
    // T4b: VS prepass → buffer capture. Kernel tự fetch attribute qua descriptor
    // (binding + relativeOffset), nên không cần Metal vertex descriptor.
    if (!pr.vsCaptureSlots.empty()) {
        if (!pr.appleVSCapturePipeline || pr.vsCaptureIndexSlot < 0 ||
            pr.vsCaptureDrawSlot < 0 || pr.vsCaptureDescSlot < 0) return false;
        GLuint vao = c.state.BoundVAO();
        auto vaoIt = c.vaos.find(vao);
        if (vaoIt == c.vaos.end()) {
            c.errors.Record(0x0502); // thiếu VAO (app state) — INVALID_OPERATION
            c.appleStats.miscFail++; return false;
        }
        VertexArrayObject& v = vaoIt->second;
        c.FlushAllBufferStaging();
        c.FlushAllTextureStaging();
        auto GLTypeSize = [](GLenum t) -> uint32_t {
            switch (t) {
                case 0x1400: case 0x1401: return 1;
                case 0x1402: case 0x1403: case 0x140B: return 2;
                case 0x1404: case 0x1405: case 0x1406: case 0x140C: return 4;
                default: return 0; // packed/double chưa hỗ trợ trong capture T4b
            }
        };
        TGLMTTessAttrDesc desc[16] = {};
        metal::IBuffer* bindBuf[16] = {};
        size_t bindOff[16] = {};
        for (int i = 0; i < 16; ++i) {
            const VertexAttrib& a = v.attribs[i];
            if (!a.enabled) continue;
            auto bit = c.buffers.find(a.buffer);
            if (bit == c.buffers.end() || !bit->second.gpu) {
                c.errors.Record(0x0502); // attrib enabled không có buffer — INVALID_OPERATION
                c.appleStats.miscFail++; return false;
            }
            uint32_t ts = GLTypeSize(a.type);
            if (!ts) return false;
            size_t base = 0;
            if (a.binding < v.bindings.size() && v.bindings[a.binding].offset > 0)
                base = (size_t)v.bindings[a.binding].offset;
            uint32_t stride = (uint32_t)a.stride;
            if (!stride) stride = (uint32_t)a.size * ts;
            GLuint divisor = a.divisor;
            if (!divisor && a.binding < v.bindings.size()) divisor = v.bindings[a.binding].divisor;
            desc[i] = {a.type, (uint32_t)a.size, (uint32_t)(a.normalized ? 1 : 0),
                       stride, (uint32_t)a.relativeOffset, a.binding, divisor, 0,
                       {0.0f, 0.0f, 0.0f, 1.0f}};
            if (a.binding < 16 && !bindBuf[a.binding]) {
                bindBuf[a.binding] = bit->second.gpu.get();
                StampBufferPoolGen(c, a.buffer, bit->second); // tess vertex bind từ pool slot
                bindOff[a.binding] = base;
            }
        }
        // Active attribute nhưng GL array tắt: GL dùng current generic value
        // (glVertexAttrib4f/I4*), không phải zero. Capture kernel đọc current
        // qua descriptor sentinel binding 0xFFFFFFFF.
        for (auto& fa : pr.attribFill) {
            if (fa.loc < 0 || fa.loc > 15) continue;
            if (v.attribs[fa.loc].enabled) continue;
            double cur[4] = {0.0, 0.0, 0.0, 1.0};
            c.state.GetShadow(0x8626 /*CURRENT_VERTEX_ATTRIB*/, cur, sizeof(cur), fa.loc);
            desc[fa.loc].type = fa.cls == 0 ? 0x1406 : (fa.cls == 1 ? 0x1404 : 0x1405);
            desc[fa.loc].size = fa.comps;
            desc[fa.loc].binding = 0xFFFFFFFFu;
            desc[fa.loc].current[0] = (float)cur[0];
            desc[fa.loc].current[1] = (float)cur[1];
            desc[fa.loc].current[2] = (float)cur[2];
            desc[fa.loc].current[3] = (float)cur[3];
        }
        metal::IBuffer* zero = alloc(16);
        if (!zero) return false;
        for (int b = 0; b < 16; ++b)
            if (!bindBuf[b]) { bindBuf[b] = zero; bindOff[b] = 0; }
        auto descSp = c.device->newBufferWithBytes(desc, sizeof(desc),
                                                   metal::StorageMode::Shared);
        auto* descBuf = descSp.get();
        if (!descBuf) return false;
        keep.push_back(descSp);
        TGLMTTessDrawInfo di{};
        di.indexed = indexed ? 1u : 0u;
        di.indexType = indexType;
        di.first = first;
        di.baseVertex = baseVertex;
        di.count = (uint32_t)count;
        di.baseInstance = baseInstance;
        di.instanceCount = (uint32_t)inst;
        auto drawSp = c.device->newBufferWithBytes(&di, sizeof(di),
                                                   metal::StorageMode::Shared);
        auto* drawBuf = drawSp.get();
        if (!drawBuf) return false;
        keep.push_back(drawSp);
        metal::IBuffer* indexBuf = zero;
        size_t indexOff = 0;
        if (indexed) {
            if (indexType != 0x1403 && indexType != 0x1405) return false;
            if (eboId) {
                auto bit = c.buffers.find(eboId);
                if (bit == c.buffers.end() || !bit->second.gpu) return false;
                indexBuf = bit->second.gpu.get();
                StampBufferPoolGen(c, eboId, bit->second); // tess index bind từ pool slot
                indexOff = indexByteOff;
            } else {
                if (!indexData) return false;
                size_t elem = (indexType == 0x1403) ? 2 : 4;
                auto ib = c.device->newBufferWithBytes(indexData, (size_t)count * elem,
                                                       metal::StorageMode::Shared);
                if (!ib) return false;
                keep.push_back(ib);
                indexBuf = ib.get();
            }
        }
        for (auto& s : pr.vsCaptureSlots) {
            size_t es = TessTypeSize(s.type);
            if (!es) return false;
            if (s.slot <= 16 || s.slot >= pr.vsCaptureIndexSlot) return false;
            metal::IBuffer* b = alloc((size_t)inputVerts * es);
            if (!b) return false;
            captureByName[s.name] = b;
        }
        auto ce = c.device->makeComputeEncoder();
        if (!ce) return false;
        ce->setPipeline(pr.appleVSCapturePipeline.get());
        for (int b = 0; b < 16; ++b)
            ce->setBuffer(bindBuf[b], (uint32_t)b, bindOff[b]);
        ce->setBuffer(vsUB, 16);
        for (auto& s : pr.vsCaptureSlots) {
            auto it = captureByName.find(s.name);
            if (it == captureByName.end()) return false;
            ce->setBuffer(it->second, (uint32_t)s.slot);
        }
        bindComputeSamplers(ce.get(), pr.vsCaptureSamplers);
        bindComputeImages(ce.get(), pr.vsImages);
        bindComputeBlocks(ce.get(), pr.vsShaderBlocks);
        bindComputeAtomics(ce.get(), pr.vsAtomics);
        ce->setBuffer(indexBuf, (uint32_t)pr.vsCaptureIndexSlot, indexOff);
        ce->setBuffer(drawBuf, (uint32_t)pr.vsCaptureDrawSlot);
        ce->setBuffer(descBuf, (uint32_t)pr.vsCaptureDescSlot);
        if (pr.rawTessReadsInput)
            ce->setBuffer(rawIn, (uint32_t)(pr.rawTessCaptureSlot >= 0
                                                ? pr.rawTessCaptureSlot
                                                : 27));
        uint32_t groups = (uint32_t)(((size_t)inputVerts + 63) / 64);
        ce->dispatchGroups3D(groups, 1, 1, 64, 1, 1);
        if (!ce->endAndCommit()) return false;
        // TCS đọc chính buffer capture theo slot của nó (khác số slot cũng được).
        // Map RIÊNG: passthrough TCS in/out cùng tên không được đè buffer input.
        for (auto& s : pr.tessSlots) {
            if (!s.isControl || !s.isInput) continue;
            auto it = captureByName.find(s.name);
            if (it == captureByName.end()) return false;
            tcsInByName[s.name] = it->second;
        }
    }
    // TCS compute pass.
    {
        auto ce = c.device->makeComputeEncoder();
        if (!ce) return false;
        ce->setPipeline(pr.appleTCSPipeline.get());
        ce->setBuffer(tcsUB, 16);
        bindComputeSamplers(ce.get(), pr.tcsSamplers);
        bindComputeImages(ce.get(), pr.tcsImages);
        bindComputeBlocks(ce.get(), pr.tcsShaderBlocks);
        bindComputeAtomics(ce.get(), pr.tcsAtomics);
        if (pr.tessFactorSlot >= 0) ce->setBuffer(factors, (uint32_t)pr.tessFactorSlot);
        if (pr.rawTess) {
            if (pr.rawTessReadsInput) ce->setBuffer(rawIn, 22);
            ce->setBuffer(rawOut, 28);
            if (rawPatchOut) ce->setBuffer(rawPatchOut, 27);
            ce->setBuffer(rawIndirect, 29);
            ce->dispatchGroups3D(totalPatches, 1, 1, outputCP, 1, 1);
        } else {
            // GL_PATCH_VERTICES (input CP) — converter index mảng input bằng runtime.
            uint32_t tcsCounts[2] = {inputCP, patchCount};
            auto icp = c.device->newBufferWithBytes(tcsCounts, sizeof(tcsCounts),
                                                    metal::StorageMode::Shared);
            if (!icp) return false;
            keep.push_back(icp);
            ce->setBuffer(icp.get(), 30);
            for (auto& s : pr.tessSlots) {
                if (!s.isControl || s.isInput) continue;
                auto it = bySlot.find(s.slot);
                if (it != bySlot.end()) ce->setBuffer(it->second, (uint32_t)s.slot);
            }
            for (auto& s : pr.tessSlots) {
                if (!s.isControl || !s.isInput) continue;
                auto it = tcsInByName.find(s.name);
                if (it != tcsInByName.end()) ce->setBuffer(it->second, (uint32_t)s.slot);
            }
            ce->dispatchGroups3D(1, totalPatches, 1, outputCP, 1, 1);
        }
        if (!ce->endAndCommit()) return false;
    }
    metal::PixelFormat colorFmts[8] = {};
    uint32_t colorCount = target->colorCount();
    if (colorCount == 0) colorCount = 1;
    if (colorCount > 8) colorCount = 8;
    for (uint32_t i = 0; i < colorCount; ++i) {
        auto* ct = target->colorTexture(i);
        colorFmts[i] = ct ? ct->pixelFormat() : metal::PixelFormat::Invalid;
    }
    auto pipe = c.device->makeTessPipeline(pr.appleTES.get(), "TGLMT_tes",
                                           pr.appleFS.get(), "TGLMT_fs",
                                           colorFmts[0], outputCP,
                                           target->sampleCount(), colorFmts, colorCount,
                                           (uint32_t)pr.tessSpacing, target->hasDepth(),
                                           false /* GL TES không dùng stage_in */);
    if (!pipe) { c.appleStats.noPipeline++; return false; }
    metal::ClearColor cc{(double)c.clearColor[0], (double)c.clearColor[1],
                         (double)c.clearColor[2], (double)c.clearColor[3]};
    SyncTargetSamplePositions(c, target);
    auto enc = c.device->makeRenderEncoderActions(target, pipe.get(), cc, 1.0,
                                                   metal::LoadOp::Load, metal::LoadOp::Load);
    if (!enc) { c.appleStats.miscFail++; return false; }
    metal::Viewport vp{0, 0, (double)target->width(), (double)target->height(), 0, 1};
    enc->setViewport(vp);
    // Cull/front-face: tess encoder trước đây bỏ qua GL_CULL_FACE. Layout(cw)
    // đảo winding semantics; đổi front-facing winding để cull/gl_FrontFacing đúng.
    {
        bool cullOn = c.state.IsEnabled(0x0B44 /*CULL_FACE*/);
        uint32_t cullM = c.state.CullMode();
        uint32_t frontF = c.state.FrontFace();
        if (pr.tessVertexOrder == 1)
            frontF = (frontF == 0x0900) ? 0x0901u : 0x0900u;
        if (c.state.ClipOrigin() != 0x8CA2)
            frontF = (frontF == 0x0900) ? 0x0901u : 0x0900u;
        enc->setCullMode(cullOn, cullM, frontF);
    }
    // TES gl_in = TCS gl_out nếu TCS có ghi, ngược lại VS capture (TCS không
    // ghi gl_out thì control-point position vẫn là giá trị VS ban đầu).
    for (auto& s : pr.tessSlots) {
        if (!s.isInput || !s.isGlIn) continue;
        auto outIt = byName.find(s.name);
        if (outIt != byName.end()) {
            enc->setVertexBuffer(outIt->second, 0, (uint32_t)s.slot);
            continue;
        }
        auto it = captureByName.find(s.name);
        if (it == captureByName.end()) return false;
        enc->setVertexBuffer(it->second, 0, (uint32_t)s.slot);
    }
    enc->setVertexBuffer(tesUB, 0, 16);
    if (pr.tesFactorSlot >= 0)
        enc->setVertexBuffer(factors, 0, (uint32_t)pr.tesFactorSlot);
    if (!pr.rawTess) {
        uint32_t tesCounts[2] = {outputCP, patchCount};
        auto ocp = c.device->newBufferWithBytes(tesCounts, sizeof(tesCounts),
                                                metal::StorageMode::Shared);
        if (!ocp) return false;
        keep.push_back(ocp);
        enc->setVertexBuffer(ocp.get(), 0, 30);
    }
    enc->setFragmentBuffer(fsUB, 0, 16);
    bindVertexSamplers(enc.get(), pr.tesSamplers);
    bindFragmentSamplers(enc.get(), pr.fsTessSamplers);
    bindVertexImages(enc.get(), pr.tesImages);
    bindFragmentImages(enc.get(), pr.fsImages);
    bindVertexBlocks(enc.get(), pr.tesShaderBlocks);
    bindFragmentBlocks(enc.get(), pr.fsShaderBlocks);
    bindVertexAtomics(enc.get(), pr.tesAtomics);
    bindFragmentAtomics(enc.get(), pr.fsAtomics);
    // Bind lại tess I/O sau cùng: các resource khác (UBO/factor/count) có thể
    // dùng slot lân cận; bind cuối bảo đảm input của TES không bị ghi đè.
    for (auto& s : pr.tessSlots) {
        if (s.isControl || !s.isInput || s.isGlIn) continue;
        auto it = byName.find(s.name);
        if (it != byName.end()) enc->setVertexBuffer(it->second, 0, (uint32_t)s.slot);
    }
    if (pr.rawTess) {
        if (pr.rawTessTesReadsInput) enc->setVertexBuffer(rawOut, 0, 22);
        if (pr.rawTessHasPatchIn) enc->setVertexBuffer(rawPatchOut, 0, 20);
    }
    // PerPatch bắt buộc instanceStride = 0 (factors các patch liền nhau).
    enc->setTessellationFactorBuffer(factors, 0, 0);
    enc->drawPatches(outputCP, 0, totalPatches);
    if (!enc->endAndCommit()) return false;
    return true;
}


// XFB capture: Metal không có transform feedback; compute prepass chạy đúng VS
// (attribute + uniform + resource bindings) và pack các varying đã chọn vào
// buffer XFB. Giai đoạn này chỉ VS-only; GS/TES capture phải chạy sau stage đó.
static size_t XfbGLSize(const std::string& t) {
    if (t == "float" || t == "int" || t == "uint") return 4;
    if (t == "vec2" || t == "ivec2" || t == "uvec2" ||
        t == "float2" || t == "int2" || t == "uint2") return 8;
    if (t == "vec3" || t == "ivec3" || t == "uvec3" ||
        t == "float3" || t == "int3" || t == "uint3") return 12;
    if (t == "vec4" || t == "ivec4" || t == "uvec4" ||
        t == "float4" || t == "int4" || t == "uint4") return 16;
    return 0;
}
static bool XfbMatrixDims(const std::string& t, int& cols, int& rows) {
    int c = 0, r = 0;
    if (sscanf(t.c_str(), "float%dx%d", &c, &r) == 2 && c >= 2 && c <= 4 && r >= 2 && r <= 4) {
        cols = c; rows = r; return true;
    }
    return false;
}
static size_t XfbSlotElemGLSize(const std::string& type) {
    int c = 0, r = 0;
    if (XfbMatrixDims(type, c, r)) return (size_t)(4 * c * r);
    return XfbGLSize(type);
}
static size_t XfbSlotElemSrcSize(const std::string& type) {
    int c = 0, r = 0;
    if (XfbMatrixDims(type, c, r)) return (size_t)(4 * c * r); // capture ghi scalar packed
    return TessTypeSize(type);
}
static size_t XfbSlotSrcSize(const ProgramObject::VsCaptureSlot& s) {
    size_t n = XfbSlotElemSrcSize(s.type);
    if (!n) return 0;
    return n * (size_t)(s.arraySize > 0 ? s.arraySize : 1);
}
static bool XfbArrayElement(const std::string& name, std::string& base, int& index) {
    size_t lb = name.rfind('[');
    if (lb == std::string::npos || name.empty() || name.back() != ']') return false;
    std::string ns = name.substr(lb + 1, name.size() - lb - 2);
    if (ns.empty()) return false;
    for (char ch : ns) if (!isdigit((unsigned char)ch)) return false;
    base = name.substr(0, lb);
    index = atoi(ns.c_str());
    return !base.empty();
}
static uint64_t XfbPrimCount(GLenum mode, GLsizei count) {
    switch (mode) {
        case 0x0000: return (uint64_t)count;
        case 0x0001: return (uint64_t)count / 2;
        case 0x0002: return count < 2 ? 0 : (count == 2 ? 1u : (uint64_t)count);
        case 0x0003: return count >= 2 ? (uint64_t)count - 1 : 0;
        case 0x0004: return (uint64_t)count / 3;
        case 0x0005: case 0x0006: return count >= 3 ? (uint64_t)count - 2 : 0;
        case 0x000A: return (uint64_t)count / 4;
        case 0x000B: return count >= 4 ? (uint64_t)count - 3 : 0;
        case 0x000C: return (uint64_t)count / 6;
        case 0x000D: return count >= 6 ? (uint64_t)(count - 4) / 2 : 0;
        default: return (uint64_t)count / 3;
    }
}

static bool AppleCaptureXFB(Context& c, ProgramObject& pr, XfbObject& xfb, GLenum mode,
                            GLsizei count, GLsizei inst, bool indexed, GLenum indexType,
                            const void* indexData, size_t indexByteOff, GLuint eboId,
                            GLint baseVertex, GLuint baseInstance, GLint first) {
    if (!xfb.active || xfb.paused || count <= 0 || inst <= 0) return true;
    if (pr.hasTessStages || pr.hasGeometryStage) return false;
    if (!pr.appleVSCapturePipeline || pr.vsCaptureSlots.empty()) return false;
    if ((uint64_t)count * (uint64_t)inst > 0xFFFFFFFFull) return false;
    const uint32_t totalVerts = (uint32_t)count * (uint32_t)inst;
    std::vector<std::shared_ptr<metal::IBuffer>> keep;
    std::map<std::string, metal::IBuffer*> captureByName;
    auto alloc = [&](size_t bytes) -> metal::IBuffer* {
        auto b = c.device->newBuffer(bytes ? bytes : 16, metal::StorageMode::Shared);
        if (!b) return nullptr;
        keep.push_back(b);
        return b.get();
    };
    // VS uniform buffer: cùng layout stage-local đã dùng cho draw path thường.
    size_t vsSize = pr.vsUBSize ? pr.vsUBSize : 16;
    std::vector<uint8_t> vsBytes(vsSize, 0);
    for (auto& e : pr.uniformLayout) {
        if (!e.isVS || e.loc < 0) continue;
        auto uit = pr.uniforms.find(e.loc);
        if (uit == pr.uniforms.end()) continue;
        size_t base = e.isVS ? 0 : ((pr.vsUBSize + 15) & ~((size_t)15));
        size_t local = (e.offset >= base) ? e.offset - base : e.offset;
        size_t n = std::min(e.size, uit->second.bytes.size());
        if (local + n <= vsBytes.size()) memcpy(vsBytes.data() + local, uit->second.bytes.data(), n);
    }
    auto vsUBSp = c.device->newBufferWithBytes(vsBytes.data(), vsBytes.size(),
                                               metal::StorageMode::Shared);
    if (!vsUBSp) return false;
    keep.push_back(vsUBSp);
    metal::IBuffer* vsUB = vsUBSp.get();
    // Attribute descriptors giống VS prepass của tess.
    GLuint vao = c.state.BoundVAO();
    auto vaoIt = c.vaos.find(vao);
    if (vaoIt == c.vaos.end()) return false;
    VertexArrayObject& v = vaoIt->second;
    auto GLTypeSize = [](GLenum t) -> uint32_t {
        switch (t) {
            case 0x1400: case 0x1401: return 1;
            case 0x1402: case 0x1403: case 0x140B: return 2;
            case 0x1404: case 0x1405: case 0x1406: case 0x140C: return 4;
            default: return 0;
        }
    };
    TGLMTTessAttrDesc desc[16] = {};
    metal::IBuffer* bindBuf[16] = {};
    size_t bindOff[16] = {};
    for (int i = 0; i < 16; ++i) {
        const VertexAttrib& a = v.attribs[i];
        if (!a.enabled) continue;
        auto bit = c.buffers.find(a.buffer);
        if (bit == c.buffers.end() || !bit->second.gpu) return false;
        uint32_t ts = GLTypeSize(a.type);
        if (!ts) return false;
        size_t base = 0;
        if (a.binding < v.bindings.size() && v.bindings[a.binding].offset > 0)
            base = (size_t)v.bindings[a.binding].offset;
        uint32_t stride = (uint32_t)a.stride;
        if (!stride) stride = (uint32_t)a.size * ts;
        GLuint divisor = a.divisor;
        if (!divisor && a.binding < v.bindings.size()) divisor = v.bindings[a.binding].divisor;
        desc[i] = {a.type, (uint32_t)a.size, (uint32_t)(a.normalized ? 1 : 0),
                   stride, (uint32_t)a.relativeOffset, a.binding, divisor, 0,
                   {0.0f, 0.0f, 0.0f, 1.0f}};
        if (a.binding < 16 && !bindBuf[a.binding]) {
            bindBuf[a.binding] = bit->second.gpu.get();
            StampBufferPoolGen(c, a.buffer, bit->second); // tess vertex bind từ pool slot
            bindOff[a.binding] = base;
        }
    }
    for (auto& fa : pr.attribFill) {
        if (fa.loc < 0 || fa.loc > 15) continue;
        if (v.attribs[fa.loc].enabled) continue;
        double cur[4] = {0.0, 0.0, 0.0, 1.0};
        c.state.GetShadow(0x8626 /*CURRENT_VERTEX_ATTRIB*/, cur, sizeof(cur), fa.loc);
        desc[fa.loc].type = fa.cls == 0 ? 0x1406 : (fa.cls == 1 ? 0x1404 : 0x1405);
        desc[fa.loc].size = fa.comps;
        desc[fa.loc].binding = 0xFFFFFFFFu;
        desc[fa.loc].current[0] = (float)cur[0];
        desc[fa.loc].current[1] = (float)cur[1];
        desc[fa.loc].current[2] = (float)cur[2];
        desc[fa.loc].current[3] = (float)cur[3];
    }
    metal::IBuffer* zero = alloc(16);
    if (!zero) return false;
    for (int b = 0; b < 16; ++b)
        if (!bindBuf[b]) { bindBuf[b] = zero; bindOff[b] = 0; }
    auto descSp = c.device->newBufferWithBytes(desc, sizeof(desc), metal::StorageMode::Shared);
    if (!descSp) return false;
    keep.push_back(descSp);
    TGLMTTessDrawInfo di{};
    di.indexed = indexed ? 1u : 0u;
    di.indexType = indexType;
    di.first = first;
    di.baseVertex = baseVertex;
    di.count = (uint32_t)count;
    di.baseInstance = baseInstance;
    di.instanceCount = (uint32_t)inst;
    auto drawSp = c.device->newBufferWithBytes(&di, sizeof(di), metal::StorageMode::Shared);
    if (!drawSp) return false;
    keep.push_back(drawSp);
    metal::IBuffer* indexBuf = zero;
    size_t indexOff = 0;
    if (indexed) {
        if (indexType != 0x1403 && indexType != 0x1405) return false;
        if (eboId) {
            auto bit = c.buffers.find(eboId);
            if (bit == c.buffers.end() || !bit->second.gpu) return false;
            indexBuf = bit->second.gpu.get();
            StampBufferPoolGen(c, eboId, bit->second); // tess index bind từ pool slot
            indexOff = indexByteOff;
        } else {
            if (!indexData) return false;
            size_t elem = (indexType == 0x1403) ? 2 : 4;
            auto ib = c.device->newBufferWithBytes(indexData, (size_t)count * elem,
                                                   metal::StorageMode::Shared);
            if (!ib) return false;
            keep.push_back(ib);
            indexBuf = ib.get();
        }
    }
    for (auto& s : pr.vsCaptureSlots) {
        size_t es = XfbSlotSrcSize(s);
        if (!es) return false;
        captureByName[s.name] = alloc((size_t)totalVerts * es);
        if (!captureByName[s.name]) return false;
    }
    // Compute bindings: samplers/images/blocks/atomics của VS.
    auto resolveSampler = [&](const ProgramObject::StageSampler& s,
                              std::shared_ptr<metal::ITexture>& hold,
                              std::shared_ptr<metal::ISamplerState>& ss) -> metal::ITexture* {
        auto uit = pr.samplerUnits.find(s.name);
        GLuint unit = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
        const TextureObject* txp = nullptr;
        metal::ITexture* gpu = nullptr;
        if (unit < 32) {
            GLuint texId = c.state.BoundTexture(unit, KindTarget(s.kind));
            auto tit = c.textures.find(texId);
            if (tit != c.textures.end() && tit->second.gpu) {
                txp = &tit->second;
                gpu = txp->gpu.get();
                // Đánh dấu texture đang được GPU đọc (guard in-flight write ở
                // gl_texture: upload replaceRegion phải chờ khi gen này còn).
                c.StampTextureRead(tit->second, texId);
                c.NoteTextureUsed(texId);
            }
        }
        if (!gpu) {
            hold = FallbackForKind(c, s.kind);
            gpu = hold.get();
            if (!gpu) return nullptr;
            static thread_local TextureObject dummy;
            ss = SamplerForUnit(c, 0, dummy, s.kind == 'S');
        } else {
            ss = SamplerForUnit(c, unit, *txp, s.kind == 'S');
        }
        return gpu;
    };
    auto bindComputeSamplers = [&](metal::IComputeEncoder* ce,
                                   const std::vector<ProgramObject::StageSampler>& list) {
        for (auto& s : list) {
            std::shared_ptr<metal::ITexture> hold;
            std::shared_ptr<metal::ISamplerState> ss;
            auto* gpu = resolveSampler(s, hold, ss);
            if (!gpu) continue;
            ce->setTexture(gpu, (uint32_t)s.texSlot);
            if (ss && s.sampSlot >= 0) ce->setSamplerState(ss.get(), (uint32_t)s.sampSlot);
        }
    };
    auto resolveImage = [&](const ProgramObject::ImageSlot& im) -> metal::ITexture* {
        auto bit = c.imageBindPoints.find((GLuint)im.binding);
        if (bit != c.imageBindPoints.end() && bit->second.texture) {
            auto tit = c.textures.find(bit->second.texture);
            if (tit != c.textures.end() && tit->second.gpu) {
                c.StampTextureRead(tit->second, bit->second.texture); // image load đọc texture này
                c.NoteTextureUsed(bit->second.texture);
                return tit->second.gpu.get();
            }
        }
        auto fb = FallbackBlackTex(c);
        return fb ? fb.get() : nullptr;
    };
    auto bindComputeImages = [&](metal::IComputeEncoder* ce,
                                 const std::vector<ProgramObject::ImageSlot>& list) {
        for (auto& im : list) if (auto* gpu = resolveImage(im)) ce->setTexture(gpu, (uint32_t)im.slot);
    };
    struct XfbAtomicBind { metal::IBuffer* buf = nullptr; size_t off = 0; };
    auto resolveAtomic = [&](const ProgramObject::AtomicSlot& as) -> XfbAtomicBind {
        XfbAtomicBind r;
        auto it = c.atomicBindPoints.find((GLuint)as.binding);
        if (it == c.atomicBindPoints.end() || !it->second.buffer) return r;
        auto bt = c.buffers.find(it->second.buffer);
        if (bt == c.buffers.end() || !bt->second.gpu) return r;
        r.buf = bt->second.gpu.get();
        r.off = (size_t)it->second.offset + (size_t)as.offset;
        StampBufferPoolGen(c, it->second.buffer, bt->second);
        c.NoteBufferUsed(it->second.buffer);
        c.NoteComputeWriter(it->second.buffer);
        return r;
    };
    auto bindComputeAtomics = [&](metal::IComputeEncoder* ce,
                                  const std::vector<ProgramObject::AtomicSlot>& list) {
        for (auto& as : list) {
            auto r = resolveAtomic(as);
            if (r.buf) ce->setBuffer(r.buf, (uint32_t)as.slot, r.off);
            else {
                auto zb = FallbackZeroBuf(c, (size_t)as.offset + 4);
                if (zb) ce->setBuffer(zb.get(), (uint32_t)as.slot);
            }
        }
    };
    struct XfbBlockBind { metal::IBuffer* buf = nullptr; size_t off = 0; };
    auto resolveBlock = [&](const ProgramObject::StageBlockSlot& sb) -> XfbBlockBind {
        XfbBlockBind r;
        GLuint binding = 0;
        size_t need = 0;
        if (sb.isStorage) {
            bool found = false;
            for (auto& b : pr.storageBlocks)
                if (b.name == sb.name) {
                    binding = pr.EffectiveSsboBinding(b.name, b.layoutBinding);
                    need = b.size;
                    found = true;
                    break;
                }
            if (!found) return r;
            auto bit = c.storageBindPoints.find(binding);
            if (bit == c.storageBindPoints.end() || !bit->second.buffer) return r;
            auto t = c.buffers.find(bit->second.buffer);
            if (t == c.buffers.end() || !t->second.gpu) return r;
            r.buf = t->second.gpu.get();
            r.off = bit->second.offset;
            c.NoteComputeWriter(bit->second.buffer);
        } else {
            const ProgramObject::UniformBlock* ub = nullptr;
            for (auto& b : pr.uniformBlocks) if (b.name == sb.name) { ub = &b; break; }
            if (!ub) return r;
            auto bit = c.uniformBindPoints.find(ub->binding);
            if (bit == c.uniformBindPoints.end() || !bit->second.buffer) return r;
            auto t = c.buffers.find(bit->second.buffer);
            if (t == c.buffers.end() || !t->second.gpu) return r;
            need = ub->trueSize ? ub->trueSize : ub->minSize;
            if (BufferLen(t->second) < bit->second.offset + need) return r;
            r.buf = t->second.gpu.get();
            r.off = bit->second.offset;
            c.NoteBufferUsed(bit->second.buffer);
        }
        return r;
    };
    auto bindComputeBlocks = [&](metal::IComputeEncoder* ce,
                                 const std::vector<ProgramObject::StageBlockSlot>& list) {
        for (auto& sb : list) {
            if (sb.slot < 0 || sb.slot > 30) {
                ++c.appleStats.miscFail;
                c.LogDebug(0, 0, 0, 0,
                           "AppleCaptureXFB: block " + sb.name +
                               " slot>30 bo qua (khong bind duoc)");
                continue;
            }
            auto r = resolveBlock(sb);
            if (r.buf) ce->setBuffer(r.buf, (uint32_t)sb.slot, r.off);
            else {
                auto zb = FallbackZeroBuf(c, BlockNeedBytes(pr, sb.name));
                if (zb) ce->setBuffer(zb.get(), (uint32_t)sb.slot);
            }
        }
    };
    c.FlushAllBufferStaging();
    c.FlushAllTextureStaging();
    auto ce = c.device->makeComputeEncoder();
    if (!ce) return false;
    ce->setPipeline(pr.appleVSCapturePipeline.get());
    for (int b = 0; b < 16; ++b) ce->setBuffer(bindBuf[b], (uint32_t)b, bindOff[b]);
    ce->setBuffer(vsUB, 16);
    for (auto& s : pr.vsCaptureSlots) {
        auto it = captureByName.find(s.name);
        if (it == captureByName.end()) return false;
        ce->setBuffer(it->second, (uint32_t)s.slot);
    }
    bindComputeSamplers(ce.get(), pr.vsCaptureSamplers);
    bindComputeImages(ce.get(), pr.vsImages);
    bindComputeBlocks(ce.get(), pr.vsShaderBlocks);
    bindComputeAtomics(ce.get(), pr.vsAtomics);
    ce->setBuffer(indexBuf, (uint32_t)pr.vsCaptureIndexSlot, indexOff);
    ce->setBuffer(drawSp.get() ? drawSp.get() : zero, (uint32_t)pr.vsCaptureDrawSlot);
    ce->setBuffer(descSp.get(), (uint32_t)pr.vsCaptureDescSlot);
    uint32_t groups = (totalVerts + 63) / 64;
    ce->dispatchGroups3D(groups, 1, 1, 64, 1, 1);
    if (!ce->endAndCommit()) return false;
    // Pack capture arrays → GL XFB buffer(s). GL interleaved/separate layout;
    // vec3 giữ 12B (capture MSL float3 có stride 16B); matrix theo column-major.
    struct XfbPack {
        const ProgramObject::VsCaptureSlot* slot = nullptr;
        size_t glElem = 0, srcElem = 0, srcStride = 0;
        uint32_t elemCount = 1, elemStart = 0;
        size_t glSize = 0, glOff = 0;
    };
    size_t interStride = 0;
    std::vector<XfbPack> packs;
    packs.reserve(pr.xfbVaryings.size());
    for (auto& nm : pr.xfbVaryings) {
        XfbPack p;
        std::string base = nm;
        int idx = 0;
        bool element = XfbArrayElement(nm, base, idx);
        for (auto& s : pr.vsCaptureSlots) if (s.name == base) { p.slot = &s; break; }
        if (!p.slot) return false;
        if (element && (int)p.slot->arraySize <= idx) return false;
        p.glElem = XfbSlotElemGLSize(p.slot->type);
        p.srcElem = XfbSlotElemSrcSize(p.slot->type);
        if (!p.glElem || !p.srcElem) return false;
        p.srcStride = p.srcElem * (size_t)(p.slot->arraySize > 0 ? p.slot->arraySize : 1);
        p.elemCount = element ? 1u : (uint32_t)(p.slot->arraySize > 0 ? p.slot->arraySize : 1);
        p.elemStart = element ? (uint32_t)idx : 0u;
        p.glSize = p.glElem * p.elemCount;
        p.glOff = interStride;
        interStride += p.glSize;
        packs.push_back(p);
    }
    const bool interleaved = (pr.xfbBufferMode == 0x8C8C);
    if (pr.xfbBufferMode == 0x8C8D && pr.xfbVaryings.size() > 4) return false;
    const uint32_t start = xfb.capturedCount;
    bool anyOverflow = false;
    for (size_t vi = 0; vi < packs.size(); ++vi) {
        const XfbPack& p = packs[vi];
        size_t bi = interleaved ? 0 : vi;
        if (bi >= 4 || !xfb.buffers[bi]) {
            c.errors.Record(0x0502);
            return false;
        }
        auto bit = c.buffers.find(xfb.buffers[bi]);
        if (bit == c.buffers.end() || !bit->second.gpu) return false;
        auto* src = captureByName[p.slot->name];
        if (!src || !src->contents()) return false;
        uint8_t* dst = (uint8_t*)bit->second.gpu->contents();
        if (!dst) return false;
        size_t dstLen = BufferLen(bit->second);
        size_t base = (size_t)xfb.offsets[bi];
        size_t range = xfb.sizes[bi] ? (size_t)xfb.sizes[bi] : (dstLen - std::min(dstLen, base));
        for (uint32_t vtx = 0; vtx < totalVerts; ++vtx) {
            size_t off = base + (size_t)(start + vtx) * (interleaved ? interStride : p.glSize) +
                         (interleaved ? p.glOff : 0);
            if (off + p.glSize > base + range || off + p.glSize > dstLen) {
                anyOverflow = true;
                c.pipeStats.xfbStreamOverflow[bi]++;
                break;
            }
            for (uint32_t e = 0; e < p.elemCount; ++e) {
                const uint8_t* sp = (const uint8_t*)src->contents() +
                                    (size_t)vtx * p.srcStride +
                                    (size_t)(p.elemStart + e) * p.srcElem;
                memcpy(dst + off + (size_t)e * p.glElem, sp, p.glElem);
            }
            // KHÔNG đảo z: VS-capture lưu gl_Position NGUYÊN BẢN (đã bỏ phép
            // đổi z [−1,1]→[0,1] ở capture phía LINK) — giá trị ghi vào XFB
            // buffer là clip-space GL gốc mà app đọc lại qua glGetBufferSubData.
            // Đoạn "đảo ngược" cũ (2z−w) nay thành SAI nên đã bỏ.
        }
        if (anyOverflow) break;
        bit->second.gpu->didModifyRange(0, dstLen);
        c.NoteBufferUsed(xfb.buffers[bi]);
    }
    if (anyOverflow) c.pipeStats.xfbOverflow++;
    xfb.capturedCount += totalVerts;
    c.pipeStats.xfbPrimsWritten += XfbPrimCount(mode, count) * (uint64_t)inst;
    return true;
}
// Kết quả convert của MỘT stage trong program đang vẽ (để đọc các cờ nội bộ
// SPIRV-Cross: needsDrawIndex/bufferSizes + slot của chúng). Program thường:
// tìm shader theo type trong pr.shaders. Program pipeline (SSO tổng hợp):
// pipelineVS/pipelineFS trỏ về program gốc của stage.
static const GLSLConvertResult* ConvForStage(Context& c, const ProgramObject& pr, bool isVS) {
    const ProgramObject* po = &pr;
    if (isVS && pr.pipelineVS) po = pr.pipelineVS;
    if (!isVS && pr.pipelineFS) po = pr.pipelineFS;
    const GLenum want = isVS ? 0x8B31 /*VERTEX*/ : 0x8B30 /*FRAGMENT*/;
    for (GLuint sid : po->shaders) {
        auto it = c.shaders.find(sid);
        if (it != c.shaders.end() && it->second.type == want) return &it->second.conv;
    }
    return nullptr;
}

bool AppleDrawGL(GLenum mode, GLsizei count, GLenum indexType, const void* indexData,
                 bool indexed, size_t indexByteOff, GLuint eboId, GLsizei inst,
                 GLint baseVertex, GLuint baseInstance, GLint first) {
    Context& c = Context::Current();
    // Fixed-function (Compatibility Profile): batch immediate-mode đang chờ phải
    // được vẽ TRƯỚC draw này (đúng thứ tự GL: glEnd sinh pixels trước lệnh
    // draw kế tiếp). Ngoài chỗ này, batch còn được flush trước glClear
    // (AppleClearNow). Lưu ý: glEnd() trong src/gl/gl_legacy_vertex.cpp nên
    // gọi trực tiếp gl::LegacyDrawImmediate — xem docs/LEGACY_DRAW_PATH.md
    // §"Follow-up bắt buộc" (file đó ngoài write-scope của task này).
    if (!c.legacy.drawActive) gl::LegacyFlushPendingImmediate(c);
    Context::PhaseTimer pt(c.appleStats, &Context::AppleStats::nsDraw);
    if (count <= 0) return true;   // no-op (EmitDraw đã lọc count==0)
    // Số thứ tự draw cho gl_DrawID (đường raw): tăng MỖI draw qua AppleDrawGL.
    const uint32_t drawOrd = (uint32_t)(c.drawOrdinal++);
    // ---- GEOMETRY SHADER (emulation compute kernel, A6) --------------------
    // Program có GS: KHÔNG được vẽ bằng VS trực tiếp — VS chạy trong compute
    // prepass (capture), GS mở rộng primitive ra buffer, rồi passthrough vertex
    // + FS vẽ phần đã mở rộng. Đặt TRƯỚC check isNull() để counter query
    // (GS_INVOCATIONS / GS_PRIMITIVES_EMITTED) cập nhật kể cả trên backend
    // không có GPU (Null) — và để chặn draw thường.
    if (gl::GeometryStageActive(c)) {
        bool gsOk = gl::GeometryStageDraw(c, mode, count, inst, indexed, indexType,
                                          indexData, indexByteOff, eboId, baseVertex,
                                          baseInstance, first);
        if (!gsOk) c.appleStats.miscFail++;
        return gsOk;
    }
    if (c.device->isNull()) return false;
    c.appleStats.drawsAttempted++;
    const bool dgPhase = c.DiagOn(); // phase timers chỉ đo khi diag (release 0 cost)
    // gl_BaseInstance: Metal base_instance áp lên instance_id; Voxy MDIC đặt
    // baseInstance = drawId để quads3.vert đọc positionBuffer[gl_BaseInstance].
    // 1. Program đã link + Apple libs
    ProgramObject pipelineProg;
    GLuint prog = c.state.BoundProgram();
    ProgramObject* prp = nullptr;
    GLuint pipeBound = 0;
    // true khi draw này đi qua đường fixed-function (chương trình SINH).
    bool legacyActive = false;
    c.state.GetShadow(0x825A /*PROGRAM_PIPELINE_BINDING*/, &pipeBound, 4);
    if (pipeBound) {
        if (!BuildPipelineProgram(c, pipeBound, pipelineProg, prog)) {
            c.appleStats.noProgram++;
            c.LogDebug(0, 0, 0, 0, "AppleDrawGL: program pipeline thiếu VS/FS linked");
            return false;
        }
        prp = &pipelineProg;
    } else {
        auto pit = c.programs.find(prog);
        if (pit == c.programs.end() || !pit->second.linked) {
            // Fixed-function (Compatibility Profile): KHÔNG có program object
            // trong use ⇒ dùng chương trình SINH của legacy.
            // GL 2.1 §2.15: "if no program object is currently in use, the
            // fixed-function method for processing vertices is used instead";
            // GL 4.6 Core §1.2.4 (Compatibility Profile giữ fixed-function).
            //
            // CHỈ áp dụng cho draw fixed-function THẬT (batch immediate-mode do
            // gl::LegacyDrawImmediate phát ⇒ c.legacy.drawActive). Một draw
            // modern (glDrawArrays/glDrawElements) KHÔNG có program vẫn phải
            // đi qua layout attribute modern + vertex buffer của app; nếu ta
            // đổi sang chương trình legacy thì vertex data sẽ bị đọc từ buffer
            // legacy (stale) với layout 6×float4 ⇒ hình sai. Đường
            // fixed-function kiểu vertex-array (glVertexPointer) chưa được
            // triển khai ⇒ draw đó vẫn bị bỏ như trước (noProgram++).
            if (gl::LegacySelectProgram(c, prog, prp)) {
                legacyActive = true;
            } else {
                c.appleStats.noProgram++;
                return false;
            }
        } else {
            prp = &pit->second;
        }
    }
    ProgramObject& pr = *prp;
    // Vertex-only + XFB: capture rồi bỏ rasterization. GL chỉ cho phép chương
    // trình không FS khi rasterizer discard bật; nếu không, draw là lỗi.
    if (!legacyActive && !pr.appleFS && !pr.separable) {
        if (!c.state.IsEnabled(0x8C89 /*RASTERIZER_DISCARD*/)) {
            c.errors.Record(0x0502);
            return false;
        }
        GLuint xid = c.state.BoundXFB();
        auto xit = c.xfbs.find(xid);
        if (xit != c.xfbs.end() && xit->second.active && !xit->second.paused &&
            !pr.xfbVaryings.empty()) {
            if (!AppleCaptureXFB(c, pr, xit->second, mode, count, inst, indexed, indexType,
                                 indexData, indexByteOff, eboId, baseVertex, baseInstance,
                                 first)) {
                c.appleStats.miscFail++;
                c.LogDebug(0, 0, 0, 0, "AppleDrawGL: XFB capture (VS-only) thất bại");
                return false;
            }
        }
        return true;
    }
    if (pr.hasTessStages) {
        if (mode != 0x000E /*PATCHES*/) {
            c.LogDebug(0, 0, 0, 0, "AppleDrawGL: tess program cần GL_PATCHES");
            return false;
        }
        // T4b stage 3: FBO draw target (color0 + depth). MRT/MSAA tess sẽ mở sau.
        // Flush staging TRƯỚC khi chụp texture: flush có thể đổi identity
        // TextureObject::gpu, nếu target giữ pointer cũ thì draw vào texture khác
        // với texture glReadPixels đọc (FBO mới tạo → đen).
        c.FlushAllBufferStaging();
        c.FlushAllTextureStaging();
        std::shared_ptr<metal::IRenderTarget> tessTarget;
        GLuint drawFbo = c.state.BoundDrawFBO();
        if (drawFbo == 0) {
            tessTarget = c.device->defaultRenderTarget();
        } else {
            auto fit = c.fbos.find(drawFbo);
            if (fit == c.fbos.end()) { c.appleStats.miscFail++; return false; }
            const auto& dbs = fit->second.drawBuffers;
            uint32_t nSlots = (uint32_t)std::min<size_t>(dbs.size(), 8);
            const metal::ITexture* colPtrs[8] = {};
            bool anyCol = false;
            for (uint32_t s = 0; s < nSlots; ++s) {
                GLint a = DrawBufferAttachmentIndex(dbs[s]);
                if (a < 0) continue; // GL_NONE
                auto cit = fit->second.colorTex.find(a);
                if (cit == fit->second.colorTex.end()) continue;
                auto tit = c.textures.find(cit->second);
                if (tit == c.textures.end() || !tit->second.gpu) continue;
                auto lit = fit->second.colorLevel.find(a);
                auto layit = fit->second.colorLayer.find(a);
                GLint lvl = (lit == fit->second.colorLevel.end()) ? 0 : lit->second;
                GLint layer = (layit == fit->second.colorLayer.end()) ? -1 : layit->second;
                colPtrs[s] = LevelView(tit->second, lvl, layer);
                if (colPtrs[s]) anyCol = true;
            }
            metal::ITexture* dep = nullptr;
            if (fit->second.depthTex) {
                auto dit = c.textures.find(fit->second.depthTex);
                if (dit != c.textures.end() && dit->second.gpu)
                    dep = LevelView(dit->second, fit->second.depthLevel, fit->second.depthLayer);
            }
            // MSAA chỉ hỗ trợ single color; MRT đi wrap target thường.
            if (nSlots == 1 && anyCol) {
                GLint a0 = DrawBufferAttachmentIndex(dbs[0]);
                auto cit = (a0 >= 0) ? fit->second.colorTex.find(a0)
                                     : fit->second.colorTex.end();
                if (cit != fit->second.colorTex.end()) {
                    auto tit = c.textures.find(cit->second);
                    if (tit != c.textures.end() && tit->second.samples > 1 && tit->second.msaaTarget) {
                        auto* ct = tit->second.msaaTarget->colorTexture(0);
                        if (ct) {
                            tessTarget = tit->second.msaaTarget;
                            SyncMSAATargetLayer(c, drawFbo, tessTarget.get());
                        }
                    }
                }
            }
            if (!tessTarget) {
                if (!anyCol && !dep) { c.appleStats.miscFail++; return false; }
                tessTarget = c.WrapTarget(drawFbo, colPtrs, nSlots, dep);
            }
        }
        if (!tessTarget) { c.appleStats.noTarget++; return false; }
        c.EndPendingEncoderOnly(); // batch nối tiếp: tess encoder (và prepass compute của nó) vào cùng batch
        bool ok = AppleDrawTess(c, pr, tessTarget.get(), mode, count, indexed,
                               indexType, indexData, indexByteOff, eboId, baseVertex,
                               first, inst, baseInstance);
        if (!ok) {
            c.appleStats.miscFail++;
            c.LogDebug(0, 0, 0, 0, "AppleDrawGL: tess draw thất bại");
        }
        return ok;
    }
    if (pr.hasGeometryStage) {
        // An toàn: nhánh GS đã được xử lý ở đầu AppleDrawGL (compute prepass +
        // draw buffer mở rộng). Tới đây nghĩa là thiếu thông tin link (side-table)
        // ⇒ không vẽ (trung thực, không vẽ sai).
        c.LogDebug(0, 0, 0, 0, "AppleDrawGL: GS không có thông tin link (side-table)");
        return false;
    }
    if (pr.hasTessStages && mode != 0x000E /*PATCHES*/) {
        c.LogDebug(0, 0, 0, 0, "AppleDrawGL: tess program cần GL_PATCHES");
        return false;
    }
    if (baseVertex != 0 && !indexed) return false;
    // XFB active: capture varying thật trước khi rasterize (nếu không pause).
    {
        GLuint xid = c.state.BoundXFB();
        auto xit = c.xfbs.find(xid);
        if (xit != c.xfbs.end() && xit->second.active && !xit->second.paused &&
            !pr.xfbVaryings.empty()) {
            if (!AppleCaptureXFB(c, pr, xit->second, mode, count, inst, indexed, indexType,
                                 indexData, indexByteOff, eboId, baseVertex, baseInstance,
                                 first)) {
                c.appleStats.miscFail++;
                c.LogDebug(0, 0, 0, 0, "AppleDrawGL: XFB capture thất bại");
                return false;
            }
        }
    }
    // FAN/LOOP expand CPU cho GPU (Metal không có FAN, LOOP hở 1 cạnh).
    // Non-indexed FAN/LOOP chuyển thành indexed tam giác/strip khép kín qua index tạm.
    // Indexed FAN chuyển thành triangle list, indexed LOOP thêm index đầu vào cuối.
    std::vector<uint8_t> fanLoopExpand; // giữ sống suốt draw
    GLenum effMode = mode;
    GLsizei effCount = count;
    bool effIndexed = indexed;
    GLenum effIndexType = indexType;
    const void* effIndexData = indexData;
    size_t effIndexOff = indexByteOff;
    GLuint effEbo = eboId;
    GLint effFirst = first;
    if (mode == 0x0006 /*FAN*/) {
        if (count < 3) return true; // fan <3 đỉnh = no-op
        if (indexed) {
            // đọc indices gốc (U16/U32, UBYTE đã expand ở EmitDraw) rồi triangulate (0,i,i+1)
            size_t elem = (indexType == 0x1403) ? 2 : 4;
            const uint8_t* src = nullptr;
            std::vector<uint8_t> tmp;
            auto bit = c.buffers.find(eboId);
            if (bit != c.buffers.end() && indexByteOff + (size_t)count * elem <= BufferLen(bit->second) &&
                BufferBytes(bit->second))
                src = BufferBytes(bit->second) + indexByteOff;
            else if (indexData && eboId == 0) src = (const uint8_t*)indexData;
            if (!src) return false;
            size_t triCount = (size_t)(count - 2) * 3;
            fanLoopExpand.resize(triCount * elem);
            for (GLsizei i = 0; i < count - 2; ++i) {
                for (int k = 0; k < 3; ++k) {
                    GLsizei srcIdx = (k == 0) ? 0 : (k == 1 ? i + 1 : i + 2);
                    memcpy(fanLoopExpand.data() + ((size_t)i * 3 + k) * elem, src + (size_t)srcIdx * elem, elem);
                }
            }
            effMode = 0x0004; effCount = (GLsizei)triCount; effIndexed = true;
            effIndexData = fanLoopExpand.data(); effIndexOff = 0; effEbo = 0;
            if (baseVertex != 0) return false; // fan+baseVertex: EmitDraw chưa rewrite expand → trace-only an toàn
        } else {
            // non-indexed fan (first, count): indices first, first+i+1, first+i+2
            size_t triCount = (size_t)(count - 2) * 3;
            fanLoopExpand.resize(triCount * 4);
            uint32_t* dst = (uint32_t*)fanLoopExpand.data();
            for (GLsizei i = 0; i < count - 2; ++i) {
                dst[i * 3] = (uint32_t)(first);
                dst[i * 3 + 1] = (uint32_t)(first + i + 1);
                dst[i * 3 + 2] = (uint32_t)(first + i + 2);
            }
            effMode = 0x0004; effCount = (GLsizei)triCount; effIndexed = true;
            effIndexType = 0x1405; effIndexData = fanLoopExpand.data(); effIndexOff = 0; effEbo = 0;
            effFirst = 0;
        }
    } else if (mode == 0x0003 /*LINE_LOOP*/) {
        if (indexed) {
            size_t elem = (indexType == 0x1403) ? 2 : 4;
            const uint8_t* src = nullptr;
            auto bit = c.buffers.find(eboId);
            if (bit != c.buffers.end() && indexByteOff + (size_t)count * elem <= BufferLen(bit->second) &&
                BufferBytes(bit->second))
                src = BufferBytes(bit->second) + indexByteOff;
            else if (indexData && eboId == 0) src = (const uint8_t*)indexData;
            if (!src) return false;
            fanLoopExpand.resize(((size_t)count + 1) * elem);
            memcpy(fanLoopExpand.data(), src, (size_t)count * elem);
            memcpy(fanLoopExpand.data() + (size_t)count * elem, src, elem); // khép đỉnh đầu
            effMode = 0x0002; effCount = count + 1; effIndexed = true;
            effIndexData = fanLoopExpand.data(); effIndexOff = 0; effEbo = 0;
            if (baseVertex != 0) return false;
        } else {
            // non-indexed loop: indices first..first+count-1 + first
            fanLoopExpand.resize(((size_t)count + 1) * 4);
            uint32_t* dst = (uint32_t*)fanLoopExpand.data();
            for (GLsizei i = 0; i < count; ++i) dst[i] = (uint32_t)(first + i);
            dst[count] = (uint32_t)first;
            effMode = 0x0002; effCount = count + 1; effIndexed = true;
            effIndexType = 0x1405; effIndexData = fanLoopExpand.data(); effIndexOff = 0; effEbo = 0;
            effFirst = 0;
        }
    }
    // dùng eff* từ đây trở đi
    mode = effMode; count = effCount; indexed = effIndexed;
    indexType = effIndexType; indexData = effIndexData; indexByteOff = effIndexOff;
    eboId = effEbo; first = effFirst;
    metal::PrimitiveType prim;
    switch (mode) {
        case 0x0000: prim = metal::PrimitiveType::Point; break;
        case 0x0001: prim = metal::PrimitiveType::Line; break;
        case 0x0002: prim = metal::PrimitiveType::LineStrip; break;
        case 0x0004: prim = metal::PrimitiveType::Triangle; break;
        case 0x0005: prim = metal::PrimitiveType::TriangleStrip; break;
        default: return false; // FAN đã expand ở trên, còn lại trace-only
    }
    // FRONT_AND_BACK cull = bỏ draw (đúng GL: không primitive nào qua)
    if (c.state.IsEnabled(0x0B44) && c.state.CullMode() == 0x0408) return true; // đã "xử lý"
    // 2. VAO → descriptor + buffers
    GLuint vao = c.state.BoundVAO();
    auto vaoIt = c.vaos.find(vao);
    if (vaoIt == c.vaos.end()) {
        c.errors.Record(0x0502); // thiếu VAO (app state) — INVALID_OPERATION
        c.appleStats.miscFail++; return false;
    } // VAO 0
    VertexArrayObject& v = vaoIt->second;
    // 2a. PHẢI flush staging TRƯỚC khi chụp con trỏ buffer của draw này.
    // glBufferSubData/glNamedBufferSubData chỉ ghi shadow + stage; GPU copy dồn
    // tới FlushBufferStaging, mà hàm đó CÓ THỂ đổi identity BufferObject::gpu
    // (xoay sang pool slot khi GPU còn đọc buffer cũ). Trước đây flush nằm
    // SAU vòng lặy attrib ⇒ bindMap giữ pointer buffer CŨ trong khi
    // setVertexBuffer bind buffer MỚI (và ngược lại ở index buffer) ⇒ draw N+1
    // vẽ geometry của draw N với index/texture/matrix của draw N+1. Đó chính
    // là lỗi "model chồng lên nhau / có mảnh model gốc dưới chân / nhân vật
    // đứng lại ở vị trí cũ rồi mới bay tới" (Minecraft tái dùng 1 vertex buffer
    // cho MỌI batch cùng VertexFormat nên lỗi này xảy ra mỗi batch).
    c.FlushAllBufferStaging();
    c.FlushAllTextureStaging();
    auto GLTypeSize = [](GLenum t) -> uint32_t {
        switch (t) {
            case 0x1400: case 0x1401: return 1; // BYTE/UBYTE
            case 0x1402: case 0x1403: case 0x140B: return 2; // SHORT/USHORT/HALF
            case 0x1404: case 0x1405: case 0x1406: return 4; // INT/UINT/FLOAT
            case 0x140A: case 0x140C: return 8; // DOUBLE (không render được, pipeline sẽ nil)
            case 0x8368: case 0x8D9F: case 0x8C3B: return 4; // packed 10_10_10 / 11_11_10
            default: return 4;
        }
    };
    // Mảng cố định 16 attrib: tránh cấp phát vector mỗi draw (hàng trăm draw/
    // frame × malloc/free + toàn bộ phần tử chép lại khi PipelineKey so sánh).
    metal::CustomAttrib cas[16];
    uint32_t casN = 0;
    // GL buffer id + offset (KHÔNG giữ shared_ptr: identity có thể đổi sau khi
    // flush — xem 2a). Giải ra shared_ptr ngay trước khi encode.
    struct BindSlot { GLuint id = 0; size_t off = 0; };
    BindSlot bindMap[16];
    uint32_t bindMask = 0;
    if (legacyActive) {
        // Fixed-function: layout vertex RIÊNG (docs §3.1) — 6 × float4, stride
        // cố định 96 byte ⇒ PipelineKey::stride ổn định, không phân mảnh
        // pipeline cache. Buffer đỉnh do gl_legacy_draw.cpp dựng.
        static const uint32_t kLegacyOff[6] = {
            gl::LegacyVertexLayout::kPos,    gl::LegacyVertexLayout::kNormal,
            gl::LegacyVertexLayout::kColor,  gl::LegacyVertexLayout::kTex0,
            gl::LegacyVertexLayout::kTex1,   gl::LegacyVertexLayout::kSecColor};
        for (uint32_t i = 0; i < 6; ++i) {
            metal::CustomAttrib ca;
            ca.loc = i;
            ca.size = 4;
            ca.type = 0x1406;  // GL_FLOAT
            ca.normalized = false;
            ca.offset = kLegacyOff[i];
            ca.bufferIndex = 0;
            ca.stride = gl::LegacyVertexLayout::kStride;
            ca.divisor = 0;
            cas[casN++] = ca;
        }
        bindMask = 1u;
        bindMap[0].id = 0xFFFFFFFFu;  // đánh dấu "buffer legacy" (không phải GL buffer)
        bindMap[0].off = 0;
    } else
    for (int i = 0; i < 16; ++i) {
        const VertexAttrib& a = v.attribs[i];
        if (!a.enabled) continue;
        auto bit = c.buffers.find(a.buffer);
        if (bit == c.buffers.end() || !bit->second.gpu) {
            c.errors.Record(0x0502); // attrib enabled không có buffer — INVALID_OPERATION
            c.appleStats.miscFail++; return false;
        }
        // Địa chỉ effective = bindings[binding].offset (base) + relativeOffset
        // (descriptor) — spec §10.3.1. Trước đây dùng chung a.offset cho cả hai
        // nên base+relative bị nhân đôi / relative bị mất (đen màn hình khi game
        // dùng Separate path: Format/Binding trước, BindVertexBuffer sau).
        size_t base = 0;
        GLuint effDivisor = a.divisor;
        if (a.binding < v.bindings.size()) {
            GLintptr bo = v.bindings[a.binding].offset;
            base = bo > 0 ? (size_t)bo : 0;
            if (effDivisor == 0) effDivisor = v.bindings[a.binding].divisor;
        }
        metal::CustomAttrib ca;
        ca.loc = (uint32_t)i; ca.size = (uint32_t)a.size; ca.type = a.type;
        ca.normalized = a.normalized ? true : false;
        ca.offset = (uint32_t)a.relativeOffset;
        ca.bufferIndex = a.binding;
        ca.stride = (uint32_t)a.stride;
        ca.divisor = effDivisor;
        if (casN < 16) cas[casN++] = ca;
        if (a.binding < 16 && !(bindMask & (1u << a.binding))) {
            bindMask |= (1u << a.binding);
            bindMap[a.binding].id = a.buffer;
            bindMap[a.binding].off = base;
        }
    }
    if (casN == 0) {
        // Draw không attribute (screenquad suy từ vertex_id): pipeline descriptor
        // rỗng, không bind vertex buffer. Không phải lỗi (trước đây noPipeline oan).
        c.LogDebug(0, 0, 0, 0, "AppleDrawGL: attributeless draw (vertex_id)");
    }
    for (uint32_t ai2 = 0; ai2 < casN; ++ai2) {
        metal::CustomAttrib& ca = cas[ai2];
        // stride 0 = tightly packed theo chính attribute (spec §10.3.1), không
        // cộng offset (bug cũ cộng relative vào stride làm đỉnh thưa sai).
        if (ca.stride == 0) ca.stride = ca.size * GLTypeSize(ca.type);
    }
    // 2b. Fill attribute: attribute VS đọc mà GL array tắt (Iris bind theo format
    // của draw — vd iris_Entity khi draw POSITION_TEX: EntityPatcher inject
    // "in ivec3 iris_Entity", format không có element Entity) → bù entry descriptor
    // trỏ zero buffer; thiếu là Metal từ chối TẠO pipeline, draw bị bỏ (TEXTURED
    // mất). id=0 đánh dấu slot zero, bind ở [4] bên dưới.
    if (!pr.attribFill.empty()) {
        int fillSlot = -1;
        for (int s = 15; s >= 0; --s)
            if (!(bindMask & (1u << s))) { fillSlot = s; break; }
        if (fillSlot >= 0) {
            for (const auto& fa : pr.attribFill) {
                if (casN >= 16 || fa.cls > 2 || fa.comps == 0 || fa.comps > 4) continue;
                if (fa.loc < 0 || fa.loc > 15) continue;
                bool have = false;
                for (uint32_t k = 0; k < casN; ++k)
                    if (cas[k].loc == (uint32_t)fa.loc) { have = true; break; }
                if (have) continue;
                metal::CustomAttrib ca;
                ca.loc = (uint32_t)fa.loc;
                ca.size = (uint32_t)fa.comps;
                ca.type = fa.cls == 0 ? 0x1406 : (fa.cls == 1 ? 0x1404 : 0x1405);
                ca.normalized = false;
                ca.offset = 0;
                ca.bufferIndex = (uint32_t)fillSlot;
                ca.stride = (uint32_t)fa.comps * 4u;
                ca.divisor = 0;
                cas[casN++] = ca;
                bindMask |= (1u << fillSlot);
                bindMap[fillSlot].id = 0; // 0 = zero buffer (không phải GL buffer)
                bindMap[fillSlot].off = 0;
            }
        }
    }
    // Validator đọc vượt buffer: rẻ (O(attribs) phép tính, không scan vertices).
    // Giữ luôn-on để test_mc_validate + chẩn đoán A11 fault, không gate DIAG.
    if (!indexed) {
        static std::set<std::pair<GLuint, int>> warnedRange;
        for (uint32_t ai2 = 0; ai2 < casN; ++ai2) {
            const metal::CustomAttrib& ca = cas[ai2];
            if (ca.bufferIndex >= 16 || !(bindMask & (1u << ca.bufferIndex))) continue;
            auto bit = c.buffers.find(bindMap[ca.bufferIndex].id);
            if (bit == c.buffers.end() || !bit->second.gpu) continue;
            size_t gpuLen = bit->second.gpu->length();
            size_t elemBytes = (size_t)ca.size * GLTypeSize(ca.type);
            size_t lastN = ca.divisor > 0 ? (inst > 0 ? (size_t)inst - 1 : 0)
                                          : (size_t)first + (size_t)(count > 0 ? count - 1 : 0);
            size_t fetchEnd = bindMap[ca.bufferIndex].off + ca.offset + lastN * ca.stride + elemBytes;
            if (fetchEnd > gpuLen && warnedRange.size() < 16 &&
                warnedRange.insert({prog, (int)ca.loc}).second) {
                ++c.appleStats.rangeWarn;
                char b[192];
                snprintf(b, sizeof(b),
                         "AppleDrawGL: RANGE prog@%u slot%d fetchEnd=%zu > bufLen=%zu "
                         "(first=%d count=%d inst=%d)",
                         prog, (int)ca.loc, fetchEnd, gpuLen, first, count, inst);
                c.LogDebug(0, 0, 0, 0, b);
            }
        }
    }
    // 2c. Stride không phải bội số 4 (vd format interleaved 27B của MC):
    // Metal trên iOS từ chối `newRenderPipelineState` ("Vertex buffer stride
    // is not a multiple of 4 bytes") ⇒ draw bị drop mọi lần thử (log thiết bị
    // 2026-12-11: 740 lần nil, nước chớp/mất). Giãn buffer nguồn thành stride
    // bội 4 (offset attribute giữ nguyên), cache theo contentGen trong
    // BufferObject. Chỉ giãn khi mọi attrib cùng bufferIndex dùng chung một
    // stride; stride hỗn hợp giữ nguyên trạng thái cũ (pipeline fail →
    // negative-cache ở dưới chặn retry mỗi draw).
    std::shared_ptr<metal::IBuffer> expandedBufs[16];
    for (uint32_t bi = 0; bi < 16; ++bi) {
        if (!(bindMask & (1u << bi))) continue;
        if (bindMap[bi].id == 0) continue; // slot fill-zero: stride đã bội 4
        uint32_t stride = 0;
        bool mixed = false;
        for (uint32_t k = 0; k < casN; ++k) {
            if (cas[k].bufferIndex != bi) continue;
            if (!stride) stride = cas[k].stride;
            else if (cas[k].stride != stride) mixed = true;
        }
        if (!stride || mixed || (stride % 4) == 0) continue;
        const uint32_t padded = (stride + 3u) & ~3u;
        auto bit = c.buffers.find(bindMap[bi].id);
        if (bit == c.buffers.end() || !bit->second.gpu) continue;
        BufferObject& bo = bit->second;
        const size_t baseOff = bindMap[bi].off;
        const size_t srcLen = bo.gpu->length();
        if (baseOff >= srcLen) continue;
        const size_t nVerts = (srcLen - baseOff) / stride;
        if (!nVerts) continue;
        const bool cacheHit = bo.expandedSrc == bo.gpu.get() &&
                              bo.expandedGen == bo.contentGen &&
                              bo.expandedStride == stride &&
                              bo.expandedBase == baseOff;
        if (cacheHit && bo.expandedGpu) {
            expandedBufs[bi] = bo.expandedGpu;
        } else if (!cacheHit) {
            std::shared_ptr<metal::IBuffer> dst;
            const uint8_t* srcBytes = (const uint8_t*)bo.gpu->contents();
            if (srcBytes) {
                dst = c.device->newBuffer(nVerts * padded, metal::StorageMode::Shared);
                if (dst) {
                    uint8_t* d = (uint8_t*)dst->contents();
                    const uint8_t* s = srcBytes + baseOff;
                    for (size_t vi = 0; vi < nVerts; ++vi)
                        memcpy(d + vi * padded, s + vi * stride, stride);
                    dst->didModifyRange(0, nVerts * padded);
                }
            }
            bo.expandedGpu = dst;
            bo.expandedSrc = bo.gpu.get();
            bo.expandedGen = bo.contentGen;
            bo.expandedStride = stride;
            bo.expandedBase = baseOff;
            expandedBufs[bi] = dst;
        }
        if (expandedBufs[bi]) {
            for (uint32_t k = 0; k < casN; ++k)
                if (cas[k].bufferIndex == bi) cas[k].stride = padded;
            ++c.appleStats.strideExpanded;
        }
    }
    // 3. Target: FBO 0 → default; khác → wrap các slot glDrawBuffers (+depth nếu có).
    // MRT: mỗi slot = 1 draw buffer (GL_COLOR_ATTACHMENTn | GL_NONE), giữ đúng
    // vị trí để fragment output i → attachment i khớp GL.
    std::shared_ptr<metal::IRenderTarget> target;
    bool hasDepthTex = false;
    GLuint drawColorTexId = 0; // texture att0 (so hazard feedback ở dưới)
    metal::ITexture* colPtrs[8] = {};
    GLuint colIds[8] = {};
    // Level/layer từng slot cho identity reuse (đối xứng depth): default FB
    // giữ 0/-1; FBO lấy từ colorLevel/colorLayer của attachment.
    GLint colLevels[8] = {};
    GLint colLayers[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    // Depth identity cho reuse-check (xem pendingDepth* trong Context.h):
    // default FB giữ mặc định (id=0/ptr=nullptr), FBO lấy từ attachment thật.
    metal::ITexture* depPtr = nullptr;
    GLuint curDepthTexId = 0;
    GLint curDepthLevel = 0, curDepthLayer = -1;
    metal::PixelFormat slotFmts[8] = {};
    uint32_t nSlots = 1;
    bool anyColor = false;
    if (c.state.BoundDrawFBO() == 0) {
        target = c.device->defaultRenderTarget();
        if (!target) { c.appleStats.noTarget++; return false; } // app chưa đặt target
    } else {
        auto fit = c.fbos.find(c.state.BoundDrawFBO());
        if (fit == c.fbos.end()) { c.appleStats.miscFail++; return false; }
        const auto& dbs = fit->second.drawBuffers;
        nSlots = (uint32_t)std::min<size_t>(dbs.size(), 8);
        for (uint32_t s = 0; s < nSlots; ++s) {
            GLint a = DrawBufferAttachmentIndex(dbs[s]);
            if (a < 0) continue; // GL_NONE
            auto cit = fit->second.colorTex.find(a);
            if (cit == fit->second.colorTex.end()) continue;
            auto tit = c.textures.find(cit->second);
            if (tit == c.textures.end() || !tit->second.gpu) continue;
            auto lit = fit->second.colorLevel.find(a);
            GLint fboLevel = (lit == fit->second.colorLevel.end()) ? 0 : lit->second;
            auto layit = fit->second.colorLayer.find(a);
            GLint fboLayer = (layit == fit->second.colorLayer.end()) ? -1 : layit->second;
            metal::ITexture* dstTex = LevelView(tit->second, fboLevel, fboLayer);
            if (!dstTex) {
                ++c.appleStats.mipLevelSkipped;
                return true;
            }
            colPtrs[s] = dstTex;
            colIds[s] = cit->second;
            colLevels[s] = fboLevel;
            colLayers[s] = fboLayer;
            slotFmts[s] = dstTex->pixelFormat();
            if (s == 0) drawColorTexId = cit->second;
        }
        metal::ITexture* dep = nullptr;
        if (fit->second.depthTex) {
            auto dit = c.textures.find(fit->second.depthTex);
            if (dit != c.textures.end() && dit->second.gpu) {
                dep = LevelView(dit->second, fit->second.depthLevel, fit->second.depthLayer);
                hasDepthTex = dep != nullptr;
            }
            // Identity kể cả khi LevelView fail (dep=nullptr): id/level/layer
            // đổi là phải flush pass cũ — so ptr một mình không đủ.
            curDepthTexId = fit->second.depthTex;
            curDepthLevel = fit->second.depthLevel;
            curDepthLayer = fit->second.depthLayer;
            depPtr = dep;
        }
        anyColor = false;
        for (uint32_t s = 0; s < nSlots; ++s) if (colPtrs[s]) { anyColor = true; break; }
        if (!anyColor && !dep) { c.appleStats.miscFail++; return false; } // FBO trống
        // MSAA FBO: 1 color slot, chưa hỗ trợ MSAA depth → dùng target
        // multisample+resolve của texture thay vì wrap resolve như 1x.
        bool msaaTargetChosen = false;
        if (nSlots == 1) {
            GLint a0 = DrawBufferAttachmentIndex(dbs[0]);
            auto cit = (a0 >= 0) ? fit->second.colorTex.find(a0)
                                 : fit->second.colorTex.end();
            if (cit != fit->second.colorTex.end()) {
                auto tit = c.textures.find(cit->second);
                if (tit != c.textures.end() && tit->second.samples > 1 && tit->second.msaaTarget) {
                    auto* ct = tit->second.msaaTarget->colorTexture(0);
                    if (ct) {
                        target = tit->second.msaaTarget;
                        colPtrs[0] = ct;
                        slotFmts[0] = ct->pixelFormat();
                        drawColorTexId = cit->second;
                        SyncMSAATargetLayer(c, c.state.BoundDrawFBO(), target.get());
                        msaaTargetChosen = true;
                    }
                }
            }
        }
        if (!msaaTargetChosen) {
            target = c.WrapTarget(c.state.BoundDrawFBO(), colPtrs, nSlots, dep);
        }
        if (!target) { c.appleStats.noTarget++; return false; }
        SyncTargetSamplePositions(c, target.get());
        // fixico8: log 1 lần/FBO format color+depth THẬT (depth RGBA8 = sai với
        // pipeline Depth32Float → encoder nil → icon bake bị bỏ).
        if (c.DiagOn()) {
            static std::set<GLuint> seenTgt;
            if (seenTgt.insert(c.state.BoundDrawFBO()).second)
                fprintf(stderr,
                        "[TGLMT] tgt# fbo=%u colorTex=%u depthTex=%u hasDepth=%d "
                        "colorFmt=%u depthFmt=%u slots=%u\n",
                        (unsigned)c.state.BoundDrawFBO(), (unsigned)drawColorTexId,
                        (unsigned)fit->second.depthTex, (int)hasDepthTex,
                        (unsigned)slotFmts[0], dep ? (unsigned)dep->pixelFormat() : 0u,
                        (unsigned)nSlots);
        }
    }
    // 3b. Staging đã flush ở 2a (TRƯỚC khi chụp con trỏ buffer) — cố ý bỏ
    // FlushAllBufferStaging ở đây: gọi lại sau khi đã chụp bindMap là chính là
    // nguồn gốc lỗi vertex buffer một-batch-trễ.
    // 3c. Feedback hazard pre-scan (TBDR đúng): nếu draw này sample đúng texture
    // đang render (bất kỳ slot nào của pass), split pass trước khi reuse encoder.
    // Apple Best Practices: sampling-dependency giữa 2 encoders cùng target thì
    // KHÔNG merge được. Flush ở đây để draws trước commit với Store, draw này
    // mở pass mới với Load (thấy dữ liệu cũ, không fault).
    if (c.pendingEncoder) {
        bool hz = false;
        for (uint32_t s = 0; s < nSlots && !hz; ++s) {
            GLuint id = colIds[s];
            if (!id) continue;
            for (auto& sn : pr.vsSamplers) {
                auto uit = pr.samplerUnits.find(sn);
                GLuint u = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
                if (u < 32 && c.state.AnyBoundAtUnit(u, id)) { hz = true; break; }
            }
            if (!hz) {
                for (auto& sn : pr.fsSamplers) {
                    auto uit = pr.samplerUnits.find(sn);
                    GLuint u = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
                    if (u < 32 && c.state.AnyBoundAtUnit(u, id)) { hz = true; break; }
                }
            }
        }
        if (hz) {
            c.EndPendingEncoderOnly(); // split pass cùng batch CB: pass trước đã Store, pass mới Load thấy dữ liệu cũ
            ++c.appleStats.hazardSplits;
        }
    }
    // 4. Pipeline: depth khi depthTest bật (+ có depth thật). MRT: per-slot blend
    // (glEnablei/glBlendFunci) + colorWriteMask (glColorMaski); slot rỗng → Invalid.
    metal::PipelineOpts opts;
    opts.samples = target->sampleCount();
    // GL_SAMPLE_ALPHA_TO_COVERAGE (0x8010) → PipelineOpts.alphaToCoverageEnabled
    // (bridge bake vào MTLRenderPipelineDescriptor; PipelineKey cũng mang cờ).
    opts.alphaToCoverageEnabled = c.state.IsEnabled(0x8010);
    // Depth test bật khi GL_DEPTH_TEST bật VÀ target thật sự có depth buffer.
    // Trước đây nhánh default framebuffer (FBO 0) bị ép `false` → GL_DEPTH_TEST
    // trên default FB im lặng không có tác dụng, dù Renderer đã cấp depth
    // buffer cho default target (makeRenderTargetWithDepth). Đúng theo GL 4.6
    // §17.3.6: default framebuffer CÓ depth (16/24 bit) và depth test phải
    // hoạt động trên đó.
    opts.depth = c.state.IsEnabled(0x0B71) &&
                 (c.state.BoundDrawFBO() == 0 ? target->hasDepth() : hasDepthTex);
    // Stencil: pipeline/pass chỉ khai báo stencil attachment khi target THẬT có
    // stencil (Depth24Stencil8). Test bật/tắt nằm trong stencilDesc.
    opts.stencil = target->hasStencil();
    // Metal: pipeline khai báo depth đúng format attachment của TARGET THẬT
    // (MSAA target có thể không depth dù FBO có depthTex) và phải attach depth
    // khi stencil bật (combined D32S8 dùng chung texture, depth+stencil bắt buộc
    // cùng format).
    opts.depthFmt = (opts.depth || opts.stencil) ? target->depthFormat()
                                                : metal::PixelFormat::Invalid;
    bool passHasDepth = opts.depthFmt != metal::PixelFormat::Invalid;
    if (opts.stencil) {
        const auto& sf = c.state.StencilFront();
        const auto& sb = c.state.StencilBack();
        auto fillFace = [](metal::StencilFaceDesc& d, const StencilFace& g) {
            d.func = g.func; d.ref = g.ref; d.readMask = g.valueMask;
            d.writeMask = g.writeMask; d.sfail = g.sfail; d.dpfail = g.dpfail;
            d.dppass = g.dppass;
        };
        fillFace(opts.stencilDesc.front, sf);
        fillFace(opts.stencilDesc.back, sb);
        opts.stencilDesc.enabled = c.state.IsEnabled(0x0B90); // GL_STENCIL_TEST
    }
    bool defaultFB = (c.state.BoundDrawFBO() == 0);
    // Depth-only FBO (glDrawBuffer(GL_NONE), vd. Voxy HiZ): không được lấy
    // pixelFormat của depth làm colorAttachments[0] — Metal từ chối
    // Depth32Float/Stencil8 vì không color-renderable. Pipeline không color,
    // fragment output bị bỏ đúng như GL khi draw buffer là GL_NONE.
    opts.colorCount = defaultFB ? 1 : (anyColor ? nSlots : 0u);
    for (uint32_t s = 0; s < opts.colorCount && s < 8; ++s) {
        opts.colorFmts[s] = colPtrs[s] ? slotFmts[s] : metal::PixelFormat::Invalid;
        const BlendState& b = c.state.Blend()[s];
        metal::AttachmentBlend& ab = opts.blends[s];
        // GL 4.6: COLOR_LOGIC_OP on ⇒ blend stage bypassed (logic op thay blend).
        ab.enabled = c.state.IsEnabled(0x0BE2, s) && !c.state.IsEnabled(0x0BF2) &&
                     (defaultFB ? s == 0 : colPtrs[s] != nullptr);
        ab.srcRGB = b.srcRGB; ab.dstRGB = b.dstRGB;
        ab.srcAlpha = b.srcAlpha; ab.dstAlpha = b.dstAlpha;
        ab.rgbOp = b.rgbEq; ab.alphaOp = b.alphaEq;
        ab.writeMask = defaultFB ? c.state.ColorMask(0) : c.state.ColorMask(s);
    }
    // IR: identity của render pass đang muốn (để quyết định reuse encoder).
    // Default FB: colorTex=0; FBO: colorTex id thật. hasDepth phân biệt pass có depth.
    GLuint curDrawFBO = c.state.BoundDrawFBO();
    GLuint curColorTex = drawColorTexId; // 0 cho default
    // Thử reuse pipeline đã có khi cùng prog+target format (tránh rebuild key string
    // + mutex mỗi draw). So sánh nativeHandle sau khi lookup; lookup vẫn gọi vì
    // bridge đã cache (rẻ hơn compile). Bước tiếp theo (M5c) sẽ cache key ở Context
    // để bỏ cả lookup khi inputs giống hệt.
    // NOTE: target cho pipeline key phải là target sẽ dùng (pendingTarget khi reuse,
    // target mới khi tạo mới). Khi reuse, pendingTarget và target mới cùng format/size
    // (đã kiểm tra FBO id + hasDepth), nên dùng format của pendingTarget cũng đúng.
    // MRT: encoder cũ chỉ reuse khi đúng bộ attachment (id từng slot khớp).
    auto attachmentsMatch = [&]() -> bool {
        if (c.pendingColorCount != nSlots) return false;
        for (uint32_t s = 0; s < nSlots; ++s) {
            if (c.pendingColorIds[s] != colIds[s]) return false;
            // Cùng texture nhưng khác level/layer/view = pass khác: reuse
            // encoder cũ ghi vào view cũ (atlas animate mip: level đích giữ
            // số 0). Con trỏ view bắt luôn trường hợp texture realloc dưới
            // encoder đang mở. (Trước đây chỉ so id — bất đối xứng với depth.)
            if (c.pendingColorLevels[s] != colLevels[s]) return false;
            if (c.pendingColorLayers[s] != colLayers[s]) return false;
            if (c.pendingColorPtrs[s] != colPtrs[s]) return false;
        }
        // Depth identity: đổi depthTex/level/layer/samples mà chỉ so color
        // thì reuse encoder cũ trên pass depth khác ⇒ vẽ sai/fault.
        if (c.pendingDepthTex != curDepthTexId) return false;
        if (c.pendingDepthLevel != curDepthLevel) return false;
        if (c.pendingDepthLayer != curDepthLayer) return false;
        if (c.pendingDepthPtr != depPtr) return false;
        if (c.pendingSamples != target->sampleCount()) return false;
        return true;
    };
    // Deferred clear chỉ chặn reuse khi nó THUỘC pass này (đúng FBO đích
    // hoặc wildcard Renderer). Deferred đang treo cho FBO khác không liên
    // quan pass hiện tại — chặn reuse vì nó = encoder mới mỗi draw vô ích.
    auto pendingClearBlocksReuse = [&]() -> bool {
        // Wildcard (Resize/init) chỉ thuộc default FBO: draw vào FBO khác
        // (vd animate atlas) không được ăn clear này (xem deferApplies).
        return c.applePendingClear &&
               (c.appleClearFBO == (uint32_t)curDrawFBO ||
                (c.appleClearFBO == 0xFFFFFFFFu && curDrawFBO == 0));
    };
    metal::PixelFormat pipeFmt = target->pixelFormat();
    if (c.pendingEncoder && c.pendingTarget && !pendingClearBlocksReuse() &&
        c.pendingDrawFBO == curDrawFBO && attachmentsMatch() &&
        c.pendingHasDepth == passHasDepth) {
        pipeFmt = c.pendingTarget->pixelFormat();
    }
    // IR pipeline-key cache: nếu mọi input giống pending → tái dùng pipeline,
    // BỎ CẢ bridge lookup (build string + mutex). Trước đây mỗi draw vẫn lookup.
    std::shared_ptr<metal::IRenderPipeline> pipe;
    {
        Context::DiagPhase _dp(c.appleStats, &Context::AppleStats::nsPipe, dgPhase);
        Context::PipelineKey want;
        want.vsLib = pr.appleVS ? pr.appleVS->identity() : 0ull;
        want.fsLib = pr.appleFS ? pr.appleFS->identity() : 0ull;
        want.programGen = pr.linkGen;
        want.fmt = pipeFmt;
        want.stride = casN ? cas[0].stride : 0;
        want.depth = passHasDepth;
        want.samples = opts.samples;
        want.alphaToCoverage = opts.alphaToCoverageEnabled;
        want.stencil = opts.stencil;
        want.depthFmt = opts.depthFmt;
        want.stencilDesc = opts.stencilDesc;
        want.colorCount = opts.colorCount;
        for (uint32_t i = 0; i < opts.colorCount && i < 8; ++i) {
            want.colorFmts[i] = opts.colorFmts[i];
            want.blends[i] = opts.blends[i];
        }
        want.nAttribs = casN;
        for (uint32_t k = 0; k < casN; ++k) want.attribs[k] = cas[k];
        int hit = -1;
        bool negHit = false; // entry hợp lệ nhưng pipe==nullptr = lần tạo trước đã fail
        const uint64_t wantHash = want.hash();
        // EXP25 (thí nghiệm phân biệt, chỉ khi DiagOn): bỏ qua cache, buộc
        // makeCustomPipeline mỗi draw. Nếu chớp hết ở bản này ⇒ key/identity
        // cache sai (trả pipeline của key khác); nếu còn ⇒ loại trừ cache.
        if (!c.DiagOn())
        for (size_t k = 0; k < Context::kPipeCacheN; ++k) {
            auto& e = c.pipeCache[k];
            if (e.valid && e.hash == wantHash && want == e.key) {
                if (e.pipe) hit = (int)k;
                else negHit = true;
                break;
            }
        }
        if (negHit) {
            // Pipeline đã fail deterministic với key này (vd stride lạ chưa
            // giãn được): bỏ qua bridge lookup đắt tiền, rơi thẳng xuống
            // nhánh !pipe. Trước đây mọi draw đều gọi lại bridge, dựng
            // descriptor + thử PSO fail + ghi log (740 lần trong log thiết bị).
            c.appleStats.pipelineLookupSkipped++;
        } else if (hit >= 0) {
            pipe = c.pipeCache[hit].pipe;
            if (hit > 0) // swap-to-front: giữ entry nóng ở đầu với O(1) lần copy
                std::swap(c.pipeCache[0], c.pipeCache[hit]); // (khỏi shift cả mảng key ~1KB)
            c.appleStats.pipelineLookupSkipped++;
        } else {
            c.appleStats.pipelineLookups++;
            auto fsLib = (opts.samples > 1 && pr.appleFSMasked) ? pr.appleFSMasked
                                                                  : pr.appleFS;
            pipe = c.device->makeCustomPipeline(pr.appleVS.get(), "TGLMT_vs", fsLib.get(),
                                                "TGLMT_fs", pipeFmt,
                                                casN ? cas : nullptr, casN,
                                                casN ? cas[0].stride : 0, &opts);
            {
                // Cache cả trường hợp fail (pipe==nullptr, negative entry):
                // kết quả tạo pipeline là hàm xác định của key (lib identity +
                // format + attrib/stride + opts), fail lại mỗi draw chỉ tốn
                // dựng descriptor + gọi PSO hỏng + ghi log.
                for (size_t k = Context::kPipeCacheN - 1; k > 0; --k)
                    c.pipeCache[k] = std::move(c.pipeCache[k - 1]);
                c.pipeCache[0].key = std::move(want);
                c.pipeCache[0].hash = c.pipeCache[0].key.hash();
                c.pipeCache[0].pipe = pipe;
                c.pipeCache[0].valid = true;
            }
        }
    }
    if (!pipe) {
        c.appleStats.noPipeline++;
        c.LogDebug(0, 0, 0, 0, "AppleDrawGL: pipeline nil (format attrib chưa hỗ trợ?)");
        return false;
    }
    // texprobe (fix15, chuyển vị trí ở fix16): mỗi 120 frame, terrain draw đầu
    // tiên — readback GPU lightmap (Sampler2) + atlas (Sampler0). Flush+wait
    // phải nằm TRƯỚC khi tạo encoder cho draw hiện tại: đặt sau encode (như
    // atlasprobe cũ) là end encoder ngay giữa AppleDrawGL — nghi phạm làm
    // mất draw/nước từ fix15 (log: nước tàng hình cả 2 map dù mọi probe lành).
    if (c.DiagOn()) {
        static uint64_t texProbeFrame = UINT64_MAX;
        // EXP24 (thí nghiệm phân biệt): texprobe TẮT hoàn toàn. Flush+wait
        // giữa frame (dù đặt trước encoder) vẫn là commit điểm giữa chuỗi
        // draw — lớp lỗi đã gây họa ở fix15; nếu chớp hết ở bản này thì
        // texprobe là thủ phạm còn lại, fix thật = bỏ probe (hoặc dời hẳn
        // ra SwapBuffers sau present).
        static int texProbeBudget = 0;
        bool terrainProg = false;
        for (auto& ub : pr.uniformBlocks)
            if (ub.name == "ChunkSection") { terrainProg = true; break; }
        if (terrainProg && texProbeBudget > 0 && c.frameSeq % 120 == 0 &&
            texProbeFrame != c.frameSeq) {
            texProbeFrame = c.frameSeq;
            --texProbeBudget;
            auto probeTex = [&](const char* sampName, const char* tag) {
                auto uit = pr.samplerUnits.find(sampName);
                GLuint unit = (uit != pr.samplerUnits.end()) ? uit->second : 0;
                GLuint txid = c.state.BoundTexture(
                    unit, KindTarget(KindOf(pr.samplerKind, sampName)));
                auto tit = c.textures.find(txid);
                if (tit == c.textures.end() || !tit->second.gpu ||
                    !tit->second.w || !tit->second.h) {
                    fprintf(stderr,
                            "[TGLMT] texprobe# frame=%llu prog@%u %s tex=%u MISS\n",
                            (unsigned long long)c.frameSeq, prog, tag, txid);
                    fflush(stderr);
                    return;
                }
                auto& t = tit->second;
                if (metal::PixelFormatBytes(t.gpu->pixelFormat()) != 4) return;
                const size_t w = t.w, h = t.h;
                std::vector<uint8_t> fb(w * h * 4, 0);
                c.FlushPendingEncoder();
                c.CommitAndWait();
                auto wt = c.device->wrapAsTarget(t.gpu.get(), nullptr);
                if (!wt || !wt->readback(fb.data(), w * 4)) {
                    fprintf(stderr,
                            "[TGLMT] texprobe# frame=%llu prog@%u %s tex=%u FAIL\n",
                            (unsigned long long)c.frameSeq, prog, tag, txid);
                    fflush(stderr);
                    return;
                }
                const size_t npx = w * h;
                const size_t stride = std::max<size_t>(1, npx / 8192);
                size_t nz = 0, tot = 0;
                double sr = 0, sg = 0, sb = 0;
                for (size_t i = 0; i < npx; i += stride) {
                    const uint8_t* q = fb.data() + i * 4;
                    if (q[0] | q[1] | q[2] | q[3]) ++nz;
                    sr += q[0]; sg += q[1]; sb += q[2];
                    ++tot;
                }
                fprintf(stderr,
                        "[TGLMT] texprobe# frame=%llu prog@%u %s tex=%u %zux%zu "
                        "nz=%zu/%zu avg=(%.3f,%.3f,%.3f)\n",
                        (unsigned long long)c.frameSeq, prog, tag, txid, w, h,
                        nz, tot, tot ? sr / (255.0 * (double)tot) : 0.0,
                        tot ? sg / (255.0 * (double)tot) : 0.0,
                        tot ? sb / (255.0 * (double)tot) : 0.0);
                fflush(stderr);
            };
            probeTex("Sampler2", "lightmap");
            probeTex("Sampler0", "atlas");
        }
    }
    // 5. Encoder IR (deferred materialization): 1 encoder cho N draw liên tiếp.
    // Trước đây: mỗi draw = 1 commandBuffer + 1 renderPass + commit (1 GL → 3 Metal).
    // Giờ: cùng target + cùng hasDepth + không có pendingClear → tái dùng encoder,
    // chỉ setPipeline khi nativeHandle đổi, chỉ set* khi dirty.
    std::shared_ptr<metal::IRenderEncoder> enc;
    bool isNewEncoder = false;
    {
        bool canReuse = c.pendingEncoder && c.pendingTarget && !pendingClearBlocksReuse() &&
                        c.pendingDrawFBO == curDrawFBO && attachmentsMatch() &&
                        c.pendingHasDepth == passHasDepth;
        if (canReuse) {
            enc = c.pendingEncoder;
            target = c.pendingTarget; // dùng target đang mở (tránh wrap mới mỗi draw)
            c.appleStats.encoderReused++;
        } else {
            if (c.pendingEncoder) c.EndPendingEncoderOnly(); // đổi pass/target: encoder mới nối cùng batch CB
            // P1: CB render mới phải commit SAU compute CB đang dồn (draw này +
            // draw sau đọc kết quả compute qua hazard tracking của queue).
            c.FlushPendingCompute(false);
            metal::LoadOp cl = metal::LoadOp::Load, dl = metal::LoadOp::Load;
            // MRT per-slot: LoadOp + ClearColor từng attachment (slotLoads[s]
            // nullptr → pass-level cl/cc cho mọi slot). glClear → Clear mọi slot
            // với clearColor; glClearBufferfv(COLOR,d) → chỉ slot d.
            metal::LoadOp slotLoads[8];
            metal::ClearColor slotColors[8];
            for (uint32_t s = 0; s < 8; ++s) {
                slotLoads[s] = metal::LoadOp::Load;
                slotColors[s] = metal::ClearColor{(double)c.clearColor[0],
                                                  (double)c.clearColor[1],
                                                  (double)c.clearColor[2],
                                                  (double)c.clearColor[3]};
            }
            const metal::LoadOp* slotLoadsPtr = nullptr;
            const metal::ClearColor* slotColorsPtr = nullptr;
            // Deferred clear chỉ áp dụng khi draw hiện tại ĐÚNG FBO đích của
            // glClear. Wildcard 0xFFFFFFFF (Renderer đặt khi tạo/resize
            // DEFAULT target) chỉ thuộc FBO 0: trước đây nó áp lên MỌI FBO,
            // nên draw đầu tiên sau resize nếu là animate-atlas sẽ bị
            // LoadOp::Clear toàn level bằng clearColor hiện tại — tile tĩnh
            // (animate chỉ vẽ lại tile động) bị xoá sạch = nước/atlas chớp
            // theo LOD. Sai đích: GIỮ pending cho draw đúng đích sau này.
            const bool deferApplies =
                c.applePendingClear &&
                (c.appleClearFBO == (uint32_t)curDrawFBO ||
                 (c.appleClearFBO == 0xFFFFFFFFu && curDrawFBO == 0));
            if (c.applePendingClear && !deferApplies) {
                // clrmiss#: giữ deferred treo, chờ draw vào đúng FBO đích.
                if (c.DiagOn()) {
                    static uint64_t nMiss = 0;
                    if (nMiss++ < 32)
                        fprintf(stderr,
                                "[TGLMT] clrmiss# clearFbo=%u drawFbo=%u mask=0x%x "
                                "rgba=(%.3f,%.3f,%.3f,%.3f) (deferred giữ nguyên)\n",
                                c.appleClearFBO, (uint32_t)curDrawFBO, c.appleClearMask,
                                c.clearColor[0], c.clearColor[1], c.clearColor[2],
                                c.clearColor[3]);
                }
            }
            if (deferApplies) {
                if (c.appleClearMask & 0x00004000u) { // COLOR_BUFFER_BIT
                    bool all = c.appleClearColorAll;
                    uint8_t bits = (uint8_t)(c.appleClearColorSlots & 0xFFu);
                    // glClear (all) tôn trọng color mask: mask != 0xF ở slot
                    // thì slot đó Load (bảo thủ như đường immediate). Đường
                    // pass-level (không all/bits, vd wildcard khởi tạo) chỉ
                    // Clear khi slot 0 mask đủ.
                    bool passLevelMaskOk = (all || bits) || c.state.ColorMask(0) == 0xF;
                    if (passLevelMaskOk)
                        cl = metal::LoadOp::Clear; // pass-level (đường không-MRT giữ nguyên)
                    if (all || bits) {
                        bool anyLoad = false;
                        for (uint32_t s = 0; s < nSlots && s < 8; ++s) {
                            bool doS = all || ((bits >> s) & 1u);
                            if (all && c.state.ColorMask(s) != 0xF) doS = false;
                            if (doS && (bits >> s & 1u))
                                slotColors[s] = metal::ClearColor{
                                    (double)c.appleClearColorSlot[s][0],
                                    (double)c.appleClearColorSlot[s][1],
                                    (double)c.appleClearColorSlot[s][2],
                                    (double)c.appleClearColorSlot[s][3]};
                            slotLoads[s] = doS ? metal::LoadOp::Clear : metal::LoadOp::Load;
                            anyLoad |= !doS;
                        }
                        if (anyLoad || !all || bits) {
                            // Có slot phải giữ nội dung, hoặc màu đến từ
                            // snapshot per-slot (glClear deferred): pass-level
                            // clearColor là giá trị HIỆN TẠI, không phải lúc
                            // gọi glClear — bắt buộc đi đường per-slot.
                            slotLoadsPtr = slotLoads;
                            slotColorsPtr = slotColors;
                        }
                    }
                }
                if (c.appleClearMask & 0x00000100u) dl = metal::LoadOp::Clear; // DEPTH_BUFFER_BIT
                c.applePendingClear = false;
                c.appleClearMask = 0;
                c.appleClearColorSlots = 0;
                c.appleClearColorAll = false;
            }
            // Đồng bộ slotLoads từ pass-level (để bật per-slot pointer bất kỳ lúc
            // nào cũng không mất giá trị Clear của các slot trước đó).
            if (!slotLoadsPtr)
                for (uint32_t s = 0; s < nSlots && s < 8; ++s) slotLoads[s] = cl;
            // glInvalidateFramebuffer (spec §18.4): attachment đã bị invalidate →
            // nội dung undefined → loadAction=DontCare (TBDR không cần đọc tile từ
            // DRAM). Chỉ áp khi KHÔNG có pending Clear cho bit đó. Tiêu thụ cờ khi
            // encoder sinh ra (nội dung mới do chính pass này tạo).
            {
                // MRT: từng slot theo texture id + level của chính slot đó (R4:
                // invalidate level khác không được DontCare level này).
                auto undefBit = [](GLint lvl) -> uint32_t {
                    return lvl >= 32 ? 0xFFFFFFFFu : (1u << (uint32_t)(lvl < 0 ? 0 : lvl));
                };
                for (uint32_t s = 0; s < nSlots && s < 8; ++s) {
                    if (slotLoads[s] != metal::LoadOp::Load || !colIds[s]) continue;
                    auto tit = c.textures.find(colIds[s]);
                    if (tit != c.textures.end() &&
                        (tit->second.contentUndefinedMask & undefBit(colLevels[s]))) {
                        slotLoads[s] = metal::LoadOp::DontCare;
                        slotLoadsPtr = slotLoads;
                        tit->second.contentUndefinedMask &= ~undefBit(colLevels[s]);
                    }
                }
                if (dl == metal::LoadOp::Load && curDrawFBO) {
                    auto fit = c.fbos.find(curDrawFBO);
                    if (fit != c.fbos.end() && fit->second.depthTex) {
                        auto dit = c.textures.find(fit->second.depthTex);
                        if (dit != c.textures.end() &&
                            (dit->second.contentUndefinedMask & undefBit(curDepthLevel))) {
                            dl = metal::LoadOp::DontCare;
                            dit->second.contentUndefinedMask &= ~undefBit(curDepthLevel);
                        }
                    }
                }
            }
            enc = c.device->makeRenderEncoderActions(
                target.get(), pipe.get(),
                metal::ClearColor{(double)c.clearColor[0], (double)c.clearColor[1],
                                  (double)c.clearColor[2], (double)c.clearColor[3]},
                c.clearDepth, cl, dl, slotLoadsPtr, slotColorsPtr);
            if (!enc) {
                c.appleStats.miscFail++;
                // fixico8: encoder nil thường = depth-attachment sai format
                // (FBO depth RGBA8 vs pipeline Depth32Float) → draw bị bỏ im lặng.
                if (c.DiagOn()) {
                    static uint64_t nEncNil = 0;
                    if (nEncNil++ < 24)
                        fprintf(stderr,
                                "[TGLMT] encnil# fbo=%u colorTex=%u depth=%d pipeFmt=%u "
                                "cl=%d dl=%d\n",
                                (unsigned)curDrawFBO, (unsigned)curColorTex,
                                (int)opts.depth, (unsigned)pipeFmt, (int)cl, (int)dl);
                }
                return false;
            }
            c.pendingEncoder = enc;
            c.pendingTarget = target;
            c.pendingPipeline = pipe;
            c.pendingHasDepth = passHasDepth;
            c.pendingDrawFBO = curDrawFBO;
            c.pendingColorTex = curColorTex;
            c.pendingColorCount = (uint8_t)(nSlots > 8 ? 8 : nSlots);
            for (uint32_t s = 0; s < nSlots && s < 8; ++s) {
                c.pendingColorIds[s] = colIds[s];
                c.pendingColorLevels[s] = colLevels[s];
                c.pendingColorLayers[s] = colLayers[s];
                c.pendingColorPtrs[s] = colPtrs[s];
            }
            // Depth identity của pass vừa tạo (attachmentsMatch so ở draw sau).
            c.pendingDepthTex = curDepthTexId;
            c.pendingDepthLevel = curDepthLevel;
            c.pendingDepthLayer = curDepthLayer;
            c.pendingDepthPtr = depPtr;
            c.pendingSamples = target->sampleCount();
            // R1: ghi qua attachment cũng là chạm texture đang bay — đóng dấu
            // gen như sampler-bind để CPU ghi sau (TexImage/TexSubImage
            // level>0, staged flush) chờ CB này xong qua
            // WaitTextureInflightRead, thay vì ghi đè lên pass còn bay
            // (atlas animate của MC: ghi RT không stamp → upload thắng/thua
            // theo timing = nước/kelp chớp trên A11). Batch commit đóng lại
            // gen thật qua pendingTextureStamps như sampler.
            for (uint32_t s = 0; s < nSlots && s < 8; ++s) {
                if (!colIds[s]) continue;
                auto tit = c.textures.find(colIds[s]);
                if (tit != c.textures.end()) {
                    c.StampTextureRead(tit->second, colIds[s]);
                    c.NoteTextureUsed(colIds[s]);
                }
            }
            if (curDepthTexId) {
                auto dit = c.textures.find(curDepthTexId);
                if (dit != c.textures.end()) {
                    c.StampTextureRead(dit->second, curDepthTexId);
                    c.NoteTextureUsed(curDepthTexId);
                }
            }
            // Encoder mới đã có pipeline (bridge set ở creation) + chưa có state nào:
            // đánh dấu mọi shadow là invalid để lần set đầu luôn encode.
            c.pendingViewportValid = false;
            c.pendingCullValid = false;
            c.pendingBlendValid = false;
            c.pendingDepthValid = false;
            c.pendingDepthState.reset();
            c.pendingFillValid = false;
            c.pendingPolyOffValid = false;
            c.pendingScissorValid = false;
            c.appleStats.encodersCreated++;
            isNewEncoder = true;
        }
        // Reused encoder nhưng pipeline khác → đổi pipeline giữa pass (Metal cho phép
        // khi hasDepth giống nhau, đã gate ở canReuse).
        if (!isNewEncoder) {
            uint64_t wantH = pipe->nativeHandle();
            uint64_t haveH = c.pendingPipeline ? c.pendingPipeline->nativeHandle() : 0;
            if (haveH && wantH == haveH) {
                c.appleStats.pipelineReused++; // 0 Metal cho pipeline
            } else {
                enc->setPipeline(pipe.get());
                c.pendingPipeline = pipe;
            }
        }
    }
    if (target->sampleCount() > 1 && pr.appleFSMasked) {
        uint32_t smask = 0xFFFFFFFFu;
        c.state.GetShadow(0x8E52 /*SAMPLE_MASK_VALUE*/, &smask, sizeof(smask));
        if (c.state.IsEnabled(0x80A0 /*SAMPLE_COVERAGE*/)) {
            float cov = 1.0f;
            c.state.GetShadow(0x80AA /*SAMPLE_COVERAGE_VALUE*/, &cov, sizeof(cov));
            GLint inv = 0;
            c.state.GetShadow(0x80AB /*SAMPLE_COVERAGE_INVERT*/, &inv, sizeof(inv));
            uint32_t n = (uint32_t)((cov <= 0.0f) ? 0.0f : cov * target->sampleCount());
            uint32_t bits = 0;
            for (uint32_t k = 0; k < n && k < 32; ++k)
                bits |= (1u << (k * 31u / (n ? n : 1u) % 32u));
            if (n == 0) bits = 0;
            if (inv) bits = ~bits;
            smask &= bits;
        }
        enc->setFragmentBytes(&smask, sizeof(smask), 30);
    }
    // GL_ARB_sample_shading / GL_OES_sample_shading: MIN_SAMPLE_SHADING_VALUE
    // (0x8C37) + enable SAMPLE_SHADING (0x8C36) đã track + query đúng (xem
    // gl_raster.cpp / gl_get.cpp). Phần rasterization Metal KHÔNG có API tương
    // đương: MSL không có per-sample shading rate (Metal chỉ có
    // rasterizationRateMap = pixel coarsening, không phải per-sample shading),
    // và Metal MSAA resolve luôn trộn theo coverage → không thể tạo N bộ
    // fragment input riêng cho N sample như spec §14.3.1.1 yêu cầu.
    // Vì vậy SAMPLE_SHADING bị bỏ qua khi rasterize; đây là GIỚI HẠN THẬT của
    // Metal, không phải state bị bỏ sót. Ghi log 1 lần khi app dùng để
    // không tưởng im lặng là đã hỗ trợ.
    if (target->sampleCount() > 1 && c.state.IsEnabled(0x8C36 /*SAMPLE_SHADING*/)) {
        float mss = 0.0f;
        c.state.GetShadow(0x8C37 /*MIN_SAMPLE_SHADING_VALUE*/, &mss, sizeof(mss));
        if (mss > 0.0f && c.DiagOn()) {
            static int nSS = 0;
            if (++nSS <= 4)
                fprintf(stderr,
                        "[TGLMT] sample_shading: SAMPLE_SHADING on, MIN_SAMPLE_SHADING_VALUE=%.3f"
                        " — Metal không hỗ trợ per-sample shading rate, bỏ qua (giới hạn Metal)\n",
                        (double)mss);
        }
    }
    // Viewport/scissor (GL→Metal convert) — IR dirty-check: chỉ encode khi đổi.
    {
        // Viewport index của draw: GL chọn viewport theo gl_ViewportIndex của
        // geometry shader và dùng scissor box ứng với index đó (spec §14.9.2).
        // Metal không render nhiều viewport trong 1 pass → chỉ viewport hiện tại
        // (TGLMT: index luôn 0 vì GS emulate bằng compute-prepass, xem
        // StateTracker::CurrentViewportIndex).
        const int vpIdx = (int)c.state.CurrentViewportIndex();
        ViewportState vp0 = c.state.GetViewport(vpIdx);
        float th = (float)target->height();
        bool upper = c.state.ClipOrigin() == 0x8CA2; // UPPER_LEFT (đã đối chiếu gl.xml)
        bool z10 = c.state.ClipDepth() == 0x935F;    // ZERO_TO_ONE (đã đối chiếu gl.xml)
        metal::Viewport mvp = GLViewportToMetal(vp0.x, vp0.y, vp0.w, vp0.h, vp0.n, vp0.f,
                                               th, upper, z10);
        // Viewport chưa set (w=0) → fullscreen target (cùng dấu với converted:
        // GL-correct = h<0; UPPER_LEFT = h>0)
        if (vp0.w <= 0 || vp0.h <= 0) {
            double H = (double)target->height();
            double W = (double)target->width();
            mvp = upper ? metal::Viewport{0, 0, W, H, 0, 1}
                        : metal::Viewport{0, H, W, -H, 0, 1};
        }
        bool vpSame = c.pendingViewportValid &&
                      c.pendingViewport.x==mvp.x && c.pendingViewport.y==mvp.y &&
                      c.pendingViewport.w==mvp.w && c.pendingViewport.h==mvp.h &&
                      c.pendingViewport.n==mvp.n && c.pendingViewport.f==mvp.f;
        if (!vpSame) {
            enc->setViewport(mvp);
            c.pendingViewport = mvp;
            c.pendingViewportValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
        bool scissorOn = c.state.IsEnabled(0x0C11);
        if (scissorOn) { // SCISSOR_TEST
            auto sc = c.state.GetScissor(vpIdx);
            metal::ScissorRect mr = GLScissorToMetal(sc.x, sc.y, sc.w, sc.h, (int)target->height(),
                                                   upper);
            // kẹp vào target (Metal_scissor vượt biên → lỗi validation)
            if (mr.x < target->width() && mr.y < target->height()) {
                if (mr.x + mr.w > target->width()) mr.w = target->width() - mr.x;
                if (mr.y + mr.h > target->height()) mr.h = target->height() - mr.y;
                bool scSame = c.pendingScissorValid && c.pendingScissorEnabled &&
                              c.pendingScissor.x==mr.x && c.pendingScissor.y==mr.y &&
                              c.pendingScissor.w==mr.w && c.pendingScissor.h==mr.h;
                if (!scSame) {
                    enc->setScissorRect(mr);
                    c.pendingScissor = mr;
                    c.pendingScissorEnabled = true;
                    c.pendingScissorValid = true;
                } else {
                    c.appleStats.stateSkipped++;
                }
            }
        } else if (c.pendingScissorValid && c.pendingScissorEnabled) {
            // FIX scis7: tắt scissor sau khi đã bật → PHẢI set encoder về full
            // target. Trước đây chỉ clear flag → encoder giữ scissorRect cũ →
            // các draw sau trong CÙNG pass bị clip vào rect 80x80 cũ (mất chữ
            // nút + mất icon GUI có scissorArea=null — GuiRenderer.executeDraw
            // gọi renderPass.disableScissor() khi scissorArea==null).
            metal::ScissorRect full{0, 0, (uint32_t)target->width(),
                                    (uint32_t)target->height()};
            enc->setScissorRect(full);
            c.pendingScissor = full;
            c.pendingScissorEnabled = false;
            c.pendingScissorValid = true;
        }
    }
    // Cull / fillMode / blendColor / depthState — dirty-check từng món.
    {
        bool cullOn = c.state.IsEnabled(0x0B44);
        uint32_t cullM = c.state.CullMode(), frontF = c.state.FrontFace();
        // GL-correct viewport (h<0) lật orientation visual trong Metal fb-space:
        // face CCW của GL xuất hiện CW → phải đảo frontFace để cull đúng GL
        // (verify tích hợp: neg-vp + front CCW → cull; front CW → sống).
        if (c.state.ClipOrigin() != 0x8CA2)
            frontF = (frontF == 0x0900) ? 0x0901u : 0x0900u;
        bool cullSame = c.pendingCullValid && c.pendingCullEnabled==cullOn &&
                        c.pendingCullMode==cullM && c.pendingFrontFace==frontF;
        if (!cullSame) {
            enc->setCullMode(cullOn, cullM, frontF);
            c.pendingCullEnabled = cullOn;
            c.pendingCullMode = cullM;
            c.pendingFrontFace = frontF;
            c.pendingCullValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
    }
    {   // GL_DEPTH_CLAMP (ARB_depth_clamp): clamp=true → MTLDepthClipModeClamp.
        bool depthClamp = c.state.IsEnabled(0x864F);
        bool dcSame = c.pendingDepthClampValid && c.pendingDepthClamp == depthClamp;
        if (!dcSame) {
            enc->setDepthClipMode(depthClamp);
            c.pendingDepthClamp = depthClamp;
            c.pendingDepthClampValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
    }
    {
        bool wantLines = (c.state.PolygonMode() == 0x1B01);
        bool fillSame = c.pendingFillValid && c.pendingFillLines == wantLines;
        // Metal default là FILL: chỉ encode khi muốn LINES (tránh 1 Metal call mỗi draw
        // cho case FILL phổ biến). Khi từ LINES về FILL trong cùng encoder, phải
        // encode lại FILL (không thì kẹt LINES).
        if (!fillSame) {
            enc->setTriangleFillModeLines(wantLines);
            c.pendingFillLines = wantLines;
            c.pendingFillValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
    }
    {
        float bc[4];
        c.state.GetBlendColor(bc);
        bool bSame = c.pendingBlendValid &&
                     c.pendingBlend[0]==bc[0] && c.pendingBlend[1]==bc[1] &&
                     c.pendingBlend[2]==bc[2] && c.pendingBlend[3]==bc[3];
        // Blend color chỉ ảnh hưởng khi blend bật CONSTANT_*: vẫn encode 1 lần đầu
        // (pending invalid), sau đó skip khi trùng — đúng "0 Metal khi không đổi".
        if (!bSame) {
            enc->setBlendColor(bc[0], bc[1], bc[2], bc[3]);
            c.pendingBlend[0]=bc[0]; c.pendingBlend[1]=bc[1];
            c.pendingBlend[2]=bc[2]; c.pendingBlend[3]=bc[3];
            c.pendingBlendValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
    }
    std::shared_ptr<metal::IDepthStencilState> dss;
    if (opts.depth || opts.stencil) {
        uint32_t df = c.state.Depth().func;
        bool dw = c.state.Depth().writeMask;
        bool dSame = c.pendingDepthValid && c.pendingDepthFunc==df &&
                     c.pendingDepthMask==dw && c.pendingDepthState &&
                     !opts.stencil; // stencil config không nằm trong cache depth-only
        if (dSame) {
            c.appleStats.depthReused++;
        } else {
            dss = c.device->makeDepthStencilStateEx(df, dw, opts.depth, opts.stencilDesc);
            if (!dss) { c.appleStats.miscFail++; return false; }
            enc->setDepthStencilState(dss.get());
            c.pendingDepthFunc = df;
            c.pendingDepthMask = dw;
            c.pendingDepthState = dss;
            c.pendingDepthValid = true;
        }
        if (opts.stencilDesc.enabled)
            enc->setStencilReference(opts.stencilDesc.front.ref, opts.stencilDesc.back.ref);
    } else if (c.pendingDepthValid) {
        // Từ depth → không depth trong cùng pass: pipeline đã đổi sang non-depth
        // (hasDepth gate flush), depth attachment không còn ý nghĩa → xóa shadow.
        c.pendingDepthValid = false;
        c.pendingDepthState.reset();
    }
    // glPolygonOffset / glPolygonOffsetClamp (ARB_polygon_offset_clamp) →
    // Metal setDepthBias:bias slopeScale:clamp. Spec §17.4.3.1:
    //   offset = factor×DZ + r×units
    // Metal: bias + slopeScale×maxDepthSlope
    //   slopeScale ← factor        (cùng nhân max-depth-slope)
    //   bias       ← units × r     (r = minimum resolvable difference)
    //   clamp      ← clamp         (0 = không clamp theo convention Vulkan/Metal)
    // Metal's depthBias is expressed in 2^-24 depth units (the same fixed-point
    // ULP D3D/GL drivers use), not in normalised [0,1] depth. Passing
    // units/2^24 here made every offset ~1.7e7 times too small and it vanished
    // (test_polygon_offset_apple). GL depth-range r for a 24-bit buffer is
    // 1/(2^24−1); Metal's bias already includes that r, so pass `units`
    // unchanged (and `factor` unchanged for the slope term).
    {
        const bool poOn = opts.depth && c.state.IsEnabled(0x8037 /*GL_POLYGON_OFFSET_FILL*/);
        float bias = poOn ? c.state.PolygonUnits() : 0.0f;
        float slope = poOn ? c.state.PolygonFactor() : 0.0f;
        float clampV = poOn ? c.state.PolygonClamp() : 0.0f;
        bool poSame = c.pendingPolyOffValid &&
                      c.pendingPolyBias == bias && c.pendingPolySlope == slope &&
                      c.pendingPolyClamp == clampV;
        if (!poSame) {
            enc->setDepthBias(bias, slope, clampV);
            c.pendingPolyBias = bias;
            c.pendingPolySlope = slope;
            c.pendingPolyClamp = clampV;
            c.pendingPolyOffValid = true;
        } else {
            c.appleStats.stateSkipped++;
        }
    }
    // Diag tint (Mac+iOS): dump attribute THẬT sẽ bind cho prog có
    // ColorModulator — loc/buffer/offset/stride/type/norm + 16 byte đầu
    // element của vertex `first`. Tint R-only mà CM staged trắng ⇒ nghi
    // vertex-color attribute fetch (format/offset/buffer sai). Cap 24 draw.
    if (dgPhase) {
        bool hasCM = false;
        for (auto& e : pr.uniformLayout)
            if (!e.isVS && e.name == "ColorModulator") { hasCM = true; break; }
        if (hasCM && casN >= 3) { // POSITION_TEX_COLOR (prog105 kiểu) — bỏ qua dirt 2-attrib
            static int nAttrDump = 0;
            if (++nAttrDump <= 24) {
                fprintf(stderr,
                        "[TGLMT] tintattr#%d prog=%u first=%d count=%d indexed=%d\n",
                        nAttrDump, prog, (int)first, (int)count, indexed ? 1 : 0);
                for (uint32_t k = 0; k < casN; ++k) {
                    const metal::CustomAttrib& ca = cas[k];
                    if (ca.bufferIndex >= 16 || !(bindMask & (1u << ca.bufferIndex))) continue;
                    const uint8_t* src = nullptr;
                    size_t base = 0;
                    if (expandedBufs[ca.bufferIndex]) {
                        src = (const uint8_t*)expandedBufs[ca.bufferIndex]->contents();
                    } else if (bindMap[ca.bufferIndex].id != 0 &&
                               bindMap[ca.bufferIndex].id != 0xFFFFFFFFu) {
                        auto bit2 = c.buffers.find(bindMap[ca.bufferIndex].id);
                        if (bit2 != c.buffers.end() && bit2->second.gpu) {
                            src = (const uint8_t*)bit2->second.gpu->contents();
                            base = bindMap[ca.bufferIndex].off;
                        }
                    }
                    char hex[256] = {};
                    if (src) {
                        // indexed draw: vertex thật đầu tiên ~ index đầu; dump 4 vertex đầu để thấy pattern
                        for (int vtx = 0; vtx < 4; ++vtx) {
                            size_t off = base + ca.offset + (size_t)vtx * ca.stride;
                            snprintf(hex + vtx * 48, 48, "[v%d]", vtx);
                            for (int i = 0; i < 16; ++i)
                                snprintf(hex + vtx * 48 + 4 + i * 3, 4, "%02x ", src[off + i]);
                        }
                    }
                    fprintf(stderr,
                            "[TGLMT]   attr loc=%d bufIdx=%d off=%u stride=%u size=%u "
                            "type=0x%x norm=%d bytes[v0]=%s\n",
                            (int)ca.loc, (int)ca.bufferIndex, (unsigned)ca.offset,
                            (unsigned)ca.stride, (unsigned)ca.size, ca.type,
                            ca.normalized ? 1 : 0, src ? hex : "(nosrc)");
                }
                fflush(stderr);
            }
        }
    }
    // Vertex buffers theo binding + ghi nhận cho conditional-flush.
    // Giải shared_ptr ĐỘT NÀY (sau mọi flush) để bind đúng buffer vừa ghi.
    for (int bi = 0; bi < 16; ++bi) {
        if (!(bindMask & (1u << bi))) continue;
        if (legacyActive) {
            // Fixed-function: buffer đỉnh do gl_legacy_draw.cpp dựng (ring
            // allocator hoặc buffer tạm), offset nằm trong đó.
            if (!c.legacy.vertexBuffer) { c.appleStats.miscFail++; return false; }
            enc->setVertexBuffer(c.legacy.vertexBuffer.get(), c.legacy.vertexOffset,
                                 (uint32_t)bi);
            continue;
        }
        if (bindMap[bi].id == 0) { // slot fill zero (attribute shader đọc, GL array tắt)
            auto zb = VertexFillZeroBuf(c);
            if (!zb) { c.appleStats.miscFail++; return false; }
            enc->setVertexBuffer(zb.get(), 0, (uint32_t)bi);
            continue;
        }
        auto bit = c.buffers.find(bindMap[bi].id);
        if (bit == c.buffers.end() || !bit->second.gpu) {
            c.errors.Record(0x0502); // vertex buffer của attrib đã mất — INVALID_OPERATION
            c.appleStats.miscFail++; return false;
        }
        if (expandedBufs[bi]) {
            // Buffer đã giãn stride: dữ liệu bắt đầu tại baseOff của nguồn nên
            // offset bind = 0 (offset trong đỉnh do attribute offset đảm nhiệm).
            enc->setVertexBuffer(expandedBufs[bi].get(), 0, (uint32_t)bi);
        } else {
            enc->setVertexBuffer(bit->second.gpu.get(), bindMap[bi].off, (uint32_t)bi);
            // encbind (fix22): buffer ĐÃ resolve tại điểm bind thật (so với
            // dump đọc state ở cuối AppleDrawGL) — bắt lệch id/offset/gen
            // giữa hai thời điểm trong cùng draw call.
            if (c.DiagOn() && c.frameSeq % 180 == 0) {
                static int budgetEncBind = 200;
                bool terrainB = false;
                for (auto& b : pr.uniformBlocks)
                    if (b.name == "ChunkSection") { terrainB = true; break; }
                if (terrainB && budgetEncBind > 0 &&
                    bit->second.gpu->length() >= bindMap[bi].off + 12) {
                    --budgetEncBind;
                    const float* fp = (const float*)((const uint8_t*)
                        bit->second.gpu->contents() + bindMap[bi].off);
                    fprintf(stderr,
                            "[TGLMT] encbind# frame=%llu prog@%u slot%d buf=%u off=%zu "
                            "gpu=%p len=%zu f0=(%g,%g,%g) gen=%llu\n",
                            (unsigned long long)c.frameSeq, prog, bi,
                            bindMap[bi].id, bindMap[bi].off,
                            (const void*)bit->second.gpu.get(),
                            bit->second.gpu->length(), fp[0], fp[1], fp[2],
                            (unsigned long long)bit->second.contentGen);
                    fflush(stderr);
                }
            }
            StampBufferPoolGen(c, bindMap[bi].id, bit->second);
        }
        c.NoteBufferUsed(bindMap[bi].id);
    }
    // Uniforms tách VS/FS — IR staging cache + ring upload (0 alloc khi đổi):
    // nếu bytes giống lần trước cùng program thì tái dùng buffer+offset cũ.
    std::shared_ptr<metal::IBuffer> vsUbuf, fsUbuf;
    size_t vsUoff = 0, fsUoff = 0;
    {
        Context::DiagPhase _dp(c.appleStats, &Context::AppleStats::nsUniform, dgPhase);
        // Diag ring-bind: local offset của ColorModulator trong fsb (cache theo prog).
        auto cmLocalOf = [&]() -> int {
            static std::map<GLuint, int> cmCache;
            auto cit = cmCache.find(prog);
            if (cit != cmCache.end()) return cit->second;
            int res = -1;
            for (auto& e : pr.uniformLayout) {
                if (e.isVS || e.name != "ColorModulator" || e.loc < 0) continue;
                size_t base = (pr.vsUBSize + 15) & ~((size_t)15);
                res = (int)((e.offset >= base) ? e.offset - base : e.offset);
                break;
            }
            cmCache[prog] = res;
            return res;
        };
        // Gen-cache: không setter nào chạy từ lần staging trước (cùng frame,
        // cache bị invalidate ở NextFrame) → tái dùng buffer+offset cũ, bỏ
        // hẳn zero-fill + dựng staging + memcmp. (uniformReused vẫn đếm.)
        {
            auto& uc0 = c.uniformCache;
            if (uc0.valid && uc0.prog == prog && uc0.stagedGen == pr.uniformGen &&
                uc0.vsBuf && uc0.fsBuf) {
                // Rebind region cũ vào batch này: đóng dấu ring ref để
                // batch-commit restamp mốc gen THẬT (xem NoteRingRef).
                c.NoteRingRef(uc0.vsBuf.get());
                c.NoteRingRef(uc0.fsBuf.get());
                if (dgPhase) {
                    int cl = cmLocalOf();
                    if (cl >= 0 && uc0.fsBytes.size() >= (size_t)cl + 16) {
                        float expv[4];
                        memcpy(expv, uc0.fsBytes.data() + cl, 16);
                        c.RecordRingBind(prog, uc0.fsBuf.get(), uc0.fsOff, expv);
                    }
                }
                if (dgPhase) {
                    static std::set<GLuint> seenGenHit;
                    static uint64_t nGenHit = 0;
                    if (seenGenHit.insert(prog).second && ++nGenHit <= 64) {
                        fprintf(stderr,
                                "[TGLMT] tintgenhit#%llu prog=%u fsOff=%zu "
                                "(gen-cache hit, không restage)\n",
                                (unsigned long long)nGenHit, prog, uc0.fsOff);
                        fflush(stderr);
                    }
                }
                enc->setVertexBuffer(uc0.vsBuf.get(), uc0.vsOff, 16);
                enc->setFragmentBuffer(uc0.fsBuf.get(), uc0.fsOff, 16);
                ++c.appleStats.uniformReused;
                goto uniformBound;
            }
        }
        // Metal argument buffer size phải phủ hết aligned size của MSL struct
        // (vec3 cuối struct chiếm 16B dù GL uniform chỉ 12B).
        size_t vsSize = std::max<size_t>(16, (pr.vsUBSize + 15u) & ~size_t(15));
        size_t fsSize = std::max<size_t>(16, (pr.fsUBSize + 15u) & ~size_t(15));
        // Scratch tái dùng (thread_local): cấp phát vector mỗi draw là malloc
        // + memset 2 lần × hàng trăm draw/frame.
        thread_local std::vector<uint8_t> vsb, fsb;
        if (vsb.size() != vsSize) vsb.assign(vsSize, 0); else std::fill(vsb.begin(), vsb.end(), 0);
        if (fsb.size() != fsSize) fsb.assign(fsSize, 0); else std::fill(fsb.begin(), fsb.end(), 0);
        for (auto& e : pr.uniformLayout) {
            // Diag tint 1.21 (standalone uniform): giá trị ColorModulator THỰC SỰ
            // đưa vào FS buffer — kể cả loc<0/chưa set (in "unset").
            if (dgPhase && !e.isVS && e.name == "ColorModulator") {
                static int nTintDraw = 0;
                static GLuint lastTintProg = 0;
                static float lastTintVal[4] = {0, 0, 0, 0};
                auto tu = (e.loc < 0) ? pr.uniforms.end() : pr.uniforms.find(e.loc);
                float f[4] = {0, 0, 0, 0};
                bool have = tu != pr.uniforms.end() && tu->second.bytes.size() >= 16;
                if (have) memcpy(f, tu->second.bytes.data(), 16);
                bool same = have && prog == lastTintProg &&
                            memcmp(f, lastTintVal, 16) == 0;
                if (!same && ++nTintDraw <= 2000) {
                    if (have) {
                        fprintf(stderr,
                                "[TGLMT] tintdraw#%d prog=%u off=%zu loc=%d val=%.4f %.4f %.4f "
                                "%.4f\n",
                                nTintDraw, prog, e.offset, e.loc, f[0], f[1], f[2], f[3]);
                    } else {
                        fprintf(stderr,
                                "[TGLMT] tintdraw#%d prog=%u off=%zu loc=%d unset\n", nTintDraw,
                                prog, e.offset, e.loc);
                    }
                    lastTintProg = prog;
                    memcpy(lastTintVal, f, 16);
                    fflush(stderr);
                }
            }
            if (e.loc < 0) continue;
            auto uit = pr.uniforms.find(e.loc);
            if (uit == pr.uniforms.end()) continue;
            // e.offset hiện là tuyệt đối gộp (vs [0,vsUB) + fs [align16, ...)).
            // Chuyển về stage-local: vs giữ nguyên, fs trừ base align16.
            size_t base = e.isVS ? 0 : ((pr.vsUBSize + 15) & ~((size_t)15));
            size_t local = (e.offset >= base) ? e.offset - base : e.offset;
            std::vector<uint8_t>* dst = e.isVS ? &vsb : &fsb;
            // Ma trận: GL gửi column-major CHẶT (mat3 = 36B) còn MSL float3x3
            // trong struct có 3 cột float3 stride 16 (= 48B) → phải nới cột,
            // nếu không copy thẳng thì cột 1/2 lệch 4/8 byte ⇒ ma trận rác.
            int mcols = 0, mrows = 0;
            if (!e.glslType.empty() && GlslMatrixDims(e.glslType, mcols, mrows)) {
                const size_t tight = (size_t)mcols * (size_t)mrows * sizeof(float);
                const size_t mslMat = MslMatrixSize(e.glslType);
                const size_t count = (e.arraySize > 0) ? (size_t)e.arraySize : 1;
                if (local + mslMat * count > dst->size()) {
                    // Staging tràn: uniform bị bỏ lặng trước đây — đếm + log có tên.
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: uniform " + e.name +
                                   " vuot staging buffer, bo qua (matrix)");
                    continue;
                }
                if (uit->second.bytes.size() < tight * count) continue;
                for (size_t i = 0; i < count; ++i)
                    PackGlslMatrixToMsl(e.glslType,
                                        uit->second.bytes.data() + i * tight,
                                        tight,
                                        dst->data() + local + i * mslMat,
                                        mslMat);
                continue;
            }
            size_t n = std::min(e.size, uit->second.bytes.size());
            if (local + n <= dst->size()) memcpy(dst->data() + local, uit->second.bytes.data(), n);
            else {
                // Staging tràn: uniform bị bỏ lặng trước đây — đếm + log có tên.
                ++c.appleStats.miscFail;
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawGL: uniform " + e.name +
                               " vuot staging buffer, bo qua");
            }
        }
        // Diag tint (A11): bytes THẬT đã pack vào fsb tại local của
        // ColorModulator + đường bind sẽ dùng (memcmp-hit hay upload mới).
        // Đối chiếu với hình chụp: staged=(1,1,1,1) mà màn hình vẫn tint ⇒
        // hỏng sau staging (bind/ring/overwrite); staged khác (1,1,1,1) ⇒
        // hỏng ở packing/offset. Cap riêng, dedupe theo (prog,bytes).
        if (dgPhase) {
            for (auto& e : pr.uniformLayout) {
                if (e.isVS || e.name != "ColorModulator" || e.loc < 0) continue;
                size_t base = (pr.vsUBSize + 15) & ~((size_t)15);
                size_t local = (e.offset >= base) ? e.offset - base : e.offset;
                if (local + 16 <= fsb.size()) {
                    // Dedupe THEO TỪNG prog (bản 1-entry trước kia bị đốt
                    // budget bởi prog xoay vòng, không tới prog hay dùng nhất).
                    static uint64_t nStageTint = 0;
                    static std::map<GLuint, std::array<float, 4>> seenStaged;
                    float sv[4];
                    memcpy(sv, fsb.data() + local, 16);
                    auto sit = seenStaged.find(prog);
                    bool firstSeen = sit == seenStaged.end();
                    bool sameStaged = !firstSeen && memcmp(sit->second.data(), sv, 16) == 0;
                    if (!sameStaged && ++nStageTint <= 2000) {
                        fprintf(stderr,
                                "[TGLMT] tintstage#%llu prog=%u off=%zu staged="
                                "%.4f %.4f %.4f %.4f fsSize=%zu\n",
                                (unsigned long long)nStageTint, prog, e.offset, sv[0], sv[1],
                                sv[2], sv[3], fsb.size());
                        fflush(stderr);
                        if (firstSeen && nStageTint <= 2000) {
                            // Dump struct FS của prog lần đầu: đối chiếu thứ tự
                            // member với offset reflection (layout phía GPU).
                            const std::string& fmsl = pr.fragmentMSL;
                            size_t sp = fmsl.find("struct TGLMTUniforms");
                            if (sp != std::string::npos) {
                                size_t se = fmsl.find("};", sp);
                                if (se != std::string::npos && se > sp && se - sp < 2048) {
                                    fprintf(stderr, "[TGLMT] tintstruct# prog=%u\n%.*s\n",
                                            prog, (int)(se + 2 - sp), fmsl.c_str() + sp);
                                    fflush(stderr);
                                }
                                // Diag Mac: dump cả chữ ký hàm FS (buffer index +
                                // thứ tự param) — nghi FS đọc buffer(16) nhưng
                                // converter đặt param khác/thiếu.
                                size_t fp = fmsl.find("fragment ", se);
                                if (fp == std::string::npos) fp = fmsl.find("fragment\n", se);
                                if (fp == std::string::npos) fp = se;
                                size_t fe = fmsl.find("\n", fp + 400);
                                if (fe == std::string::npos) fe = fmsl.size();
                                fprintf(stderr, "[TGLMT] tintfssig# prog=%u\n%.*s\n",
                                        prog, (int)(fe - fp), fmsl.c_str() + fp);
                                fflush(stderr);
                                // Thân FS (nơi tính fragColor) — soi phép toán kênh R.
                                size_t bp = fmsl.find("{", fp);
                                if (bp != std::string::npos) {
                                    size_t be = std::min(fmsl.size(), bp + 2200);
                                    fprintf(stderr, "[TGLMT] tintfsbody# prog=%u\n%.*s\n",
                                            prog, (int)(be - bp), fmsl.c_str() + bp);
                                    fflush(stderr);
                                }
                                // Thân VS (vertexColor có bị sửa ở VS không?).
                                {
                                    const std::string& vmsl = pr.vertexMSL;
                                    size_t vp2 = vmsl.find("vertex ");
                                    if (vp2 != std::string::npos) {
                                        size_t vb = vmsl.find("{", vp2);
                                        if (vb != std::string::npos) {
                                            size_t ve = std::min(vmsl.size(), vb + 2200);
                                            fprintf(stderr, "[TGLMT] tintvsbody# prog=%u\n%.*s\n",
                                                    prog, (int)(ve - vb), vmsl.c_str() + vb);
                                            fflush(stderr);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    seenStaged[prog] = {sv[0], sv[1], sv[2], sv[3]};
                }
                break;
            }
        }
        auto& uc = c.uniformCache;
        bool sameProg = uc.valid && uc.prog == prog;
        bool sameVS = sameProg && uc.vsBytes.size()==vsb.size() &&
                      memcmp(uc.vsBytes.data(), vsb.data(), vsb.size())==0 && uc.vsBuf;
        bool sameFS = sameProg && uc.fsBytes.size()==fsb.size() &&
                      memcmp(uc.fsBytes.data(), fsb.data(), fsb.size())==0 && uc.fsBuf;
        if (sameVS && sameFS) {
            vsUbuf = uc.vsBuf; vsUoff = uc.vsOff;
            fsUbuf = uc.fsBuf; fsUoff = uc.fsOff;
            c.NoteRingRef(vsUbuf.get());
            c.NoteRingRef(fsUbuf.get());
            c.appleStats.uniformReused++;
        } else {
            // Chỉ upload stage đã đổi (stage còn lại tái dùng nếu giống).
            if (sameVS) {
                vsUbuf = uc.vsBuf; vsUoff = uc.vsOff;
                c.NoteRingRef(vsUbuf.get());
                c.appleStats.uniformReused++;
            } else {
                metal::IBuffer* raw = nullptr;
                std::shared_ptr<metal::IBuffer> keep;
                size_t off = RingUpload(c, vsb.data(), vsb.size(), raw, keep);
                if (raw) {
                    // Ring hit: giữ shared_ptr ring slot để sống qua flush.
                    if (!keep) {
                        for (size_t i = 0; i < Context::kRingFrames; ++i)
                            if (c.ringBuf[i] && c.ringBuf[i].get() == raw) { keep = c.ringBuf[i]; break; }
                    }
                    vsUbuf = keep; vsUoff = off;
                    if (vsUbuf) { uc.vsBytes = vsb; uc.vsBuf = vsUbuf; uc.vsOff = off; }
                }
            }
            if (sameFS) {
                fsUbuf = uc.fsBuf; fsUoff = uc.fsOff;
                c.NoteRingRef(fsUbuf.get());
                c.appleStats.uniformReused++;
            } else {
                metal::IBuffer* raw = nullptr;
                std::shared_ptr<metal::IBuffer> keep;
                size_t off = RingUpload(c, fsb.data(), fsb.size(), raw, keep);
                if (raw) {
                    if (!keep) {
                        for (size_t i = 0; i < Context::kRingFrames; ++i)
                            if (c.ringBuf[i] && c.ringBuf[i].get() == raw) { keep = c.ringBuf[i]; break; }
                    }
                    fsUbuf = keep; fsUoff = off;
                    if (fsUbuf) { uc.fsBytes = fsb; uc.fsBuf = fsUbuf; uc.fsOff = off; }
                }
            }
            uc.prog = prog;
            uc.valid = (vsUbuf && fsUbuf);
            uc.stagedGen = pr.uniformGen; // draw sau khớp gen → nhánh genHit ở trên
            // Ring buffers sống theo Context; fallback newBuffer giữ qua pendingKeep
            // (RingUpload đã push pendingKeep cho fallback).
        }
        if (!vsUbuf || !fsUbuf) { c.appleStats.miscFail++; return false; }
        c.NoteRingRef(vsUbuf.get());
        c.NoteRingRef(fsUbuf.get());
        if (dgPhase) {
            int cl = cmLocalOf();
            if (cl >= 0 && fsb.size() >= (size_t)cl + 16) {
                float expv[4];
                memcpy(expv, fsb.data() + cl, 16);
                c.RecordRingBind(prog, fsUbuf.get(), fsUoff, expv);
                // Diag v3 (tint R-only lệch {2.0,0.41,0} trên máy, G/B≈1):
                // nếu GPU đọc CM tại fsUoff+(cl-4) thay vì fsUoff+cl thì hiệu
                // ứng đúng pattern quan sát (R=lũy thừa float liền trước trong
                // ring, G/B = CM.R/CM.G ≈1). Log float ngay trước vùng CM
                // trong ring THẬT sau upload + CM đọc lại từ ring, dedupe
                // theo (prog, prevf bits). Xuất hiện prevf ∈ {2.0,0.41,...}
                // ⇒ lệch -4 xác nhận; prevf toàn 0/1 ⇒ giả thuyết chết.
                // Lỗi bản fix4: guard `cl>=4` chặn hết vì prog105 cl=0
                // (tintprev=0 giả) — guard đúng: fsUoff+cl>=8 để đọc cửa sổ.
                if (fsUoff + (size_t)cl >= 8 && fsUbuf && fsUbuf->contents()) {
                    const uint8_t* wnd = (const uint8_t*)fsUbuf->contents() +
                                         (fsUoff + (size_t)cl - 8);
                    float win[10];
                    memcpy(win, wnd, sizeof(win)); // [-8,-4, CM0..3, +16,+20,+24,+28]
                    static uint64_t nPrev = 0;
                    static std::map<GLuint, std::set<uint32_t>> seenPrev;
                    uint32_t pb;
                    memcpy(&pb, &win[1], 4);
                    if (seenPrev[prog].insert(pb).second && ++nPrev <= 500) {
                        fprintf(stderr,
                                "[TGLMT] tintprev#%llu prog=%u fsOff=%zu cl=%d "
                                "win=(%.4f | %.4f %.4f %.4f %.4f | %.4f %.4f %.4f %.4f) "
                                "ringCM=(%.4f %.4f %.4f %.4f)\n",
                                (unsigned long long)nPrev, prog, fsUoff, cl,
                                win[0], win[1], win[2], win[3], win[4],
                                win[5], win[6], win[7], win[8],
                                win[2], win[3], win[4], win[5]);
                        fflush(stderr);
                    }
                }
            }
        }
        enc->setVertexBuffer(vsUbuf.get(), vsUoff, 16);
        enc->setFragmentBuffer(fsUbuf.get(), fsUoff, 16);
    }
uniformBound:;
    // UBO read-only (vanilla 1.17+/Sodium): bind PER-STAGE theo thứ tự khai báo
    // của stage đó (khớp [[buffer(17+bi)]] trong MSL: bi = index trong stage).
    // Block → (tên → bindingPoint từ glUniformBlockBinding) → GL buffer
    // (BindBufferBase/Range). Gộp thứ tự vs-trước bind chung cả 2 stage sẽ lệch
    // khi vs/fs khai báo khác nhau (post blur) → đọc nhầm buffer → treo GPU.
    // Block thiếu buffer → bind zero fallback (đúng hơn fault GPU).
    // zero-fallback buffer theo CỠ block thật (FallbackZeroBuf cache theo size
    // đã làm tròn): trước đây 1 buffer 256B dùng cho mọi block ⇒ block lớn hơn
    // đọc vượt MTLBuffer đã bind = validation fault. Cache giữ strong ref nên
    // shared_ptr tạm ở đây chết ngay sau set* vẫn an toàn.
    {
        Context::DiagPhase _dp(c.appleStats, &Context::AppleStats::nsUbo, dgPhase);
        auto bindZeroV = [&](int s, size_t needBytes = 256) {
            auto zb = FallbackZeroBuf(c, needBytes);
            if (!zb) return;
            enc->setVertexBuffer(zb.get(), 0, (uint32_t)s);
        };
        auto bindZeroF = [&](int s, size_t needBytes = 256) {
            auto zb = FallbackZeroBuf(c, needBytes);
            if (!zb) return;
            enc->setFragmentBuffer(zb.get(), 0, (uint32_t)s);
        };
        struct UboBind { metal::IBuffer* buf = nullptr; size_t off = 0; std::shared_ptr<metal::IBuffer> keep; };
        auto uploadBlock = [&](const std::string& nm) -> UboBind {
            UboBind r;
            GLuint point = 0;
            size_t need = 0, trueNeed = 0;
            for (auto& b : pr.uniformBlocks)
                if (b.name == nm) {
                    point = b.binding;
                    need = b.minSize;
                    trueNeed = b.trueSize ? b.trueSize : b.minSize;
                    break;
                }
            auto bit = c.uniformBindPoints.find(point);
            if (bit == c.uniformBindPoints.end() || !bit->second.buffer) {
                c.LogDebug(0, 0, 0, 0, "AppleDrawGL: UBO " + nm + " unbound, zero fallback");
                if (c.DiagOn()) {
                    // Point chưa từng glBindBufferBase → Globals không bao giờ
                    // được nạp → scenery sai ánh sáng. Dedupe (prog,name) cap 32.
                    static std::set<uint64_t> loggedMiss;
                    uint64_t key = ((uint64_t)prog << 32) ^
                                   std::hash<std::string>{}(nm);
                    if (loggedMiss.size() < 32 && loggedMiss.insert(key).second) {
                        fprintf(stderr, "[TGLMT] uboMissing#%zu prog@%u %s point=%u\n",
                                loggedMiss.size(), prog, nm.c_str(), point);
                        fflush(stderr);
                    }
                }
                return r;
            }
            auto t = c.buffers.find(bit->second.buffer);
            if (t == c.buffers.end() || !BufferBytes(t->second)) {
                if (c.DiagOn()) {
                    static std::set<uint64_t> loggedNodata;
                    uint64_t nk = ((uint64_t)prog << 32) ^ std::hash<std::string>{}(nm);
                    if (loggedNodata.size() < 32 && loggedNodata.insert(nk).second) {
                        fprintf(stderr,
                                "[TGLMT] uboNodata#%zu prog@%u %s point=%u buf=%u%s\n",
                                loggedNodata.size(), prog, nm.c_str(), point,
                                bit->second.buffer, (t == c.buffers.end()) ? " missing" : " empty");
                        fflush(stderr);
                    }
                }
                c.LogDebug(0, 0, 0, 0, "AppleDrawGL: UBO " + nm + " nodata, zero fallback");
                return r;
            }
            // Ghi nhận UBO source cho conditional-flush (SubData sau draw này mà
            // đụng buffer này thì phải split, còn không thì giữ batching).
            c.NoteBufferUsed(bit->second.buffer);
            size_t off = (size_t)bit->second.offset;
            const size_t bLen = BufferLen(t->second);
            if (off >= bLen) {
                c.LogDebug(0, 0, 0, 0, "AppleDrawGL: UBO " + nm + " offset vuot, zero fallback");
                return r;
            }
            size_t len = bit->second.size ? (size_t)bit->second.size
                                          : bLen - off;
            len = std::min(len, bLen - off);
            if (!len) return r;
            // Buffer thiếu hơn HẾT struct shader đọc (trueSize: misbound, vd
            // Globals đọc nhầm buffer SamplerInfo 16B trong khi struct 52B) →
            // đọc OOB hoặc rác điều khiển loop (MenuBlurRadius khổng lồ → treo
            // GPU → iOS ban submissions, đen + đứng hình). Zero fallback giữ GPU
            // sống (GL coi là undefined, blur thành sharp còn hơn fault).
            //
            // Nguong dung trueSize (KHONG phai minSize da lam tron 140→144):
            // app bind dung struct that (khong gom pad cuoi) → chi thieu chinh
            // pad std140. Zero-fallback luc do PHA SO MA NGHIA (ProjectionMatrix/
            // SpriteMatrix = 0 → gl_Position = 0 → draw degenerate → atlas bake +
            // terrain + GUI VO HINH). Thuong gap: SpriteAnimationInfo 140/144,
            // Fog 40/48, Globals 56/64, BlurConfig 12/16.
            if (need && len < trueNeed) {
                ++c.appleStats.uboSmall;
                static std::set<uint64_t> loggedSmall;
                uint64_t sk = ((uint64_t)prog << 32) ^ std::hash<std::string>{}(nm);
                if (loggedSmall.size() < 32 && loggedSmall.insert(sk).second) {
                    if (c.DiagOn()) {
                        fprintf(stderr,
                                "[TGLMT] uboSmall#%zu prog@%u %s have=%zu need=%zu true=%zu "
                                "point=%u buf=%u\n",
                                loggedSmall.size(), prog, nm.c_str(), len, need, trueNeed,
                                point, bit->second.buffer);
                        fflush(stderr);
                    }
                    char b[160];
                    snprintf(b, sizeof(b),
                             "AppleDrawGL: UBO %s small %zuB < need %zuB, zero fallback",
                             nm.c_str(), len, need);
                    c.LogDebug(0, 0, 0, 0, b);
                }
                return r;
            }
            if (need && len < need) {
                ++c.appleStats.uboPad;
                static std::set<uint64_t> loggedPad;
                uint64_t pk = ((uint64_t)prog << 32) ^ std::hash<std::string>{}(nm);
                if (c.DiagOn() && loggedPad.size() < 32 && loggedPad.insert(pk).second) {
                    fprintf(stderr,
                            "[TGLMT] uboPad#%zu prog@%u %s have=%zu need=%zu true=%zu "
                            "point=%u buf=%u pad-std140\n",
                            loggedPad.size(), prog, nm.c_str(), len, need, trueNeed, point,
                            bit->second.buffer);
                    fflush(stderr);
                }
            }
            // Pad 0 lên bội số 16 (std140 pad; A11 TBDR nghiêm OOB).
            // Ring upload trực tiếp từ shadow; padBuf chỉ alloc khi len lẻ 16.
            // Buffer đang mapped (map trả con trỏ GPU): shadow CHƯA phản ánh
            // bytes game vừa ghi → phải đọc từ gpu->contents(), không đọc shadow
            // (đọc shadow = ma trận cũ → entity méo/chớp).
            size_t padded = (len + 15) & ~((size_t)15);
            // Không bao giờ upload ngắn hơn minSize (shader đọc tới đó → OOB A11).
            if (need > padded) padded = (need + 15) & ~((size_t)15);
            // Nguồn UBO ghi qua SubData staged (shadow rỗng P1): xả staged ranges
            // của CHÍNH buffer này trước khi đọc. Flush tổng ở đầu draw không
            // phủ payload stage SAU khi encoder đã mở (MC ghi Fog của lớp
            // translucent ngay trước draw của lớp đó → đọc trúng GPU cũ toàn 0
            // → nước đen elip trên A11, ubodump prog124/buf52 src0=(0,0,0,0)).
            if (!t->second.mapped) c.FlushBufferStaging(bit->second.buffer);
            const uint8_t* srcPtr = nullptr;
            if (t->second.mapped && t->second.gpu) {
                const uint8_t* g = (const uint8_t*)t->second.gpu->contents();
                if (g) {
                    srcPtr = g + off;
                    ++c.appleStats.uboFromMap;
                }
            }
            if (!srcPtr) {
                const uint8_t* bp = BufferBytes(t->second);
                if (!bp || off >= bLen) return r;
                srcPtr = bp + off;
            }
            // Diag: dump 4 float đầu của nguồn UBO theo tên block (budget riêng
            // từng tên). Frame nước đen ↔ frame xanh: dòng nào src0 thành 0 là
            // thủ phạm (Fog/Globals bị upload sai), mọi dòng giống hệt nhau thì
            // lỗi nằm sau upload (plain-uniform genHit / thứ tự encoder).
    if (c.DiagOn()) {
        // Fog: budget tổng cũ cháy hết ở frame ~2601 (log fix13) nên không có
        // mẫu nào ở các frame dưới nước về sau — chuyển sang trần theo frame
        // (4 dòng/frame ≈ solid+translucent, VS/FS trùng lặp) suốt session.
        static int budgetFog = 100000000, budgetGlobals = 2500, budgetDyn = 600, budgetProj = 600;
                static int budgetChunk = 120000;
                int* budget = nullptr;
                if (nm == "Fog") budget = &budgetFog;
                else if (nm == "Globals") budget = &budgetGlobals;
                else if (nm == "DynamicTransforms") budget = &budgetDyn;
                else if (nm == "Projection") budget = &budgetProj;
                else if (nm == "ChunkSection") {
                    // Diag bắt flip (fix12): chỉ vài draw đầu mỗi frame để log
                    // không phình; origin đọc thêm dạng int ở fprintf dưới.
                    static thread_local uint64_t chunkFrame = UINT64_MAX;
                    static thread_local int chunkCnt = 0;
                    if (chunkFrame != c.frameSeq) { chunkFrame = c.frameSeq; chunkCnt = 0; }
                    if (chunkCnt < 4) { ++chunkCnt; budget = &budgetChunk; }
                }
                // Fog/Globals chỉ dump cho prog terrain (có ChunkSection):
                // prog GUI-text dùng emptyBuffer (fog=0/FLT_MAX theo thiết kế)
                // từng đốt hết budget ở menu trước khi vào world (log 09:47).
                if (budget && (nm == "Fog" || nm == "Globals")) {
                    bool terrain = false;
                    for (auto& b : pr.uniformBlocks)
                        if (b.name == "ChunkSection") { terrain = true; break; }
                    if (!terrain) budget = nullptr;
                }
                if (budget && nm == "Fog") {
                    static thread_local uint64_t fogFrame = UINT64_MAX;
                    static thread_local int fogCnt = 0;
                    if (fogFrame != c.frameSeq) { fogFrame = c.frameSeq; fogCnt = 0; }
                    if (fogCnt < 4) ++fogCnt; else budget = nullptr;
                }
                // fogchg (fix15): MỌI bind Fog của terrain prog — in khi giá trị
                // khác bind liền trước trong cùng frame (solid→translucent lệch
                // slice/giá trị) hoặc src0 toàn 0. Mẫu 4/frame ở trên chỉ bắt
                // draw đầu (solid) nên mù với bind translucent (log fix14:
                // 18,836 dòng toàn sky-fog của solid, 0 dòng translucent).
                if (nm == "Fog" && len >= 32) {
                    bool terrain = false;
                    for (auto& b : pr.uniformBlocks)
                        if (b.name == "ChunkSection") { terrain = true; break; }
                    if (terrain) {
                        static thread_local uint64_t chgFrame = UINT64_MAX;
                        static thread_local float chgLast[8] = {0};
                        static thread_local bool chgHave = false;
                        static int budgetChg = 4000;
                        float cur[8] = {0};
                        for (int i = 0; i < 8; ++i) memcpy(&cur[i], srcPtr + 4 * i, 4);
                        const bool sameFrame = (chgFrame == c.frameSeq);
                        const bool diff = chgHave && sameFrame &&
                                          memcmp(cur, chgLast, sizeof(cur)) != 0;
                        const bool zero = (cur[0] == 0.0f && cur[1] == 0.0f &&
                                           cur[2] == 0.0f && cur[3] == 0.0f);
                        if ((diff || zero) && budgetChg > 0) {
                            --budgetChg;
                            fprintf(stderr,
                                    "[TGLMT] fogchg# frame=%llu prog@%u buf=%u off=%zu "
                                    "src0=(%.4g,%.4g,%.4g,%.4g) src1=(%.4g,%.4g,%.4g,%.4g) zero=%d\n",
                                    (unsigned long long)c.frameSeq, prog,
                                    bit->second.buffer, off,
                                    (double)cur[0], (double)cur[1], (double)cur[2], (double)cur[3],
                                    (double)cur[4], (double)cur[5], (double)cur[6], (double)cur[7],
                                    zero ? 1 : 0);
                            fflush(stderr);
                        }
                        memcpy(chgLast, cur, sizeof(cur));
                        chgFrame = c.frameSeq;
                        chgHave = true;
                    }
                }
                // csbad (fix16): ChunkSection bind toàn 0 (mat4 + org) — dấu
                // hiệu slice fallback/zero làm geometry sụp về origin (nước
                // tàng hình mà mọi mẫu solid vẫn lành, log fix15).
                if (nm == "ChunkSection" && len >= 92) {
                    static int budgetCsBad = 2000;
                    float m0[16] = {0};
                    int32_t orgZ[3] = {0, 0, 0};
                    memcpy(m0, srcPtr, 64);
                    memcpy(orgZ, srcPtr + 80, 12);
                    bool allz = true;
                    for (int i = 0; i < 16; ++i)
                        if (m0[i] != 0.0f) { allz = false; break; }
                    if (allz && orgZ[0] == 0 && orgZ[1] == 0 && orgZ[2] == 0 &&
                        budgetCsBad > 0) {
                        --budgetCsBad;
                        fprintf(stderr,
                                "[TGLMT] csbad# frame=%llu prog@%u buf=%u off=%zu len=%zu mapped=%d\n",
                                (unsigned long long)c.frameSeq, prog,
                                bit->second.buffer, off, len,
                                t->second.mapped ? 1 : 0);
                        fflush(stderr);
                    }
                }
                // ubochg (fix19): Fog/Globals đổi 16B đầu so với bind trước
                // (kể cả khác frame) — video fix18: frame đen abrupt cả
                // footprint nước; fogchg chỉ bắt đổi TRONG frame, ubodump lấy
                // mẫu vài bind đầu/frame. Budget 2000 lần đổi.
                if (len >= 16 && (nm == "Fog" || nm == "Globals")) {
                    static std::map<std::pair<GLuint, std::string>,
                                    std::array<uint8_t, 16>>
                        lastUboChg;
                    static int budgetUboChg = 2000;
                    auto key = std::make_pair(prog, nm);
                    auto lit = lastUboChg.find(key);
                    if (lit != lastUboChg.end() &&
                        memcmp(lit->second.data(), srcPtr, 16) != 0 &&
                        budgetUboChg > 0) {
                        --budgetUboChg;
                        float o4[4], n4v[4];
                        memcpy(o4, lit->second.data(), 16);
                        memcpy(n4v, srcPtr, 16);
                        fprintf(stderr,
                                "[TGLMT] ubochg# frame=%llu prog@%u %s buf=%u off=%zu "
                                "(%g,%g,%g,%g)->(%g,%g,%g,%g)\n",
                                (unsigned long long)c.frameSeq, prog, nm.c_str(),
                                bit->second.buffer, off, o4[0], o4[1], o4[2],
                                o4[3], n4v[0], n4v[1], n4v[2], n4v[3]);
                        fflush(stderr);
                    }
                    memcpy(lastUboChg[key].data(), srcPtr, 16);
                }
                if (budget && *budget > 0) {
                    --*budget;
                    float f0 = 0, f1 = 0, f2 = 0, f3 = 0, f4 = 0, f5 = 0, f6 = 0, f7 = 0;
                    if (len >= 16) {
                        memcpy(&f0, srcPtr, 4); memcpy(&f1, srcPtr + 4, 4);
                        memcpy(&f2, srcPtr + 8, 4); memcpy(&f3, srcPtr + 12, 4);
                    }
                    if (len >= 32) {
                        memcpy(&f4, srcPtr + 16, 4); memcpy(&f5, srcPtr + 20, 4);
                        memcpy(&f6, srcPtr + 24, 4); memcpy(&f7, srcPtr + 28, 4);
                    }
                    // ChunkSection (1.21.11 std140): mat4@0, ChunkVisibility@64,
                    // TextureSize@72 (vec2 cách 8B sau float), ChunkPosition@80 (ivec3).
                    float chunkVis = 0, useRgssF = 0;
                    int32_t texSize0 = 0, texSize1 = 0;
                    if (len >= 80) {
                        memcpy(&chunkVis, srcPtr + 64, 4);
                        memcpy(&texSize0, srcPtr + 72, 4);
                        memcpy(&texSize1, srcPtr + 76, 4);
                    }
                    if (len >= 52) memcpy(&useRgssF, srcPtr + 48, 4);
                    int32_t useRgssI = 0;
                    memcpy(&useRgssI, &useRgssF, 4);
                    int32_t orgI[3] = {0, 0, 0}; // ChunkSection ChunkPosition @80 (ivec3)
                    if (len >= 92) {
                        memcpy(&orgI[0], srcPtr + 80, 4); memcpy(&orgI[1], srcPtr + 84, 4);
                        memcpy(&orgI[2], srcPtr + 88, 4);
                    }
                    fprintf(stderr,
                            "[TGLMT] ubodump# frame=%llu prog@%u %s buf=%u off=%zu len=%zu pad=%zu src0=(%.4g,%.4g,%.4g,%.4g) src1=(%.4g,%.4g,%.4g,%.4g) mapped=%d chunkVis=%.4g texSize=(%d,%d) useRgss=%d org=(%d,%d,%d)\n",
                            (unsigned long long)c.frameSeq, prog, nm.c_str(),
                            bit->second.buffer, off, len, padded, f0, f1, f2, f3,
                            f4, f5, f6, f7, t->second.mapped ? 1 : 0,
                            chunkVis, texSize0, texSize1, useRgssI,
                            orgI[0], orgI[1], orgI[2]);
                    fflush(stderr);
                }
            }
            // EXP23 (thí nghiệm phân biệt, chỉ khi DiagOn): bind THẲNG app
            // buffer, bỏ qua ring-copy + memo. Nếu chớp biến mất ở bản này
            // ⇒ đường ring upload/memo là thủ phạm; nếu còn nguyên ⇒ loại
            // trừ ring path, đào tiếp pipeline/FS. (Tác dụng phụ đã biết:
            // mất lớp bảo vệ write-after-encode của ring copy.)
            if (c.DiagOn() && t->second.gpu) {
                r.buf = t->second.gpu.get();
                r.off = off;
                r.keep = t->second.gpu;
                return r;
            }
            // R6: cache ring-upload trong frame, CHỈ buffer không mapped (mapped
            // giữ nguyên đường đọc gpu->contents ở trên — client ghi thẳng, gen
            // không đổi). Hit bắt buộc memcmp nguồn khớp bản sao đã lưu (mọi cỡ
            // <=4096; >4096 không lưu small nên luôn miss → upload lại) — không
            // còn nhánh "tin contentGen" cho block lớn/bind whole-buffer.
            // VS+FS trùng block cùng draw là hit chính ở đây.
            if (!t->second.mapped) {
                if (auto* h = UboRingMemoLookup(c, bit->second.buffer, off, len,
                                                 padded, t->second.contentGen)) {
                    if (h->small.size() == len &&
                        memcmp(h->small.data(), srcPtr, len) == 0) {
                        r.buf = h->raw; r.off = h->ringOff; r.keep = h->keep;
                        return r;
                    }
                    // Nguồn lệch dù gen khớp -> rơi xuống upload như cũ (Store
                    // ở dưới ghi đè entry cùng khoá).
                }
            }
            const void* upPtr = srcPtr;
            thread_local std::vector<uint8_t> padBuf; // scratch tái dùng (như vsb/fsb): tránh alloc mỗi UBO lẻ-pad
            size_t upLen = len;
            if (padded != len) {
                padBuf.assign(padded, 0);
                memcpy(padBuf.data(), srcPtr, len);
                upPtr = padBuf.data();
                upLen = padded;
            }
            metal::IBuffer* raw = nullptr;
            std::shared_ptr<metal::IBuffer> keep;
            size_t roff = RingUpload(c, upPtr, upLen, raw, keep);
            if (!raw) return r;
            const bool ringSourced = !keep; // ring-hit: RingUpload reset keepOut
            if (!keep) {
                for (size_t i = 0; i < Context::kRingFrames; ++i)
                    if (c.ringBuf[i] && c.ringBuf[i].get() == raw) { keep = c.ringBuf[i]; break; }
            }
            // R6: chỉ memo đường ring + buffer không mapped (xem lookup ở trên).
            // upLen == padded luôn đúng (padded==len -> upLen=len; ngược lại
            // upLen=padded) nên khoá padded là độ dài đã upload thật.
            if (ringSourced && keep && !t->second.mapped)
                UboRingMemoStore(c, bit->second.buffer, off, len, padded,
                                 t->second.contentGen, raw, roff, keep, srcPtr, len);
            // Giữ sống qua encode: ring slot sống theo Context, fallback đã
            // được RingUpload push vào pendingKeep (giữ tới khi commit).
            r.keep = keep;
            r.buf = raw; r.off = roff;
            return r;
        };
        // Tương thích ngược: program link trước khi có vsShaderBlocks/blocks
        // (link cũ) → mọi list rỗng → dùng merged order cho cả 2 stage.
        bool legacy = pr.vsBlocks.empty() && pr.fsBlocks.empty() &&
                      pr.vsShaderBlocks.empty() && pr.fsShaderBlocks.empty();
        if (legacy) {
            int slot = 17;
            for (auto& b : pr.uniformBlocks) {
                if (slot > 30) {
                    // Trước đây `break` bỏ CẢ các block sau: đổi continue + đếm/log
                    // (slot không tồn tại nên vẫn không bind được — chỉ chẩn đoán).
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: UBO legacy " + b.name +
                                   " slot>30 bo qua (khong bind duoc)");
                    continue;
                }
                auto ub = uploadBlock(b.name);
                if (!ub.buf) {
                    auto zb = FallbackZeroBuf(c, b.trueSize ? b.trueSize : b.minSize);
                    if (zb) {
                        enc->setVertexBuffer(zb.get(), 0, (uint32_t)slot);
                        enc->setFragmentBuffer(zb.get(), 0, (uint32_t)slot);
                    }
                } else {
                    c.NoteRingRef(ub.buf); // memo-hit có thể bind lại region cũ
                    enc->setVertexBuffer(ub.buf, ub.off, (uint32_t)slot);
                    enc->setFragmentBuffer(ub.buf, ub.off, (uint32_t)slot);
                }
                ++slot;
            }
        } else {
            // P4: bind theo slot THẬT từ converter (UBO + SSBO xen kẽ 17+k).
            // SSBO: buffer device trực tiếp (không ring copy), override binding
            // theo glShaderStorageBlockBinding nếu app đã gọi.
            auto ssboBindingOf = [&](const std::string& nm) -> GLuint {
                for (auto& s : pr.storageBlocks)
                    if (s.name == nm) return pr.EffectiveSsboBinding(nm, s.layoutBinding);
                return 0;
            };
            auto bindStorage = [&](const ProgramObject::StageBlockSlot& sb, bool isVS) {
                metal::IBuffer* b = nullptr;
                size_t off = 0;
                auto it = c.storageBindPoints.find(ssboBindingOf(sb.name));
                if (it != c.storageBindPoints.end() && it->second.buffer) {
                    auto bt = c.buffers.find(it->second.buffer);
                    if (bt != c.buffers.end() && bt->second.gpu) {
                        b = bt->second.gpu.get();
                        off = (size_t)it->second.offset;
                        StampBufferPoolGen(c, it->second.buffer, bt->second); // SSBO bind từ pool slot
                        c.NoteBufferUsed(it->second.buffer);
                        c.NoteComputeWriter(it->second.buffer); // shader có thể ghi
                    }
                }
                if (b) {
                    if (isVS) enc->setVertexBuffer(b, off, (uint32_t)sb.slot);
                    else enc->setFragmentBuffer(b, off, (uint32_t)sb.slot);
                } else {
                    const size_t zbNeed = BlockNeedBytes(pr, sb.name);
                    if (isVS) bindZeroV(sb.slot, zbNeed);
                    else bindZeroF(sb.slot, zbNeed);
                }
            };
            for (auto& sb : pr.vsShaderBlocks) {
                if (sb.slot < 0 || sb.slot > 30) {
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: block VS " + sb.name +
                                   " slot>30 bo qua (khong bind duoc)");
                    continue;
                }
                if (sb.isStorage) { bindStorage(sb, true); continue; }
                auto ub = uploadBlock(sb.name);
                if (ub.buf) { c.NoteRingRef(ub.buf); enc->setVertexBuffer(ub.buf, ub.off, (uint32_t)sb.slot); }
                else bindZeroV(sb.slot, BlockNeedBytes(pr, sb.name));
            }
            for (auto& sb : pr.fsShaderBlocks) {
                if (sb.slot < 0 || sb.slot > 30) {
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: block FS " + sb.name +
                                   " slot>30 bo qua (khong bind duoc)");
                    continue;
                }
                if (sb.isStorage) { bindStorage(sb, false); continue; }
                auto ub = uploadBlock(sb.name);
                if (ub.buf) { c.NoteRingRef(ub.buf); enc->setFragmentBuffer(ub.buf, ub.off, (uint32_t)sb.slot); }
                else bindZeroF(sb.slot, BlockNeedBytes(pr, sb.name));
            }
        }
    }
    // SPIRV-Cross internal buffers (program raw): draw index + buffer sizes.
    // Format theo MSL đường non-argument-buffer (adapter TGLMT đặt
    // argument_buffers=false, đối chiếu spirv_msl.cpp):
    //  - spvDrawIndex: `constant uint*` tại [[buffer(drawIndexBufferSlot)]], shader
    //    đọc `*ptr` ⇒ buffer 4 byte chứa draw ordinal (uint32) ở offset 0.
    //  - spvBufferSizeConstants: `constant uint*` tại [[buffer(bufferSizeBufferSlot)]],
    //    OpArrayLength emits (sizes[metalResourceIndex(var)] − offset)/stride ⇒
    //    mảng uint INDEXED THEO BUFFER SLOT của SSBO, giá trị = số byte còn lại
    //    của buffer đã bind kể từ binding offset (slot tối đa 31 ⇒ mảng 32).
    // internalBufferSlots của shader agent không bind trực tiếp tại đây: hai
    // buffer trên là toàn bộ internal buffer cần dữ liệu ghi bởi CPU ở đường
    // non-argument; loại internal khác (nếu có) cần phối hợp thêm.
    {
        auto bindInternal = [&](bool isVS) {
            const GLSLConvertResult* conv = ConvForStage(c, pr, isVS);
            if (!conv) return;
            if (conv->needsDrawIndex && conv->drawIndexBufferSlot >= 0) {
                uint32_t ord = drawOrd;
                metal::IBuffer* raw = nullptr;
                std::shared_ptr<metal::IBuffer> keep;
                size_t off = RingUpload(c, &ord, sizeof(ord), raw, keep);
                if (raw) { c.NoteRingRef(raw); // R3: ring bind phải restamp ở batch commit
                    if (isVS)
                        enc->setVertexBuffer(raw, off, (uint32_t)conv->drawIndexBufferSlot);
                    else
                        enc->setFragmentBuffer(raw, off, (uint32_t)conv->drawIndexBufferSlot);
                } else {
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: drawIndex buffer upload fail (slot=" +
                                   std::to_string(conv->drawIndexBufferSlot) + ")");
                }
            }
            if (conv->needsBufferSizes && conv->bufferSizeBufferSlot >= 0) {
                uint32_t sizes[32] = {};
                const auto& blocks = isVS ? pr.vsShaderBlocks : pr.fsShaderBlocks;
                for (auto& sb : blocks) {
                    if (!sb.isStorage || sb.slot < 0 || sb.slot > 31) continue;
                    GLuint binding = 0;
                    bool found = false;
                    for (auto& b : pr.storageBlocks)
                        if (b.name == sb.name) {
                            binding = pr.EffectiveSsboBinding(b.name, b.layoutBinding);
                            found = true;
                            break;
                        }
                    if (!found) continue;
                    auto it = c.storageBindPoints.find(binding);
                    if (it == c.storageBindPoints.end() || !it->second.buffer) continue;
                    auto bt = c.buffers.find(it->second.buffer);
                    if (bt == c.buffers.end() || !bt->second.gpu) continue;
                    size_t boff = (size_t)it->second.offset;
                    size_t blen = bt->second.gpu->length();
                    if (boff >= blen) continue;
                    size_t remain = blen - boff;
                    if (it->second.size > 0)
                        remain = std::min(remain, (size_t)it->second.size);
                    sizes[sb.slot] = (uint32_t)remain;
                }
                metal::IBuffer* raw = nullptr;
                std::shared_ptr<metal::IBuffer> keep;
                size_t off = RingUpload(c, sizes, sizeof(sizes), raw, keep);
                if (raw) { c.NoteRingRef(raw); // R3: như drawIndex ở trên
                    if (isVS)
                        enc->setVertexBuffer(raw, off, (uint32_t)conv->bufferSizeBufferSlot);
                    else
                        enc->setFragmentBuffer(raw, off, (uint32_t)conv->bufferSizeBufferSlot);
                } else {
                    ++c.appleStats.miscFail;
                    c.LogDebug(0, 0, 0, 0,
                               "AppleDrawGL: bufferSizes upload fail (slot=" +
                                   std::to_string(conv->bufferSizeBufferSlot) + ")");
                }
            }
        };
        bindInternal(true);
        bindInternal(false);
    }
    {
        Context::DiagPhase _dp(c.appleStats, &Context::AppleStats::nsSamp, dgPhase);
    // Sampler/texture theo glUniform1i unit → MSL slot k (fix bug bind theo unit):
    // FS samplers (theo thứ tự khai báo) → fragment texture(k)/sampler(k).
    // VS samplers → vertex texture(k)/sampler(k). Mặc định unit 0 đúng GL.
    // Thiếu texture/không khớp loại → bind fallback ĐEN (đúng GL incomplete =
    // (0,0,0,1)) thay vì bỏ trống argument gây GPU fault trên A11.
    // Cube (panorama samplerCube) bind được khi texture là CUBE thật.
    auto kindOk = [&](const std::string& name, GLenum target) {
        auto kit = pr.samplerKind.find(name);
        char kind = (kit == pr.samplerKind.end()) ? '2' : kit->second;
        // Array: cần object target TEXTURE_2D_ARRAY (target==0 = DSA bind chưa rõ).
        if (kind == 'A') return target == 0x8C1A || target == 0;
        // Cube: chỉ khi target là CUBE (GPU luôn là cube thật sau fix).
        if (kind == 'C') return target == 0x8513;
        // target==0: DSA bind (glBindTextureUnit) không ghi target → tin tưởng.
        // Chỉ chặn mismatch CHẮC CHẮN (cả hai đã biết mà khác nhau).
        if (target == 0) return true;
        switch (kind) {
            case 'B': case 'I': case 'U': return target == 0x8C2A; // TEXTURE_BUFFER (f/i/u)
            // P3: sampler1D → object target TEXTURE_1D (slot 0 chung 2D, storage 2D w×1).
            case '1': return target == 0x0DE0 || target == 0x0DE1;
            // P3: sampler3D → TEXTURE_3D (MTLTextureType3D).
            case '3': case 'x': case 'y': return target == 0x806F;
            default: return target == 0x0DE1;  // TEXTURE_2D (+shadow approx)
        }
    };
    // Feedback hazard: render vào texture đồng thời sample nó (TBDR fault).
    // Deferred full: split pass (flush encoder đang mở) thay vì chỉ log.
    // Apple Best Practices: 2 encoders cùng target có sampling-dependency ở giữa
    // thì KHÔNG merge được → phải split. Đếm hazardSplits để test chứng minh.
    bool feedbackHazard = false;
    auto hazardCheck = [&](GLuint texId) {
        if (drawColorTexId && texId == drawColorTexId) {
            feedbackHazard = true;
            static std::set<GLuint> warnedHz;
            if (warnedHz.size() < 16 && warnedHz.insert(prog).second) {
                ++c.appleStats.hazardWarn;
                char b[128];
                snprintf(b, sizeof(b), "AppleDrawGL: FEEDBACK prog@%u sample tex#%u dang render",
                         prog, texId);
                c.LogDebug(0, 0, 0, 0, b);
            }
        }
    };
    // Dedupe log sampler: cùng (prog,unit,tex) lặp mọi frame → 1 lần. Cap 48
    // để 1 issue (tex nop full) không nuốt issue khác (với cap 16 cũ).
    static std::set<uint64_t> sSampSeen;
    auto sampKey = [&](GLuint u, GLuint t) -> uint64_t {
        return ((uint64_t)prog << 40) | ((uint64_t)u << 20) | (uint64_t)t;
    };
    auto sampLogNew = [&](uint64_t k) {
        return sSampSeen.size() < 48 && sSampSeen.insert(k).second;
    };
    for (size_t k = 0; k < pr.vsSamplers.size(); ++k) {
        const std::string& name = pr.vsSamplers[k];
        auto uit = pr.samplerUnits.find(name);
        GLuint unit = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
        auto kit = pr.samplerKind.find(name);
        char kind = (kit == pr.samplerKind.end()) ? '2' : kit->second;
        // array: bind fallback ĐEN (kindOk=false) thay vì `continue` bỏ trống slot
        // → slot giữ texture CỦA DRAW TRƯỚC (stale) → sai texture/head đen.
        const TextureObject* txp = nullptr;
        metal::ITexture* gpu = nullptr;
        if (unit < 32) {
            GLuint texId = c.state.BoundTexture(unit, KindTarget(kind));
            auto tit = c.textures.find(texId);
            if (tit != c.textures.end() && tit->second.gpu &&
                kindOk(name, tit->second.target)) {
                txp = &tit->second;
                gpu = txp->gpu.get();
                c.StampTextureRead(tit->second, texId); // đang sample texture này (CB-gen)
                hazardCheck(texId);
                c.NoteTextureUsed(texId);
            } else if (tit != c.textures.end()) {
                if (c.DiagOn()) {
                    static int nDenyV = 0;
                    if (sampLogNew(sampKey(unit, texId))) {
                        fprintf(stderr,
                                "[TGLMT] sampdenyV#%d prog@%u vs=%s unit=%u tex#%u tgt=0x%x ifmt=0x%x gpu=%d\n",
                                ++nDenyV, prog, name.c_str(), unit, texId,
                                tit->second.target, tit->second.internalFormat,
                                (int)(tit->second.gpu != nullptr));
                        fflush(stderr);
                    }
                } else {
                    ++c.appleStats.diagSkipped;
                }
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawGL: VS sampler " + name + " thieu/khop, fallback den");
            }
        }
        std::shared_ptr<metal::ISamplerState> ss;
        std::shared_ptr<metal::ITexture> swzKeep; // view swizzle sống qua set
        if (!gpu) {
            gpu = FallbackForKind(c, kind).get();
            if (!gpu) continue; // backend nghẽn, bỏ qua trung thực
            static thread_local TextureObject dummyTex;
            ss = SamplerForUnit(c, 0, dummyTex, kind == 'S');
        } else {
            ss = SamplerForUnit(c, unit, *txp, kind == 'S');
            if (txp) { // EXT_texture_swizzle
                auto* s = SwzOrBase(*txp, swzKeep);
                if (s) gpu = s;
            }
        }
        enc->setVertexTexture(gpu, (uint32_t)k);
        if (ss) {
            auto sk = pr.samplerSlots.find(name);
            enc->setVertexSamplerState(ss.get(), (uint32_t)(sk == pr.samplerSlots.end() ? k : sk->second));
        }
    }
    for (size_t k = 0; k < pr.fsSamplers.size(); ++k) {
        const std::string& name = pr.fsSamplers[k];
        auto uit = pr.samplerUnits.find(name);
        GLuint unit = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
        auto kit = pr.samplerKind.find(name);
        char kind = (kit == pr.samplerKind.end()) ? '2' : kit->second;
        // array: bind fallback ĐEN (kindOk=false) thay vì `continue` bỏ trống slot
        // → slot giữ texture CỦA DRAW TRƯỚC (stale) → sai texture/head đen.
        const TextureObject* txp = nullptr;
        metal::ITexture* gpu = nullptr;
        if (unit < 32) {
            GLuint texId = c.state.BoundTexture(unit, KindTarget(kind));
            auto tit = c.textures.find(texId);
            // Fix #6: shadow-like — verify id + fingerprint shadow.png MỖI draw.
            // Fingerprint đọc shadow pixels (glTexSubImage ghi vào đây ngay) →
            // bắt cả bind-sai (unit trỏ texture khác) lẫn upload ghi đè nội
            // dung; lệch → shadowmis# + dump texring 96 call bind gần nhất.
            // R5: probe-only — diag thường (TGLMT_DIAG=1) không quét fingerprint
            // mỗi draw nữa; chỉ TGLMT_DIAG_PROBE=1 / TGLMT_FORCE_DIAG mới chạy.
            if (pr.shadowLike && c.DiagOn() && DiagProbeEnabled(c) &&
                tit != c.textures.end()) {
                struct Arm { GLuint id = 0; uint64_t fp = 0; };
                static std::map<GLuint, Arm> armed; // prog → (texId, fp) đã xác nhận
                static int nSig = 0, nMis = 0;
                auto fpOf = [](const TextureObject& t, double* avgRgb) -> uint64_t {
                    uint64_t fp = ((uint64_t)t.w << 32) | (uint64_t)t.h;
                    size_t npx = (size_t)t.w * (size_t)t.h;
                    size_t bpp = npx ? t.pixels.size() / npx : 0;
                    if (!npx || bpp < 4) { if (avgRgb) *avgRgb = -1.0; return fp; }
                    size_t stride = std::max<size_t>(1, npx / 1024);
                    uint64_t mix = 1469598103934665603ull; // FNV offset basis
                    uint32_t rgbSum = 0, cnt = 0;
                    for (size_t i = 0; i < npx; i += stride) {
                        const uint8_t* q = t.pixels.data() + i * bpp;
                        rgbSum += (uint32_t)q[0] + q[1] + q[2];
                        mix = (mix ^ ((uint64_t)q[0] << 16 | (uint64_t)q[1] << 8 | q[2])) *
                              1099511628211ull; // FNV prime
                        mix ^= (uint64_t)q[3] << 40;
                        ++cnt;
                    }
                    if (avgRgb) *avgRgb = cnt ? (double)rgbSum / (cnt * 3.0) : -1.0;
                    return fp ^ mix ^ ((uint64_t)cnt << 40);
                };
                double avgRgb = -1.0;
                uint64_t fp = fpOf(tit->second, &avgRgb);
                auto ait = armed.find(prog);
                if (ait == armed.end()) {
                    // Arm khi đúng chữ ký shadow.png (64×64, RGB≈0): tránh program
                    // khác cùng tag DT+Fog+Proj+1 sampler gây nhiễu.
                    bool sig = tit->second.w == 64 && tit->second.h == 64 &&
                               avgRgb >= 0.0 && avgRgb < 4.0;
                    if (sig) {
                        armed[prog] = Arm{texId, fp};
                        fprintf(stderr, "[TGLMT] shadowbind# prog@%u tex=%u fp=%llx\n",
                                prog, texId, (unsigned long long)fp);
                        fflush(stderr);
                    } else if (++nSig <= 4) {
                        fprintf(stderr,
                                "[TGLMT] shadowsig#%d prog@%u tex=%u %ux%u avgRgb=%.1f (khong phai shadow.png?)\n",
                                nSig, prog, texId, tit->second.w, tit->second.h, avgRgb);
                        fflush(stderr);
                        c.DumpTexBindRing("shadowsig");
                    }
                } else if (texId != ait->second.id || fp != ait->second.fp) {
                    if (nMis < 8) {
                        ++nMis;
                        fprintf(stderr,
                                "[TGLMT] shadowmis#%d prog@%u exp tex=%u fp=%llx -> got tex=%u fp=%llx %ux%u avgRgb=%.1f\n",
                                nMis, prog, ait->second.id, (unsigned long long)ait->second.fp,
                                texId, (unsigned long long)fp, tit->second.w, tit->second.h,
                                avgRgb);
                        fflush(stderr);
                        c.DumpTexBindRing("shadowmis");
                    }
                    ait->second = Arm{texId, fp}; // re-arm: mỗi lần đổi 1 dump
                }
            }
            if (tit != c.textures.end() && tit->second.gpu &&
                kindOk(name, tit->second.target)) {
                txp = &tit->second;
                gpu = txp->gpu.get();
                c.StampTextureRead(tit->second, texId); // đang sample texture này (CB-gen)
                hazardCheck(texId);
                c.NoteTextureUsed(texId);
                // Soi texture GUI: chỉ khi TGLMT_DIAG=1, và KHÔNG readback GPU
                // trong frame nóng (readback = sync stall ms). Dùng shadow pixels.
                // Cũ: w==256 && h∈{256,128} → atlas 512 (widgets/sprites) không
                // bao giờ lọt (guitex#=0 dù mất icon) → mở rộng ≥256×≥128.
                if (c.DiagOn() && txp->w >= 256 && txp->h >= 128) {
                    static std::set<GLuint> loggedGui;
                    if (loggedGui.size() < 16 && loggedGui.insert(texId).second) {
                        uint32_t mf = 0x2601, gf = 0x2601;
                        auto gp = [&](GLenum kk, uint32_t d) {
                            auto f2 = txp->params.find(kk);
                            return f2 == txp->params.end() ? d : (uint32_t)f2->second;
                        };
                        mf = gp(0x2801, mf); gf = gp(0x2800, gf);
                        std::string px0 = "none";
                        if (!txp->pixels.empty() && txp->pixels.size() >= 4) {
                            char pb[32];
                            snprintf(pb, sizeof(pb), "sh%02X%02X%02X%02X",
                                     txp->pixels[0], txp->pixels[1], txp->pixels[2],
                                     txp->pixels[3]);
                            px0 = pb;
                        }
                        // Deferred full: bỏ GPU readback trong draw (stall).
                        // Shadow là đủ cho chẩn đoán format/filter/state.
                        std::string gpx = "skip-rb";
                        auto sc = c.state.GetScissor();
                        ViewportState vpg = c.state.GetViewport(0);
                        const BlendState& bb = c.state.Blend()[0];
                        char b[512];
                        snprintf(b, sizeof(b),
                                 "[TGLMT] guitex prog@%u samp=%s unit=%u tex#%u %ux%u "
                                 "min=0x%x mag=0x%x ifmt=0x%x lv=%u px0=%s+%s "
                                 "blend=%d(%x->%x) depth=%d cull=%d scis=%d[%d,%d,%d,%d] "
                                 "vp=%.0f,%.0f,%.0f,%.0f",
                                 prog, name.c_str(), unit, texId, txp->w, txp->h, mf, gf,
                                 txp->internalFormat, txp->levels, px0.c_str(), gpx.c_str(),
                                 (int)c.state.IsEnabled(0x0BE2), bb.srcRGB, bb.dstRGB,
                                 (int)c.state.IsEnabled(0x0B71),
                                 (int)c.state.IsEnabled(0x0B44),
                                 (int)c.state.IsEnabled(0x0C11), sc.x, sc.y, sc.w, sc.h,
                                 vpg.x, vpg.y, vpg.w, vpg.h);
                        fprintf(stderr, "%s\n", b);
                        fflush(stderr);
                    }
                } else if (!c.DiagOn() && txp->w >= 256) {
                    ++c.appleStats.diagSkipped;
                }
            } else if (tit != c.textures.end()) {
                // kindOk từ chối hoặc thiếu GPU: sample đen → quad trong suốt →
                // discard. Chỉ log khi DIAG để giữ throughput.
                if (c.DiagOn()) {
                    static int nDeny = 0;
                    if (sampLogNew(sampKey(unit, texId))) {
                        fprintf(stderr,
                                "[TGLMT] sampdeny#%d prog@%u fs=%s unit=%u tex#%u %ux%u "
                                "tgt=0x%x ifmt=0x%x gpu=%d\n",
                                ++nDeny, prog, name.c_str(), unit, texId, tit->second.w,
                                tit->second.h, tit->second.target,
                                tit->second.internalFormat,
                                (int)(tit->second.gpu != nullptr));
                        fflush(stderr);
                    }
                } else {
                    ++c.appleStats.diagSkipped;
                }
                c.LogDebug(0, 0, 0, 0,
                           "AppleDrawGL: FS sampler " + name + " thieu/khop, fallback den");
            } else {
                // texId 0/unknown: sampler không bind gì (GL incomplete = đen).
                if (c.DiagOn()) {
                    static int nMiss = 0;
                    if (sampLogNew(sampKey(unit, texId))) {
                        fprintf(stderr, "[TGLMT] sampmiss#%d prog@%u fs=%s unit=%u tex#%u\n",
                                ++nMiss, prog, name.c_str(), unit, texId);
                        fflush(stderr);
                    }
                } else {
                    ++c.appleStats.diagSkipped;
                }
            }
        }
        std::shared_ptr<metal::ISamplerState> ss;
        std::shared_ptr<metal::ITexture> swzKeep; // view swizzle sống qua set
        if (!gpu) {
            gpu = FallbackForKind(c, kind).get();
            if (!gpu) continue; // backend nghẽn, bỏ qua trung thực
            static thread_local TextureObject dummyTex;
            ss = SamplerForUnit(c, 0, dummyTex, kind == 'S');
        } else {
            ss = SamplerForUnit(c, unit, *txp, kind == 'S');
            if (txp) { // EXT_texture_swizzle
                auto* s = SwzOrBase(*txp, swzKeep);
                if (s) gpu = s;
            }
        }
        enc->setFragmentTexture(gpu, (uint32_t)k);
        if (ss) {
            auto sk = pr.samplerSlots.find(name);
            enc->setFragmentSamplerState(ss.get(), (uint32_t)(sk == pr.samplerSlots.end() ? k : sk->second));
        }
    }
    // P6g image: bind texture từ imageBindPoints[unit] vào texture(slot).
    // Vertex images → setVertexTexture; fragment → setFragmentTexture.
    // Image KHÔNG cần sampler state. Unbound → fallback đen.
    for (auto& isl : pr.vsImages) {
        metal::ITexture* gpu = nullptr;
        auto bit = c.imageBindPoints.find((GLuint)isl.binding);
        if (bit != c.imageBindPoints.end() && bit->second.texture) {
            auto tit = c.textures.find(bit->second.texture);
            if (tit != c.textures.end() && tit->second.gpu) {
                gpu = tit->second.gpu.get();
                c.StampTextureRead(tit->second, bit->second.texture); // image load/store chạm texture này
                c.NoteTextureUsed(bit->second.texture);
            }
        }
        if (!gpu) gpu = FallbackBlackTex(c).get();
        if (gpu) enc->setVertexTexture(gpu, (uint32_t)isl.slot);
    }
    for (auto& isl : pr.fsImages) {
        metal::ITexture* gpu = nullptr;
        auto bit = c.imageBindPoints.find((GLuint)isl.binding);
        if (bit != c.imageBindPoints.end() && bit->second.texture) {
            auto tit = c.textures.find(bit->second.texture);
            if (tit != c.textures.end() && tit->second.gpu) {
                gpu = tit->second.gpu.get();
                c.StampTextureRead(tit->second, bit->second.texture); // image load/store chạm texture này
                c.NoteTextureUsed(bit->second.texture);
            }
        }
        if (!gpu) gpu = FallbackBlackTex(c).get();
        if (gpu) enc->setFragmentTexture(gpu, (uint32_t)isl.slot);
    }
    // P9 atomic counters: bind atomicBindPoints[binding] → buffer(slot) + offset.
    // Vertex images → setVertexBuffer; fragment → setFragmentBuffer (đều có offset).
    auto bindAtomic = [&](const ProgramObject::AtomicSlot& as, bool isVS) {
        metal::IBuffer* b = nullptr;
        size_t off = (size_t)as.offset;
        auto it = c.atomicBindPoints.find((GLuint)as.binding);
        if (it != c.atomicBindPoints.end() && it->second.buffer) {
            auto bit = c.buffers.find(it->second.buffer);
            if (bit != c.buffers.end() && bit->second.gpu) {
                b = bit->second.gpu.get();
                StampBufferPoolGen(c, it->second.buffer, bit->second); // atomic bind từ pool slot
                c.NoteBufferUsed(it->second.buffer);
            }
        }
        if (!b) {
            // Unbound → zero fallback đúng cỡ counter tại offset này (giống SSBO/UBO).
            auto zb = FallbackZeroBuf(c, (size_t)as.offset + 4);
            if (zb) b = zb.get();
            off = 0;
        }
        if (!b) return;
        if (isVS) enc->setVertexBuffer(b, off, (uint32_t)as.slot);
        else enc->setFragmentBuffer(b, off, (uint32_t)as.slot);
    };
    for (auto& as : pr.vsAtomics) bindAtomic(as, true);
    for (auto& as : pr.fsAtomics) bindAtomic(as, false);
    // Tương thích ngược: program cũ không có sampler list (link trước fix) → bind legacy theo unit
    if (pr.fsSamplers.empty() && pr.vsSamplers.empty()) {
        for (GLuint unit = 0; unit < 32; ++unit) {
            GLuint texId = c.state.BoundTexture(unit);
            if (!texId) continue;
            auto tit = c.textures.find(texId);
            if (tit == c.textures.end() || !tit->second.gpu) continue;
            c.StampTextureRead(tit->second, texId); // đang sample texture này (CB-gen)
            c.NoteTextureUsed(texId);
            std::shared_ptr<metal::ITexture> swzKeep; // EXT_texture_swizzle
            auto* s = SwzOrBase(tit->second, swzKeep);
            enc->setFragmentTexture(s ? s : tit->second.gpu.get(), unit);
            auto ss = SamplerForUnit(c, unit, tit->second);
            if (ss) enc->setFragmentSamplerState(ss.get(), unit);
        }
    }
    } // nsSamp
    // Index buffer. Metal drawIndexed KHÔNG có baseVertex → emulate bằng cách cộng
    // baseVertex vào từng giá trị index (đúng GL). baseVertex âm làm index âm → lỗi.
    // Deferred full: fast-path EBO GPU giữ nguyên (0 copy); còn lại ring-upload.
    std::shared_ptr<metal::IBuffer> ibKeep;
    metal::IBuffer* ibRaw = nullptr;
    size_t ioff = 0;
    std::shared_ptr<metal::IBuffer> ibOwned; // giữ fallback newBuffer sống đến flush
    metal::IndexType ity = metal::IndexType::UInt32;
    auto ibGet = [&]() -> metal::IBuffer* { return ibRaw ? ibRaw : ibOwned.get(); };
    if (indexed) {
        Context::DiagPhase _dp(c.appleStats, &Context::AppleStats::nsIdx, dgPhase);
        // Gap dAtt/dEnc trên máy (frame 6000: ~4600 draws rơi mà mọi counter =0)
        // chính là các nhánh return false không đếm ở đây → giờ đếm miscFail.
        if (indexType != 0x1403 && indexType != 0x1405) { c.appleStats.miscFail++; return false; }
        ity = (indexType == 0x1403) ? metal::IndexType::UInt16 : metal::IndexType::UInt32;
        size_t elem = (indexType == 0x1403) ? 2 : 4;
        auto bit = c.buffers.find(eboId);
        const uint8_t* srcBytes = nullptr;
        const uint8_t* bBytes = (bit != c.buffers.end()) ? BufferBytes(bit->second) : nullptr;
        if (bBytes && indexByteOff + (size_t)count * elem <= BufferLen(bit->second)) {
            srcBytes = bBytes + indexByteOff; // shadow hoặc GPU memory chung (P1)
        } else if (indexData && eboId == 0) {
            srcBytes = (const uint8_t*)indexData; // client pointer
        }
        if (eboId) c.NoteBufferUsed(eboId);
        if (baseVertex == 0) {
            if (bit != c.buffers.end() && bit->second.gpu && srcBytes &&
                indexByteOff + (size_t)count * elem <= bit->second.gpu->length()) {
                ibOwned = bit->second.gpu; // fast path: dùng thẳng EBO GPU
                StampBufferPoolGen(c, eboId, bit->second); // index bind cũng đọc từ pool slot
                ibRaw = ibOwned.get();
                ioff = indexByteOff;
            } else if (srcBytes) {
                // R3: cùng memo ring-upload như nhánh baseVertex!=0, CHỈ khi có
                // EBO (contentGen hợp lệ để invalidate). Client-pointer
                // (eboId==0) KHÔNG memo: không có gen — cùng lý do IdxRewrite
                // bỏ qua client pointer (app có thể sửa mảng client giữa 2 draw
                // cùng frame mà không dấu hiệu nào để phát hiện).
                const uint64_t gen0 = (eboId && bit != c.buffers.end())
                                          ? bit->second.contentGen : 0;
                bool memoHit = false;
                if (eboId && bit != c.buffers.end()) {
                    if (auto* h = IdxRingMemoLookup(c, eboId, indexByteOff, count, 0,
                                                    elem, gen0)) {
                        ibRaw = h->raw; ibOwned = h->keep; ioff = h->ringOff;
                        memoHit = true;
                    }
                }
                if (!memoHit) {
                    size_t roff = RingUpload(c, srcBytes, (size_t)count * elem, ibRaw, ibKeep);
                    if (ibKeep) { /*fallback đã push pendingKeep*/ }
                    else if (ibRaw) {
                        for (size_t i = 0; i < Context::kRingFrames; ++i)
                            if (c.ringBuf[i] && c.ringBuf[i].get() == ibRaw) { ibOwned = c.ringBuf[i]; break; }
                    } else {
                        ibOwned = ibKeep;
                    }
                    ioff = roff;
                    if (eboId && ibRaw && !ibKeep && ibOwned)
                        IdxRingMemoStore(c, eboId, indexByteOff, count, 0, elem, gen0,
                                         ibRaw, roff, ibOwned);
                }
                if (!ibGet()) { c.appleStats.miscFail++; return false; }
            } else {
                // Không EBO/không client index hợp lệ (app thiếu index buffer).
                c.errors.Record(0x0502); // INVALID_OPERATION
                c.appleStats.miscFail++;
                return false;
            }
        } else {
            if (!srcBytes) {
                c.errors.Record(0x0502); // thiếu index buffer — INVALID_OPERATION
                c.appleStats.miscFail++; return false;
            }
            // p6: cache theo (ebo, off, count, bv, contentGen) → hit = bỏ hẳn
            // vòng decode/encode từng byte; miss = viết vào thread-local scratch
            // (hết malloc mỗi call) rồi copy vào cache.
            const uint64_t gen = bit != c.buffers.end() ? bit->second.contentGen : 0;
            const uint8_t* rw = nullptr;
            static thread_local std::vector<uint8_t> scratch;
            // Sức chứa đỉnh thật (min trên mọi attrib, như IDXRANGE): baseVertex
            // + index U16 vượt 64k là HỢP LỆ trong GL (đúng mục đích baseVertex).
            // Bản cũ drop mọi nv > type-max → Sodium mất chunk oan (log 0x0502).
            // Giờ chỉ drop khi âm hoặc vượt VBO (tránh fault Metal); vượt
            // type-max thì widen rewrite lên U32 (tránh truncate 16-bit).
            size_t capVerts = SIZE_MAX;
            for (uint32_t ai2 = 0; ai2 < casN; ++ai2) {
                const metal::CustomAttrib& ca = cas[ai2];
                if (ca.bufferIndex >= 16 || !(bindMask & (1u << ca.bufferIndex))) continue;
                if (ca.divisor > 0 || !ca.stride) continue;
                auto bbit = c.buffers.find(bindMap[ca.bufferIndex].id);
                if (bbit == c.buffers.end() || !bbit->second.gpu) continue;
                size_t gpuLen = bbit->second.gpu->length();
                size_t base2 = bindMap[ca.bufferIndex].off;
                size_t elemBytes = (size_t)ca.size * GLTypeSize(ca.type);
                if (gpuLen > base2 + ca.offset + elemBytes)
                    capVerts = std::min(capVerts, (gpuLen - base2 - ca.offset - elemBytes) / ca.stride + 1);
                else
                    capVerts = 0;
            }
            size_t typeMax = (elem == 2) ? 0xFFFFu : 0xFFFFFFFFu;
            size_t finalElem = elem;
            int64_t maxNv = 0;
            // Cache-hit (không widen) TRƯỚC prescan: gen khóa nội dung nên
            // kiểm chứng âm/widen lúc store vẫn đúng; chỉ capVerts (phụ
            // thuộc VAO hiện tại) phải đối chiếu lại bằng maxNv đã lưu.
            // Trước đây prescan quét toàn bộ index MỖI draw kể cả khi hit.
            IdxRewriteEnt* hit = eboId ? IdxRewriteLookup(eboId, indexByteOff, count,
                                                          baseVertex, elem, gen)
                                       : nullptr;
            if (hit) {
                if (capVerts != SIZE_MAX && (uint64_t)hit->maxNv >= (uint64_t)capVerts) {
                    c.errors.Record(0x0502); // vượt VBO thật → Metal fault nếu encode
                    c.appleStats.miscFail++;
                    return false;
                }
                rw = hit->bytes.data();
            } else {
                // Pre-scan: quyết định widen/tràn (chỉ khi miss/sẽ widen).
                for (GLsizei k = 0; k < count; ++k) {
                    int64_t v = (elem == 2) ? (int64_t)(srcBytes[2 * k] | (srcBytes[2 * k + 1] << 8))
                                            : (int64_t)(srcBytes[4 * k] | (srcBytes[4 * k + 1] << 8) |
                                                       (srcBytes[4 * k + 2] << 16) | (srcBytes[4 * k + 3] << 24));
                    int64_t nv = v + (int64_t)baseVertex;
                    if (nv < 0) {
                        c.errors.Record(0x0502); // index âm sau cộng baseVertex
                        c.appleStats.miscFail++;
                        return false;
                    }
                    if (nv > maxNv) maxNv = nv;
                }
                if (capVerts != SIZE_MAX && (uint64_t)maxNv >= (uint64_t)capVerts) {
                    c.errors.Record(0x0502); // vượt VBO thật → Metal fault nếu encode
                    c.appleStats.miscFail++;
                    return false;
                }
                if ((uint64_t)maxNv > (uint64_t)typeMax) finalElem = 4; // widen U32
                hit = eboId ? IdxRewriteLookup(eboId, indexByteOff, count,
                                               baseVertex, finalElem, gen)
                            : nullptr;
            }
            if (hit && rw) {
                // Nhánh hit-trước-prescan đã gán rw ở trên.
            } else if (hit) {
                rw = hit->bytes.data();
            } else {
                scratch.resize((size_t)count * finalElem);
                for (GLsizei k = 0; k < count; ++k) {
                    int64_t v = (elem == 2) ? (int64_t)(srcBytes[2 * k] | (srcBytes[2 * k + 1] << 8))
                                            : (int64_t)(srcBytes[4 * k] | (srcBytes[4 * k + 1] << 8) |
                                                       (srcBytes[4 * k + 2] << 16) | (srcBytes[4 * k + 3] << 24));
                    int64_t nv = v + (int64_t)baseVertex;
                    if (finalElem == 2) {
                        scratch[2 * k] = (uint8_t)nv;
                        scratch[2 * k + 1] = (uint8_t)(nv >> 8);
                    } else {
                        scratch[4 * k] = (uint8_t)nv;
                        scratch[4 * k + 1] = (uint8_t)(nv >> 8);
                        scratch[4 * k + 2] = (uint8_t)(nv >> 16);
                        scratch[4 * k + 3] = (uint8_t)(nv >> 24);
                    }
                }
                if (eboId) IdxRewriteStore(eboId, indexByteOff, count, baseVertex,
                                           finalElem, gen, scratch, maxNv);
                rw = scratch.data();
            }
            if (finalElem == 4 && elem == 2) ity = metal::IndexType::UInt32; // widen
            // R3: memo ring-upload trong frame, chỉ đường EBO (gen hợp lệ;
            // client-pointer không memo — xem nhánh baseVertex==0). Điểm này
            // nằm SAU mọi validation capVerts/âm/widen ở trên nên hit không bỏ
            // qua kiểm tra nào; miss đi RingUpload như cũ rồi mới store.
            bool memoHit = false;
            if (eboId) {
                if (auto* h = IdxRingMemoLookup(c, eboId, indexByteOff, count,
                                                baseVertex, finalElem, gen)) {
                    ibRaw = h->raw; ibOwned = h->keep; ioff = h->ringOff;
                    memoHit = true;
                }
            }
            if (!memoHit) {
                metal::IBuffer* raw = nullptr;
                size_t roff = RingUpload(c, rw, (size_t)count * finalElem, raw, ibKeep);
                if (raw && !ibKeep) {
                    for (size_t i = 0; i < Context::kRingFrames; ++i)
                        if (c.ringBuf[i] && c.ringBuf[i].get() == raw) { ibOwned = c.ringBuf[i]; break; }
                } else if (ibKeep) {
                    ibOwned.reset();
                }
                ibRaw = raw;
                ioff = roff;
                if (eboId && raw && !ibKeep && ibOwned)
                    IdxRingMemoStore(c, eboId, indexByteOff, count, baseVertex,
                                     finalElem, gen, raw, roff, ibOwned);
            }
            if (!ibGet() && !ibKeep) { c.appleStats.miscFail++; return false; }
        }
        if (!ibGet() && !ibKeep) { c.appleStats.miscFail++; return false; }
        // Validator index max: quét tối đa 4k index đầu, chỉ khi prog chưa warn
        // (sau khi warn thì bỏ qua để giữ throughput — steady-state 0 scan).
        // Test D (count=3) vẫn warn lần đầu. Release vẫn an toàn vì fault đã
        // chặn bằng fallback + zero-buf, validator chỉ để chẩn đoán.
        if (srcBytes) {
            static std::set<GLuint> warnedIdx;
            if (warnedIdx.size() < 16 && warnedIdx.find(prog) == warnedIdx.end()) {
            uint64_t mx = 0;
            GLsizei scan = count > 4096 ? 4096 : count;
            for (GLsizei k = 0; k < scan; ++k)
                mx = std::max(mx, (elem == 2)
                                        ? (uint64_t)(srcBytes[2 * k] | (srcBytes[2 * k + 1] << 8))
                                        : (uint64_t)(srcBytes[4 * k] | (srcBytes[4 * k + 1] << 8) |
                                                     (srcBytes[4 * k + 2] << 16) |
                                                     (srcBytes[4 * k + 3] << 24)));
            int64_t want = (int64_t)mx + (int64_t)baseVertex;
            if (want >= 0) {
                for (uint32_t ai2 = 0; ai2 < casN; ++ai2) {
                    const metal::CustomAttrib& ca = cas[ai2];
                    if (ca.bufferIndex >= 16 || !(bindMask & (1u << ca.bufferIndex))) continue;
                    if (!ca.stride) continue;
                    auto bbit = c.buffers.find(bindMap[ca.bufferIndex].id);
                    if (bbit == c.buffers.end() || !bbit->second.gpu) continue;
                    size_t base2 = bindMap[ca.bufferIndex].off;
                    size_t gpuLen = bbit->second.gpu->length();
                    size_t elemBytes = (size_t)ca.size * GLTypeSize(ca.type);
                    size_t cap = 0;
                    if (ca.divisor > 0) {
                        cap = gpuLen; // per-instance: fetch nhỏ, bỏ qua
                    } else if (gpuLen > base2 + ca.offset + elemBytes) {
                        cap = (gpuLen - base2 - ca.offset - elemBytes) / ca.stride + 1;
                    }
                    if (!ca.divisor && (uint64_t)want >= cap && warnedIdx.size() < 16 &&
                        warnedIdx.insert(prog).second) {
                        ++c.appleStats.rangeWarn;
                        char b[192];
                        snprintf(b, sizeof(b),
                                 "AppleDrawGL: IDXRANGE prog@%u maxIdx=%llu cap=%zu (count=%d)",
                                 prog, (unsigned long long)want, cap, count);
                        c.LogDebug(0, 0, 0, 0, b);
                        break;
                    }
                }
            }
            }
        }
    }
    // IR deferred: ring buffers sống theo Context (3 frames); fallback newBuffer
    // giữ qua pendingKeep (RingUpload đã push). Giữ thêm ibOwned ring slot.
    std::shared_ptr<metal::IBuffer> ibHold = ibOwned ? ibOwned : ibKeep;
    if (indexed && ibHold) {
        // Ring slot: giữ shared_ptr để sống qua commit async.
        // Fallback: đã trong pendingKeep, giữ thêm ở đây cho chắc.
        bool isRing = false;
        for (size_t i = 0; i < Context::kRingFrames; ++i)
            if (c.ringBuf[i] && ibHold == c.ringBuf[i]) { isRing = true; break; }
        if (!isRing) c.pendingKeep.push_back(ibHold);
        if (ibRaw) c.NoteRingRef(ibRaw); // index cache-hit bind lại ring cũ
    }
    // Occlusion ANY_SAMPLES: nếu có query active, bật Metal visibility result
    // mode trên encoder (buffer đã đính ở render pass descriptor qua attachVis).
    // Tắt lại ngay sau draw để draw khác trong cùng encoder không ghi vào slot.
    bool occOn = (c.occlActiveQ != 0 && c.device && !c.device->isNull());
    if (occOn) enc->setVisibilityResult(c.device->visibilityBuffer(), c.occlSlot, true);
    // Diag tint: đọc lại ring CM NGAY TRƯỚC draw encode (sau mọi bind của
    // draw này) — phân định ghi-đè-trong-frame vs FS đọc khác buffer.
    if (dgPhase) {
        static int nDrawCM = 0;
        int cl2 = -1;
        for (auto& e : pr.uniformLayout) {
            if (e.isVS || e.name != "ColorModulator" || e.loc < 0) continue;
            size_t base2 = (pr.vsUBSize + 15) & ~((size_t)15);
            cl2 = (int)((e.offset >= base2) ? e.offset - base2 : e.offset);
            break;
        }
        if (cl2 >= 0 && ++nDrawCM <= 60) {
            metal::IBuffer* bf = fsUbuf ? fsUbuf.get() : c.uniformCache.fsBuf.get();
            size_t of2 = fsUbuf ? fsUoff : c.uniformCache.fsOff;
            float nowv[4] = {0, 0, 0, 0};
            bool have = false;
            if (bf && bf->contents()) {
                memcpy(nowv, (const uint8_t*)bf->contents() + of2 + (size_t)cl2, 16);
                have = true;
            }
            fprintf(stderr,
                    "[TGLMT] tintdrawcm#%d prog=%u fbo=%u fsOff=%zu genhit=%d "
                    "ringCMNow=(%.4f %.4f %.4f %.4f)%s\n",
                    nDrawCM, prog, c.state.BoundDrawFBO(), of2,
                    fsUbuf ? 0 : 1, nowv[0], nowv[1], nowv[2], nowv[3],
                    have ? "" : " (nobuf)");
            fflush(stderr);
            // Pipeline/blend/format thật tại draw này (so với dump state GL).
            {
                const metal::AttachmentBlend& ab = opts.blends[0];
                uint64_t ph = c.pendingPipeline ? c.pendingPipeline->nativeHandle() : 0;
                fprintf(stderr,
                        "[TGLMT] tintpipe#%d prog=%u fbo=%u pipeH=0x%llx blendEn=%d "
                        "mask=%u srcRGB=%u dstRGB=%u srcA=%u dstA=%u rgbOp=0x%x aOp=0x%x "
                        "tgtFmt=%d\n",
                        nDrawCM, prog, c.state.BoundDrawFBO(),
                        (unsigned long long)ph, ab.enabled ? 1 : 0, ab.writeMask,
                        ab.srcRGB, ab.dstRGB, ab.srcAlpha, ab.dstAlpha, ab.rgbOp,
                        ab.alphaOp,
                        target ? (int)target->pixelFormat() : -1);
                fflush(stderr);
            }
        }
    }
    if (baseInstance != 0) {
        if (indexed) enc->drawIndexedBaseInstance(prim, (uint32_t)count, ity,
                                                  ibGet() ? ibGet() : ibHold.get(), ioff,
                                                  (uint32_t)inst, baseInstance);
        else enc->drawPrimitivesBaseInstance(prim, (uint32_t)first, (uint32_t)count,
                                             (uint32_t)inst, baseInstance);
    } else if (indexed) enc->drawIndexed(prim, (uint32_t)count, ity, ibGet() ? ibGet() : ibHold.get(), ioff, (uint32_t)inst);
    else enc->drawPrimitives(prim, (uint32_t)first, (uint32_t)count, (uint32_t)inst);
    if (occOn) enc->setVisibilityResult(nullptr, 0, false);
    // IR: KHÔNG commit mỗi draw. Encoder giữ mở để batch N draw → 1 commit ở flush
    // (ReadPixels/Blit/present/EndFrame/target đổi/glClear). Trước đây mỗi draw =
    // 1 commandBuffer + commit (1 GL → 3 Metal). Giờ N draw cùng pass = 1 encoder.
    // Ngữ cảnh cho FIRST-fault handler bất đồng bộ (A11 ban sau fault hàng loạt).
    // R5: gate sau probe (không phải DiagOn) — diag thường tắt để khỏi
    // snprintf+mutex mỗi draw. Đánh đổi: fault ctx trống khi probe tắt.
    if (DiagProbeEnabled(c)) {
        char b[160];
        snprintf(b, sizeof(b), "prog@%u vao@%u mode=0x%x count=%d idx=%d fbo=%u",
                 prog, vao, mode, count, (int)indexed, c.state.BoundDrawFBO());
        c.device->noteDrawContext(b);
    }
    c.appleStats.drawsEncoded++;
    // R5: std::map insert/lookup mỗi draw chỉ phục vụ progDraw# (glfw_shim, chỉ
    // đọc khi DiagOn) -> giữ sau DiagOn (diag rẻ), không sau probe.
    if (c.DiagOn()) c.appleStats.progEncoded[prog]++;
    // fboDraw#: ĐẾM draw THẬT mỗi FBO (không qua quota dedup 8/prog) — trả lời
    // "bake atlas có chạy hàng trăm draw không hay chỉ 8 draw". Kèm size encoder
    // đang mở: lệch vs FBO = vẽ vào sai target (nguyên nhân atlas rỗng).
    if (c.DiagOn() && c.state.BoundDrawFBO() != 0) {
        static std::map<std::pair<GLuint, GLuint>, uint64_t> nFbo;
        auto& n = nFbo[{c.state.BoundDrawFBO(), prog}];
        uint64_t cur = ++n;
        if (cur <= 4 || (cur % 256) == 0) {
            uint32_t ew = 0, eh = 0;
            if (c.pendingTarget) { ew = c.pendingTarget->width(); eh = c.pendingTarget->height(); }
            fprintf(stderr,
                    "[TGLMT] fboDraw# fbo=%u tex=%u prog=%u n=%llu enc=%ux%u "
                    "encTex=%u encFbo=%u\n",
                    (unsigned)c.state.BoundDrawFBO(), (unsigned)drawColorTexId,
                    prog, (unsigned long long)cur, ew, eh,
                    (unsigned)c.pendingColorTex, (unsigned)c.pendingDrawFBO);
            fflush(stderr);
        }
    }
    // Chẩn đoán đen màn hình: chỉ khi TGLMT_DIAG=1. Release bỏ qua toàn bộ
    // dump (fprintf + wrapAsTarget readback trong dump = sync stall).
    if (c.DiagOn())
    {
        static std::set<std::tuple<GLuint, GLuint, GLuint>> loggedDraws;
        static std::map<GLuint, int> perProgDrawLogs;
        GLuint tex0 = c.state.BoundTexture(0);
        // Atlasprobe: lần đầu terrain draw (program có ChunkSection) — đọc GPU
        // atlas unit0 (1 lần, ~2MB). Shadow rỗng (shnz=0) KHÔNG chứng minh GPU
        // rỗng; nếu GPU nz=0 → atlas đen = nguyên nhân world đen trực tiếp.
        // R5: probe-only (mặc định tắt dù TGLMT_DIAG=1) — toàn bộ readback ở đây
        // và các khối probe phía dưới chỉ chạy khi DiagProbeEnabled.
        if (DiagProbeEnabled(c)) {
            static bool atlasProbed = false;
            if (!atlasProbed) {
                for (auto& ub : pr.uniformBlocks) {
                    if (ub.name != "ChunkSection") continue;
                    atlasProbed = true;
                    // Đọc MỌI atlas lớn đã từng là render-target (blocks/gui/items)
                    // thay vì chỉ tex0: trả lời "tất cả atlas rỗng hay chỉ 1 cái".
                    int nProbe = 0;
                    for (auto& kv : c.textures) {
                        auto& t = kv.second;
                        if (!t.wasRT || !t.gpu || t.w < 512 || t.h < 512) continue;
                        // Chỉ probe RGBA8 4B/px — HDR (RGBA16F...) đọc bpr 4B sẽ
                        // tràn buffer (format pack giờ được map thật).
                        if (metal::PixelFormatBytes(t.gpu->pixelFormat()) != 4) continue;
                        if (nProbe++ >= 8) break;
                        size_t w = t.w, h = t.h;
                        std::vector<uint8_t> fb(w * h * 4, 0);
                        // Readback KHÔNG flush/commit = thấy dữ liệu cũ → kết luận
                        // sai ("atlas rỗng" oan). Bắt buộc commit trước khi đọc.
                        c.FlushPendingEncoder();
                        c.CommitAndWait();
                        auto wt = c.device->wrapAsTarget(t.gpu.get(), nullptr);
                        if (wt && wt->readback(fb.data(), w * 4)) {
                            // Lưới 2D (không phải stride dọc): stride dọc chỉ chọn
                            // 16 cột → bỏ sót sprite 16px. Lưới ≥16px/cột TRÙM mọi
                            // sprite 16px nên nz mới phản ánh coverage thật.
                            size_t nx = std::min<size_t>(128, w), ny = std::min<size_t>(128, h);
                            size_t nz = 0, tot = 0, bandNz[16] = {0};
                            for (size_t by = 0; by < ny; ++by) {
                                size_t y = by * h / ny;
                                for (size_t bx = 0; bx < nx; ++bx) {
                                    size_t x = bx * w / nx;
                                    const uint8_t* q = fb.data() + (y * w + x) * 4;
                                    ++tot;
                                    if (q[0] | q[1] | q[2] | q[3]) {
                                        ++nz;
                                        bandNz[std::min<size_t>(15, by * 16 / ny)]++;
                                    }
                                }
                            }
                            auto px = [&](size_t x, size_t y, unsigned* o) {
                                const uint8_t* p = fb.data() + (y * w + x) * 4;
                                o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; o[3] = p[3];
                            };
                            unsigned p00[4], pmid[4], pnn[4];
                            px(0, 0, p00);
                            px(w / 2, h / 2, pmid);
                            px(w - 1, h - 1, pnn);
                            char bands[160];
                            snprintf(bands, sizeof(bands),
                                     "%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu",
                                     bandNz[0], bandNz[1], bandNz[2], bandNz[3], bandNz[4],
                                     bandNz[5], bandNz[6], bandNz[7], bandNz[8], bandNz[9],
                                     bandNz[10], bandNz[11], bandNz[12], bandNz[13],
                                     bandNz[14], bandNz[15]);
                            fprintf(stderr,
                                    "[TGLMT] atlasprobe# tex=%u %zux%zu nz=%zu/%zu "
                                    "px00=(%u,%u,%u,%u) mid=(%u,%u,%u,%u) "
                                    "pxnn=(%u,%u,%u,%u) prog@%u\n"
                                    "[TGLMT] atlasbands# tex=%u b0..b15=%s\n",
                                    kv.first, w, h, nz, tot, p00[0], p00[1], p00[2], p00[3],
                                    pmid[0], pmid[1], pmid[2], pmid[3], pnn[0], pnn[1],
                                    pnn[2], pnn[3], prog, kv.first, bands);
                        } else {
                            fprintf(stderr, "[TGLMT] atlasprobe# tex=%u readback FAIL\n",
                                    kv.first);
                        }
                    }
                    break;
                }
            }
        }
        // Deep probe: 1 lần/MỌI program ở draw đầu — evidence runtime chẩn đoán
        // "block sai texture + sai ánh sáng" (terrain) và GUI sprite (nếu có):
        // sampler map (name→unit→tex + wrap/filter + shadowAvg), readback
        // lightmap 16x16, hexdump UBO đã bind, VAO attrib + data thô vertex.
        if (DiagProbeEnabled(c)) {
            static std::set<GLuint> deepProbed;
            if (deepProbed.insert(prog).second) {
                auto hexdump = [&](const uint8_t* p, size_t n) {
                    std::string s;
                    char b[4];
                    for (size_t i = 0; i < n; ++i) {
                        snprintf(b, sizeof(b), "%02X", p[i]);
                        s += b;
                    }
                    return s;
                };
                auto dumpSamp = [&](const char* stage, const std::vector<std::string>& lst) {
                    for (auto& nm : lst) {
                        GLuint unit = 0;
                        auto uit = pr.samplerUnits.find(nm);
                        if (uit != pr.samplerUnits.end()) unit = uit->second;
                        GLuint tx = c.state.BoundTexture(unit, KindTarget(KindOf(pr.samplerKind, nm)));
                        auto tit = c.textures.find(tx);
                        unsigned w = 0, h = 0, wrapS = 0, wrapT = 0, minF = 0, magF = 0;
                        unsigned ifmt = 0, tgt = 0;
                        double savg = -1.0;
                        if (tit != c.textures.end()) {
                            auto& t = tit->second;
                            w = t.w; h = t.h; ifmt = t.internalFormat; tgt = t.target;
                            auto g = [&](GLenum k, unsigned d) {
                                auto it2 = t.params.find(k);
                                return it2 == t.params.end() ? d : (unsigned)it2->second;
                            };
                            wrapS = g(0x2802, 0x2901); wrapT = g(0x2803, 0x2901);
                            minF = g(0x2801, 0x2601); magF = g(0x2800, 0x2601);
                            if (!t.pixels.empty()) {
                                size_t pxn = t.pixels.size() / 4;
                                size_t stride = std::max<size_t>(1, pxn / 4096);
                                double sum = 0; size_t cnt = 0;
                                for (size_t i = 0; i + 3 < t.pixels.size(); i += 4 * stride) {
                                    sum += t.pixels[i] + t.pixels[i + 1] + t.pixels[i + 2];
                                    ++cnt;
                                }
                                if (cnt) savg = sum / (cnt * 3.0);
                            }
                        }
                        fprintf(stderr,
                                "[TGLMT] dsamp#%u %s %s unit=%u tex=%u %ux%u "
                                "ifmt=0x%x tgt=0x%x wrap=(0x%x,0x%x) min=0x%x "
                                "mag=0x%x shadowAvg=%.1f\n",
                                prog, stage, nm.c_str(), unit, tx, w, h, ifmt, tgt,
                                wrapS, wrapT, minF, magF, savg);
                    }
                };
                dumpSamp("vs", pr.vsSamplers);
                dumpSamp("fs", pr.fsSamplers);
                // Lightmap: texture 16x16 bound → readback GPU content (1 lần).
                {
                    std::set<GLuint> seen;
                    auto rb = [&](const std::vector<std::string>& lst) {
                        for (auto& nm : lst) {
                            auto uit = pr.samplerUnits.find(nm);
                            GLuint unit = uit == pr.samplerUnits.end() ? 0 : uit->second;
                            GLuint tx = c.state.BoundTexture(unit, KindTarget(KindOf(pr.samplerKind, nm)));
                            if (!seen.insert(tx).second) continue;
                            auto tit = c.textures.find(tx);
                            if (tit == c.textures.end() || !tit->second.gpu) continue;
                            if (tit->second.w != 16 || tit->second.h != 16) continue;
                            if (metal::PixelFormatBytes(tit->second.gpu->pixelFormat()) != 4)
                                continue;
                            c.FlushPendingEncoder();
                            c.CommitAndWait();
                            std::vector<uint8_t> fb(16 * 16 * 4, 0);
                            auto wt = c.device->wrapAsTarget(tit->second.gpu.get(), nullptr);
                            if (wt && wt->readback(fb.data(), 16 * 4)) {
                                double avg = 0;
                                for (int i = 0; i < 256; ++i)
                                    avg += fb[i * 4] + fb[i * 4 + 1] + fb[i * 4 + 2];
                                avg /= 256.0 * 3.0;
                                const uint8_t* m = fb.data() + (8 * 16 + 8) * 4;
                                const uint8_t* c15 = fb.data() + (15 * 16 + 15) * 4;
                                fprintf(stderr,
                                        "[TGLMT] lightmaprb# tex=%u avg=%.1f "
                                        "px00=(%u,%u,%u,%u) mid=(%u,%u,%u,%u) c15=(%u,%u,%u,%u)\n",
                                        tx, avg, fb[0], fb[1], fb[2], fb[3],
                                        m[0], m[1], m[2], m[3], c15[0], c15[1], c15[2], c15[3]);
                            } else {
                                fprintf(stderr, "[TGLMT] lightmaprb# tex=%u FAIL\n", tx);
                            }
                        }
                    };
                    rb(pr.vsSamplers);
                    rb(pr.fsSamplers);
                }
                // Depth/shadow sampler: readback GPU 1 lần/program (tối đa 2 tex)
                // → biết shadow map có depth thật hay toàn 0/rác (CR đen, MakeUp
                // mất bóng). Chỉ chạy khi diag; getBytes trên Private có thể throw
                // → readback() bắt exception, log FAIL.
                {
                    std::set<GLuint> seen;
                    int dumped = 0;
                    auto rbDepth = [&](const std::vector<std::string>& lst) {
                        for (auto& nm : lst) {
                            if (dumped >= 2) return;
                            GLuint unit = pr.samplerUnits.count(nm) ? pr.samplerUnits[nm] : 0;
                            GLuint tx = c.state.BoundTexture(unit, KindTarget(KindOf(pr.samplerKind, nm)));
                            if (!tx || !seen.insert(tx).second) continue;
                            auto tit = c.textures.find(tx);
                            if (tit == c.textures.end() || !tit->second.gpu) continue;
                            GLenum f = tit->second.internalFormat;
                            bool depthFmt = (f == 0x1902 || f == 0x81A5 || f == 0x81A6 ||
                                             f == 0x81A7 || f == 0x8CAC || f == 0x88F0);
                            if (!depthFmt) continue;
                            size_t w = tit->second.w, h = tit->second.h;
                            if (!w || !h || w > 2048 || h > 2048) continue;
                            ++dumped;
                            c.FlushPendingEncoder();
                            c.CommitAndWait();
                            std::vector<float> fb(w * h, 0.f); // Depth32Float getBytes
                            auto wt = c.device->wrapAsTarget(tit->second.gpu.get(), nullptr);
                            bool ok = wt && wt->readback(fb.data(), w * 4);
                            if (!ok) {
                                fprintf(stderr, "[TGLMT] depthrb#%u %s tex=%u %zux%zu ifmt=0x%x FAIL\n",
                                        prog, nm.c_str(), tx, w, h, (unsigned)f);
                                continue;
                            }
                            double sum = 0, mn = 1e30, mx = -1e30;
                            for (size_t i = 0; i < w * h; i += 7) {
                                double v = fb[i];
                                sum += v; if (v < mn) mn = v; if (v > mx) mx = v;
                            }
                            double cnt = (double)((w * h + 6) / 7);
                            fprintf(stderr,
                                    "[TGLMT] depthrb#%u %s tex=%u %zux%zu ifmt=0x%x "
                                    "avg=%.4f min=%.4f max=%.4f mid=%.4f\n",
                                    prog, nm.c_str(), tx, w, h, (unsigned)f,
                                    sum / cnt, mn, mx, fb[(h / 2) * w + w / 2]);
                        }
                    };
                    rbDepth(pr.vsSamplers);
                    rbDepth(pr.fsSamplers);
                }
                // Hexdump UBO thật đang bind (phát hiện nội dung 0/sai offset).
                for (auto& ub : pr.uniformBlocks) {
                    auto bit = c.uniformBindPoints.find(ub.binding);
                    if (bit == c.uniformBindPoints.end() || !bit->second.buffer) continue;
                    auto bt = c.buffers.find(bit->second.buffer);
                    if (bt == c.buffers.end()) continue;
                    Context::BufferView bv = c.SyncBuffer(bit->second.buffer);
                    if (!bv.p) continue;
                    size_t off = (size_t)bit->second.offset;
                    size_t avail = (off < bv.size) ? bv.size - off : 0;
                    size_t len = std::min<size_t>(avail, std::min<size_t>(96, ub.minSize));
                    if (!len) continue;
                    fprintf(stderr, "[TGLMT] dubo#%u %s point=%u buf=%u off=%zu len=%zu: %s\n",
                            prog, ub.name.c_str(), ub.binding, bit->second.buffer,
                            off, len, hexdump(bv.p + off, len).c_str());
                    // Lighting: decode thẳng Light0/1 — (0,0,0) = hết directional
                    // (mix_light chỉ còn ambient 0.4 → item/hand tối).
                    if (ub.name == "Lighting" && len >= 24) {
                        const float* F = (const float*)(bv.p + off);
                        fprintf(stderr,
                                "[TGLMT] duboL#%u L0=(%g,%g,%g) L1=(%g,%g,%g)\n",
                                prog, F[0], F[1], F[2], F[4], F[5], F[6]);
                    }
                    // DynamicTransforms: ColorModulator (offset 64) — GUI tối nếu != 1.
                    if (ub.name == "DynamicTransforms" && len >= 80) {
                        const float* F = (const float*)(bv.p + off);
                        fprintf(stderr,
                                "[TGLMT] duboCM#%u ColorModulator=(%g,%g,%g,%g)\n",
                                prog, F[16], F[17], F[18], F[19]);
                    }
                }
                // VAO: layout attrib + 32 byte đầu. Dump tới 9 vì UV2/Normal
                // (entity: attr4/5) mới là chỗ lightmap/normals sai.
                auto vit = c.vaos.find(vao);
                if (vit != c.vaos.end()) {
                    // Reverse attribLoc để biết attrN là Position/Color/UV2/Normal.
                    auto attrName = [&](int a) -> std::string {
                        for (auto& kv : pr.attribLoc)
                            if ((int)kv.second == a) return kv.first;
                        return "?";
                    };
                    for (int a = 0; a < 9; ++a) {
                        auto& at = vit->second.attribs[a];
                        fprintf(stderr,
                                "[TGLMT] dvao#%u attr%d(%s) en=%d buf=%u size=%d "
                                "type=0x%x norm=%d stride=%d off=%zu rel=%zu\n",
                                prog, a, attrName(a).c_str(), (int)at.enabled, at.buffer,
                                at.size, at.type, (int)at.normalized, at.stride,
                                at.offset, at.relativeOffset);
                        if (!at.enabled || !at.buffer) continue;
                        Context::BufferView bv = c.SyncBuffer(at.buffer);
                        if (!bv.p || at.offset >= bv.size) continue;
                        size_t take = std::min<size_t>(32, bv.size - at.offset);
                        fprintf(stderr, "[TGLMT] dvdat#%u attr%d: %s\n",
                                prog, a, hexdump(bv.p + at.offset, take).c_str());
                    }
                }
                fflush(stderr);
            }
        }
        // Blurread: input chuỗi blur (InSampler) = nội dung TRƯỚC blur. Flush
        // encoder + commit để scene draws đã render xong rồi mới getBytes.
        // Throttle 5s (chuỗi blur 6 pass cùng frame, không cần probe mỗi pass).
        if (DiagProbeEnabled(c)) {
            auto iu = pr.samplerUnits.find("InSampler");
            if (iu != pr.samplerUnits.end()) {
                static uint64_t lastMs = 0;
                static bool firstB = true;
                uint64_t nowMs =
                    (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now().time_since_epoch())
                        .count();
                if (firstB || nowMs - lastMs >= 5000) {
                    firstB = false;
                    lastMs = nowMs;
                    GLuint btex = c.state.BoundTexture(iu->second,
                                                    KindTarget(KindOf(pr.samplerKind, "InSampler")));
                    auto tit = c.textures.find(btex);
                    if (tit != c.textures.end() && tit->second.gpu && tit->second.w > 0 &&
                        tit->second.h > 0 &&
                        metal::PixelFormatBytes(tit->second.gpu->pixelFormat()) == 4) {
                        c.FlushPendingEncoder();
                        c.CommitAndWait();
                        size_t w = tit->second.w, h = tit->second.h;
                        std::vector<uint8_t> fb(w * h * 4, 0);
                        auto wt = c.device->wrapAsTarget(tit->second.gpu.get(), nullptr);
                        if (wt && wt->readback(fb.data(), w * 4)) {
                            size_t stride = std::max<size_t>(1, (w * h) / 8192), nz = 0,
                                                                                     tot = 0;
                            for (size_t i = 0; i < w * h; i += stride) {
                                const uint8_t* q = fb.data() + i * 4;
                                if (q[0] | q[1] | q[2] | q[3]) ++nz;
                                ++tot;
                            }
                            auto px = [&](size_t x, size_t y, unsigned* o) {
                                const uint8_t* p = fb.data() + (y * w + x) * 4;
                                o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; o[3] = p[3];
                            };
                            unsigned top[4], ctr[4];
                            px(w / 2, h / 8, top);
                            px(w / 2, h / 2, ctr);
                            fprintf(stderr,
                                    "[TGLMT] blurread# tex=%u %zux%zu nz=%zu/%zu "
                                    "top=(%u,%u,%u,%u) ctr=(%u,%u,%u,%u)\n",
                                    btex, w, h, nz, tot, top[0], top[1], top[2], top[3],
                                    ctr[0], ctr[1], ctr[2], ctr[3]);
                        }
                    }
                }
            }
        }
        // IconAtlas probe: texture ĐANG SAMPLE từng LÀ render-target (GuiItemAtlas
        // bake → content chỉ có trên GPU, shadow CPU luôn rỗng). Throttle theo
        // TỪNG texture (mỗi tex ≥4s, tổng cap 6 — bản scis7 cap-3 global bị
        // tex cũ ăn hết nên atlas mới không bao giờ được đọc). Kèm band profile
        // 16 hàng ngang: content nằm top/bottom → lộ bake bị lật hoặc trống.
        if (DiagProbeEnabled(c)) {
            static int nIcon = 0;
            static std::map<GLuint, uint64_t> lastIco;
            GLuint icoTex = 0;
            auto checkRT = [&](const std::vector<std::string>& lst) {
                if (icoTex) return;
                for (auto& nm : lst) {
                    auto uit = pr.samplerUnits.find(nm);
                    GLuint unit = uit == pr.samplerUnits.end() ? 0 : uit->second;
                    GLuint tx = c.state.BoundTexture(unit, KindTarget(KindOf(pr.samplerKind, nm)));
                    auto tit = c.textures.find(tx);
                    if (tit == c.textures.end() || !tit->second.wasRT) continue;
                    if (tit->second.gpu && tit->second.w >= 512 && tit->second.h >= 512 &&
                        tit->second.w == tit->second.h &&
                        metal::PixelFormatBytes(tit->second.gpu->pixelFormat()) == 4) {
                        icoTex = tx;
                        return;
                    }
                }
            };
            checkRT(pr.fsSamplers);
            checkRT(pr.vsSamplers);
            if (icoTex && nIcon < 16) {
                uint64_t nowMs = (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now().time_since_epoch())
                                     .count();
                auto lit = lastIco.find(icoTex);
                if (lit == lastIco.end() || nowMs - lit->second >= 4000) {
                    lastIco[icoTex] = nowMs;
                    ++nIcon;
                    auto tit = c.textures.find(icoTex);
                    size_t w = tit->second.w, h = tit->second.h;
                    c.FlushPendingEncoder();
                    c.CommitAndWait();
                    std::vector<uint8_t> fb(w * h * 4, 0);
                    auto wt = c.device->wrapAsTarget(tit->second.gpu.get(), nullptr);
                    if (wt && wt->readback(fb.data(), w * 4)) {
                        size_t stride = std::max<size_t>(1, (w * h) / 8192), nz = 0, tot = 0;
                        size_t bandNz[16] = {0};
                        for (size_t i = 0; i < w * h; i += stride) {
                            const uint8_t* q = fb.data() + i * 4;
                            size_t y = i / w;
                            size_t b = std::min<size_t>(15, y * 16 / h);
                            if (q[0] | q[1] | q[2] | q[3]) {
                                ++nz;
                                ++bandNz[b];
                            }
                            ++tot;
                        }
                        auto px = [&](size_t x, size_t y, unsigned* o) {
                            const uint8_t* p = fb.data() + (y * w + x) * 4;
                            o[0] = p[0]; o[1] = p[1]; o[2] = p[2]; o[3] = p[3];
                        };
                        unsigned p00[4], pmid[4], pend[4];
                        px(0, 0, p00);
                        px(w / 2, h / 2, pmid);
                        px(w - 1, h - 1, pend);
                        char bands[128];
                        snprintf(bands, sizeof(bands),
                                 "%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%zu",
                                 bandNz[0], bandNz[1], bandNz[2], bandNz[3], bandNz[4],
                                 bandNz[5], bandNz[6], bandNz[7], bandNz[8], bandNz[9],
                                 bandNz[10], bandNz[11], bandNz[12], bandNz[13], bandNz[14],
                                 bandNz[15]);
                        fprintf(stderr,
                                "[TGLMT] iconatlas# n=%d tex=%u %zux%zu nz=%zu/%zu "
                                "px00=(%u,%u,%u,%u) mid=(%u,%u,%u,%u) "
                                "end=(%u,%u,%u,%u) prog@%u\n"
                                "[TGLMT] iconatlasbands# tex=%u b0..b15(top→bot)=%s\n",
                                nIcon, icoTex, w, h, nz, tot, p00[0], p00[1], p00[2],
                                p00[3], pmid[0], pmid[1], pmid[2], pmid[3], pend[0],
                                pend[1], pend[2], pend[3], prog, icoTex, bands);
                    } else {
                        fprintf(stderr, "[TGLMT] iconatlas# tex=%u FAIL prog@%u\n", icoTex, prog);
                    }
                }
            }
        }
        // Chainprobe: đọc lại texture colortex screen-scale mà program đang
        // SAMPLE, ở draw thứ 20 (sau khi chunk/world đã ổn định — frame đầu
        // sau reload có thể chưa có terrain → tránh kết luận "đen" oan).
        // Mục đích: xác định chính xác pass đầu tiên trong chuỗi deferred/
        // composite ghi ra đen, thay vì đoán từ ảnh chụp.
        if (DiagProbeEnabled(c)) {
            static std::map<GLuint, int> chainCount;
            int dc = ++chainCount[prog];
            static std::set<std::pair<GLuint, GLuint>> chainSeen;
            if (dc == 20 && chainSeen.size() < 40) {
                auto half2f = [](uint16_t h) -> float {
                    uint32_t sign = (uint32_t)(h & 0x8000) << 16;
                    uint32_t exp = (h >> 10) & 0x1F, man = h & 0x3FF, f;
                    if (exp == 0) {
                        if (!man) f = sign;
                        else {
                            int e = -1;
                            do { ++e; man <<= 1; } while (!(man & 0x400));
                            f = sign | ((uint32_t)(127 - 15 - e) << 23) |
                                ((man & 0x3FF) << 13);
                        }
                    } else if (exp == 31) {
                        f = sign | 0x7F800000u | (man << 13);
                    } else {
                        f = sign | ((exp + 112) << 23) | (man << 13);
                    }
                    float o; memcpy(&o, &f, 4);
                    return o;
                };
                auto bppOf = [](metal::PixelFormat f) -> size_t {
                    // Depth Private readback = rác/0 → bỏ (không probe).
                    if (f == metal::PixelFormat::Depth32Float ||
                        f == metal::PixelFormat::Depth24Stencil8)
                        return 0;
                    return metal::PixelFormatBytes(f);
                };
                for (auto& nm : pr.fsSamplers) {
                    if (nm.rfind("colortex", 0) != 0) continue;
                    if (chainSeen.size() >= 40) break;
                    GLuint unit = pr.samplerUnits.count(nm) ? pr.samplerUnits[nm] : 0;
                    GLuint tx = c.state.BoundTexture(unit, 0x0DE1);
                    if (!tx || !chainSeen.insert({prog, tx}).second) continue;
                    auto tit = c.textures.find(tx);
                    if (tit == c.textures.end() || !tit->second.gpu) continue;
                    size_t w = tit->second.w, h = tit->second.h;
                    if (w < 512 || !h) continue;
                    size_t bpp = bppOf(tit->second.gpu->pixelFormat());
                    if (bpp < 1 || bpp > 8) continue;
                    c.FlushPendingEncoder();
                    c.CommitAndWait();
                    std::vector<uint8_t> fb(w * h * bpp, 0);
                    auto wt = c.device->wrapAsTarget(tit->second.gpu.get(), nullptr);
                    if (!wt || !wt->readback(fb.data(), w * bpp)) {
                        fprintf(stderr, "[TGLMT] chainprobe#%u %s tex=%u %zux%zu FAIL\n",
                                prog, nm.c_str(), tx, w, h);
                        continue;
                    }
                    auto fetch = [&](size_t x, size_t y, float* o) {
                        const uint8_t* p = fb.data() + (y * w + x) * bpp;
                        o[0] = o[1] = o[2] = o[3] = 0.f;
                        if (bpp == 1) {
                            o[0] = p[0] / 255.f;
                        } else if (bpp == 2) {
                            o[0] = p[0] / 255.f; o[1] = p[1] / 255.f;
                        } else if (bpp == 4) {
                            if (tit->second.gpu->pixelFormat() ==
                                    metal::PixelFormat::RGBA8Snorm) {
                                o[0] = std::max(-1.f, p[0] / 127.5f - 1.f);
                                o[1] = std::max(-1.f, p[1] / 127.5f - 1.f);
                                o[2] = std::max(-1.f, p[2] / 127.5f - 1.f);
                                o[3] = p[3] / 127.5f - 1.f;
                            } else {
                                o[0] = p[0] / 255.f; o[1] = p[1] / 255.f;
                                o[2] = p[2] / 255.f; o[3] = p[3] / 255.f;
                            }
                        } else if (bpp == 8) {
                            uint16_t v[4];
                            memcpy(v, p, 8);
                            o[0] = half2f(v[0]); o[1] = half2f(v[1]);
                            o[2] = half2f(v[2]); o[3] = half2f(v[3]);
                        } else if (bpp == 16) {
                            float v[4];
                            memcpy(v, p, 16);
                            o[0] = v[0]; o[1] = v[1]; o[2] = v[2]; o[3] = v[3];
                        }
                    };
                    size_t n = 4096, stride = std::max<size_t>(1, (w * h) / n);
                    double sr = 0, sg = 0, sb = 0, mn = 1e30, mx = -1e30;
                    size_t nz = 0, tot = 0;
                    float v[4];
                    for (size_t i = 0; i < w * h; i += stride) {
                        fetch(i % w, i / w, v);
                        sr += v[0]; sg += v[1]; sb += v[2];
                        double l = std::max(std::fabs(v[0]), std::max(std::fabs(v[1]),
                                                                    std::fabs(v[2])));
                        if (l < mn) mn = l;
                        if (l > mx) mx = l;
                        if (l > 1e-5) ++nz;
                        ++tot;
                    }
                    float pc[4], pt[4];
                    fetch(w / 2, h / 2, pc);
                    fetch(w / 2, h / 8, pt);
                    fprintf(stderr,
                            "[TGLMT] chainprobe#%u %s tex=%u %zux%zu ifmt=0x%x "
                            "avg=(%.3f,%.3f,%.3f) min=%.3f max=%.3f nz=%zu/%zu "
                            "ctr=(%.3f,%.3f,%.3f) top=(%.3f,%.3f,%.3f)\n",
                            prog, nm.c_str(), tx, w, h,
                            (unsigned)tit->second.internalFormat,
                            sr / tot, sg / tot, sb / tot, mn, mx, nz, tot,
                            pc[0], pc[1], pc[2], pt[0], pt[1], pt[2]);
                    fflush(stderr);
                }
            }
        }
        auto key = std::make_tuple(prog, vao, tex0);
        // Quota per-prog ≤8 key + tổng 384: trước đây cap 96 global bị
        // prog@1091 sprite (bake) ăn 94/96 trước f600 → không thấy draw in-world.
        bool allow = loggedDraws.count(key) == 0 &&
                     perProgDrawLogs[prog] < 8 && loggedDraws.size() < 384;
        // fix16: force-dump draw terrain translucent (blend đang bật +
        // ChunkSection) — nước tàng hình ở log fix15 mà quota trên cháy ở
        // menu nên chưa từng dump được draw nước. Budget riêng 4 lần.
        static int budgetTransDump = 4;
        if (!allow && budgetTransDump > 0 && c.state.IsEnabled(0x0BE2)) {
            bool terrain = false;
            for (auto& b : pr.uniformBlocks)
                if (b.name == "ChunkSection") { terrain = true; break; }
            if (terrain && loggedDraws.count(key) == 0) {
                allow = true;
                --budgetTransDump;
            }
        }
        // fix17: terrain prog BẤT KỲ (kể cả cutout như kelp — vệt kéo dài ở
        // ảnh 3946, log fix16) được tối đa 2 dump qua quota, theo từng prog:
        // prog257 cutout trước đây không bao giờ được dump (chỉ có blend mới
        // qua force, và ubodump budget cháy ở solid mỗi frame).
        static std::unordered_map<GLuint, int> forceByProg;
        if (!allow && loggedDraws.count(key) == 0 && forceByProg[prog] < 6) {
            bool terrain = false;
            for (auto& b : pr.uniformBlocks)
                if (b.name == "ChunkSection") { terrain = true; break; }
            if (terrain) {
                allow = true;
                ++forceByProg[prog];
            }
        }
        // fix20: dump terrain XOAY VÒNG theo thời gian (mỗi 180 frame, tối đa
        // 1 draw/frame): dedup theo (prog,vao,tex0) khiến cả session chỉ có
        // ~3 terrain dump (log fix17–19) — không bao giờ trúng draw lỗi.
        // Budget 120 lần ≈ phủ ~21.600 frame (~15–25 phút ở 15–25fps).
        static int budgetRotDump = 120;
        static uint64_t rotDumpFrame = UINT64_MAX;
        if (!allow && budgetRotDump > 0 && c.frameSeq % 180 == 0 &&
            rotDumpFrame != c.frameSeq) {
            bool terrain = false;
            for (auto& b : pr.uniformBlocks)
                if (b.name == "ChunkSection") { terrain = true; break; }
            if (terrain) {
                allow = true;
                --budgetRotDump;
                rotDumpFrame = c.frameSeq;
            }
        }
        // fix21: dump xoay vòng RIÊNG cho terrain translucent (blend bật):
        // dump xoay vòng ở trên luôn bắt draw solid đầu tiên của frame (lớp
        // translucent vẽ sau) nên chưa lần nào bắt trúng nước đang lỗi.
        static int budgetRotTransDump = 120;
        static uint64_t rotTransFrame = UINT64_MAX;
        if (!allow && budgetRotTransDump > 0 && c.frameSeq % 180 == 0 &&
            rotTransFrame != c.frameSeq && c.state.IsEnabled(0x0BE2)) {
            bool terrain = false;
            for (auto& b : pr.uniformBlocks)
                if (b.name == "ChunkSection") { terrain = true; break; }
            if (terrain) {
                allow = true;
                --budgetRotTransDump;
                rotTransFrame = c.frameSeq;
            }
        }
        if (allow) {
            loggedDraws.insert(key);
            ++perProgDrawLogs[prog];
            auto hex = [](const uint8_t* d, size_t n) {
                static const char* H = "0123456789ABCDEF";
                std::string s;
                for (size_t i = 0; i < n; ++i) {
                    s += H[(d[i] >> 4) & 15];
                    s += H[d[i] & 15];
                }
                return s;
            };
            fprintf(stderr, "[TGLMT] draw prog@%u vao@%u mode=0x%x count=%d indexed=%d inst=%d\n",
                    prog, vao, mode, count, (int)indexed, inst);
            // FBO đích + texture đích (so feedback: sample đúng texture đang
            // render là hazard trên TBDR).
            {
                GLuint dfbo = c.state.BoundDrawFBO();
                GLuint dtex = 0;
                if (dfbo != 0) {
                    auto fit = c.fbos.find(dfbo);
                    if (fit != c.fbos.end()) {
                        auto cit = fit->second.colorTex.find(0);
                        if (cit != fit->second.colorTex.end()) dtex = cit->second;
                    }
                }
                fprintf(stderr, "[TGLMT]   target fbo=%u tex=%u (0 = default/màn hình)\n",
                        dfbo, dtex);
            }
            // Index/EBO/baseVertex/first: draw indexed sai ở đây là đen toàn bộ
            // mà không error nào (indices rác → degenerate).
            int64_t firstVtxApplied = first;
            // fixico8: đỉnh GIỮA draw (phát hiện batch trộn nhiều slot/entity
            // vào 1 draw — scissor chỉ giữ slot cuối → bake các slot kia mất).
            int64_t midVtxApplied =
                indexed ? -1 : (int64_t)first + (count > 0 ? (GLsizei)(count / 2) : 0);
            {
                GLint bv = baseVertex, fst = first;
                GLuint ebo = eboId;
                fprintf(stderr, "[TGLMT]   idx baseVertex=%d first=%d ebo=%u idxOff=%zu type=0x%x\n",
                        bv, fst, ebo, indexByteOff, indexType);
                if (indexed && (indexType == 0x1403 || indexType == 0x1405)) {
                    size_t elem = (indexType == 0x1403) ? 2 : 4;
                    const uint8_t* srcBytes = nullptr;
                    size_t avail = 0;
                    auto bit = c.buffers.find(ebo);
                    if (bit != c.buffers.end()) {
                        if (bit->second.gpu &&
                            indexByteOff < bit->second.gpu->length()) {
                            srcBytes = (const uint8_t*)bit->second.gpu->contents() + indexByteOff;
                            avail = bit->second.gpu->length() - indexByteOff;
                        } else if (indexByteOff < bit->second.data.size()) {
                            srcBytes = bit->second.data.data() + indexByteOff;
                            avail = bit->second.data.size() - indexByteOff;
                        }
                    } else if (indexData && ebo == 0) {
                        srcBytes = (const uint8_t*)indexData;
                        avail = (size_t)count * elem;
                    }
                    std::string idxs;
                    for (GLsizei k = 0; k < count && k < 6; ++k) {
                        if (!srcBytes || (size_t)(k + 1) * elem > avail) {
                            idxs += "? ";
                            continue;
                        }
                        int64_t v = (elem == 2)
                                        ? (int64_t)(srcBytes[2 * k] | (srcBytes[2 * k + 1] << 8))
                                        : (int64_t)(srcBytes[4 * k] | (srcBytes[4 * k + 1] << 8) |
                                                    (srcBytes[4 * k + 2] << 16) |
                                                    (srcBytes[4 * k + 3] << 24));
                        if (k == 0) firstVtxApplied = v + (int64_t)bv;
                        idxs += std::to_string(v + (int64_t)bv) + " ";
                    }
                    fprintf(stderr, "[TGLMT]   idx first6(base applied)=[%s]\n", idxs.c_str());
                    if (srcBytes && count > 1) {
                        size_t mk = (size_t)count / 2;
                        if ((mk + 1) * elem <= avail) {
                            int64_t v = (elem == 2)
                                            ? (int64_t)(srcBytes[2 * mk] |
                                                        (srcBytes[2 * mk + 1] << 8))
                                            : (int64_t)(srcBytes[4 * mk] |
                                                        (srcBytes[4 * mk + 1] << 8) |
                                                        (srcBytes[4 * mk + 2] << 16) |
                                                        (srcBytes[4 * mk + 3] << 24));
                            midVtxApplied = v + (int64_t)bv;
                        }
                    }
                }
            }
            // vtxbad (fix18): khoảng đỉnh draw này thực sự đọc (min/max index
            // trên GPU + baseVertex; không-indexed thì [first, first+count)).
            // Quét sanity ở vòng attr bên dưới — bắt đỉnh huge/NaN gây vệt
            // kelp (ảnh 3946) mà f0/fN/fM không chạm tới. Sensor cũ gpuchk
            // (GPU vs CPU shadow) chết từ đầu: Apple backend xoá shadow khi
            // tạo GPU buffer (gl_buffer.cpp) nên điều kiện không bao giờ đúng.
            bool isTerrainDump = false;
            for (auto& b : pr.uniformBlocks)
                if (b.name == "ChunkSection") { isTerrainDump = true; break; }
            int64_t scanLo = -1, scanHi = -1;
            if (isTerrainDump) {
                if (!indexed) {
                    scanLo = first;
                    scanHi = first + std::max<GLsizei>(count, 0) - 1;
                } else if (eboId &&
                           (indexType == 0x1403 || indexType == 0x1405)) {
                    size_t elem = (indexType == 0x1403) ? 2 : 4;
                    auto bit = c.buffers.find(eboId);
                    if (bit != c.buffers.end() && bit->second.gpu &&
                        indexByteOff < bit->second.gpu->length()) {
                        const uint8_t* ib =
                            (const uint8_t*)bit->second.gpu->contents() +
                            indexByteOff;
                        size_t availI =
                            bit->second.gpu->length() - indexByteOff;
                        size_t nIdx = std::min<size_t>(
                            (size_t)std::max<GLsizei>(count, 0), 250000);
                        int64_t mn = INT64_MAX, mx = INT64_MIN;
                        for (size_t k = 0; k < nIdx &&
                                        (k + 1) * elem <= availI;
                             ++k) {
                            int64_t v =
                                (elem == 2)
                                    ? (int64_t)(ib[2 * k] | (ib[2 * k + 1] << 8))
                                    : (int64_t)(ib[4 * k] |
                                                (ib[4 * k + 1] << 8) |
                                                (ib[4 * k + 2] << 16) |
                                                (ib[4 * k + 3] << 24));
                            mn = std::min(mn, v);
                            mx = std::max(mx, v);
                        }
                        if (mx >= mn && mn != INT64_MAX) {
                            scanLo = mn + baseVertex;
                            scanHi = mx + baseVertex;
                        }
                    }
                }
            }
            // Attributes: tên (tra từ attribLoc), format, binding/rel/stride,
            // buffer + 24 byte đầu đỉnh 0 (đọc từ GPU = sự thật card thấy).
            for (int i = 0; i < 16; ++i) {
                const VertexAttrib& a = v.attribs[i];
                if (!a.enabled) continue;
                std::string nm = "?";
                for (auto& kv : pr.attribLoc)
                    if ((int)kv.second == i) {
                        nm = kv.first;
                        break;
                    }
                size_t base = 0;
                if (a.binding < v.bindings.size() && v.bindings[a.binding].offset > 0)
                    base = (size_t)v.bindings[a.binding].offset;
                std::string bytes = "nogpu";
                const uint8_t* fptr = nullptr;
                size_t favail = 0;
                auto bbit = c.buffers.find(a.buffer);
                if (bbit != c.buffers.end()) {
                    size_t avail = 0;
                    const uint8_t* ptr = nullptr;
                    if (bbit->second.gpu && bbit->second.gpu->length() > base) {
                        ptr = (const uint8_t*)bbit->second.gpu->contents() + base;
                        avail = bbit->second.gpu->length() - base;
                    } else if (bbit->second.data.size() > base) {
                        ptr = bbit->second.data.data() + base;
                        avail = bbit->second.data.size() - base;
                    }
                    if (ptr) bytes = hex(ptr, std::min<size_t>(avail, 24));
                    if (ptr && a.relativeOffset < avail) {
                        fptr = ptr + a.relativeOffset;
                        favail = avail - a.relativeOffset;
                    }
                }
                // gpuchk (fix17): GPU contents (main slot + từng pool slot) so
                // với CPU shadow tại đỉnh đầu/giữa của draw — bắt flush sót
                // hoặc slot pool stale (vệt kelp kéo dài = đỉnh GPU ≠ shadow)
                // mà mọi CPU snapshot trước đây đều không thấy.
                if (nm == "Position" && bbit != c.buffers.end() &&
                    !bbit->second.mapped && !bbit->second.data.empty()) {
                    auto& bo = bbit->second;
                    size_t vlen = a.stride > 0 ? (size_t)a.stride
                                               : (size_t)(a.size * 4);
                    size_t o0 = base + a.relativeOffset;
                    size_t oM = (midVtxApplied >= 0 && a.stride > 0)
                                    ? base + a.relativeOffset +
                                          (size_t)midVtxApplied *
                                              (size_t)a.stride
                                    : SIZE_MAX;
                    auto slotMatch = [&](const metal::IBuffer* g) -> int {
                        if (!g || g->length() < o0 + vlen ||
                            o0 + vlen > bo.data.size())
                            return -1;
                        const uint8_t* gp = (const uint8_t*)g->contents();
                        if (!gp) return -1;
                        if (memcmp(gp + o0, bo.data.data() + o0, vlen) != 0)
                            return 0;
                        if (oM != SIZE_MAX) {
                            if (g->length() < oM + vlen ||
                                oM + vlen > bo.data.size())
                                return -1;
                            if (memcmp(gp + oM, bo.data.data() + oM, vlen) != 0)
                                return 0;
                        }
                        return 1;
                    };
                    int mMain = slotMatch(bo.gpu.get());
                    std::string poolMask;
                    for (size_t si = 0; si < bo.pool.size(); ++si) {
                        int mm = slotMatch(bo.pool[si].buf.get());
                        poolMask += (mm == 1 ? '1' : (mm == 0 ? '0' : '-'));
                    }
                    fprintf(stderr,
                            "[TGLMT]   gpuchk attr buf=%u base=%zu main=%d pool=[%s]\n",
                            a.buffer, base, mMain, poolMask.c_str());
                    fflush(stderr);
                }
                // Probe geo7: Position FLOAT → decode thực (hex đọc nhầm màu áo
                // thành "garbage"). f0 = đỉnh 0, fN = đỉnh ĐẦU TIÊN draw lấy
                // (firstVtxApplied), fM = đỉnh GIỮA draw — soi trực tiếp
                // geometry bị flatten/phẳng/trộn batch.
                std::string fdec;
                if (fptr && nm == "Position" && a.type == 0x1406 && a.size >= 3) {
                    auto fv = [&](size_t byteOff, const char* lbl) {
                        if (byteOff + (size_t)a.size * 4 > favail) return;
                        const float* fp = (const float*)(fptr + byteOff);
                        char b2[96];
                        snprintf(b2, sizeof(b2), " %s=[%.5g,%.5g,%.5g]", lbl, fp[0], fp[1],
                                 a.size >= 3 ? fp[2] : 0.0f);
                        fdec += b2;
                    };
                    fv(0, "f0");
                    if (firstVtxApplied >= 0 && a.stride > 0)
                        fv((size_t)firstVtxApplied * (size_t)a.stride, "fN");
                    if (midVtxApplied >= 0 && midVtxApplied != firstVtxApplied && a.stride > 0)
                        fv((size_t)midVtxApplied * (size_t)a.stride, "fM");
                } else if (fptr && nm == "UV0" && a.type == 0x1406 && a.size >= 2) {
                    // fixico8: UV blit icon — soi slot atlas mà quad SAMPLE
                    // (uv0/uvN phải nằm trong slot [u0,u1]x[v1,v0] của item).
                    auto fu = [&](size_t byteOff, const char* lbl) {
                        if (byteOff + 8 > favail) return;
                        const float* fp = (const float*)(fptr + byteOff);
                        char b2[64];
                        snprintf(b2, sizeof(b2), " %s=[%.4g,%.4g]", lbl, fp[0], fp[1]);
                        fdec += b2;
                    };
                    fu(0, "uv0");
                    if (firstVtxApplied >= 0 && a.stride > 0)
                        fu((size_t)firstVtxApplied * (size_t)a.stride, "uvN");
                }
                // uv2scan (fix22): UV2 (lightmap coords) chưa từng được
                // decode — vùng đen dưới mực nước ↔ lightmap mẫu góc tối
                // (0,0) nếu UV2 trên GPU sai slot/offset. In raw min/max
                // toàn khoảng draw + cặp đầu (chuẩn MC: byte light 0..255).
                if (nm == "UV2" && isTerrainDump && fptr && scanLo >= 0 &&
                    scanHi >= scanLo && a.stride > 0 && a.type == 0x1402 &&
                    a.size == 2) {
                    int64_t lo = std::max<int64_t>(scanLo, 0);
                    int64_t hi = scanHi;
                    size_t maxVerts = favail / (size_t)a.stride;
                    if (hi >= (int64_t)maxVerts)
                        hi = (int64_t)maxVerts - 1;
                    if (hi - lo > 500000) hi = lo + 499999;
                    int mn0 = 32767, mx0 = -32768, mn1 = 32767, mx1 = -32768;
                    int r0 = 0, r1 = 0;
                    for (int64_t vi = lo; vi <= hi; ++vi) {
                        const int16_t* sp = (const int16_t*)(fptr +
                            (size_t)vi * (size_t)a.stride);
                        if (vi == lo) { r0 = sp[0]; r1 = sp[1]; }
                        mn0 = std::min(mn0, (int)sp[0]);
                        mx0 = std::max(mx0, (int)sp[0]);
                        mn1 = std::min(mn1, (int)sp[1]);
                        mx1 = std::max(mx1, (int)sp[1]);
                    }
                    fprintf(stderr,
                            "[TGLMT]   uv2scan prog@%u buf=%u range=[%lld,%lld] "
                            "rawMin=(%d,%d) rawMax=(%d,%d) firstRaw=(%d,%d)\n",
                            prog, a.buffer, (long long)lo, (long long)hi, mn0,
                            mn1, mx0, mx1, r0, r1);
                    fflush(stderr);
                }
                // poolchk (fix21): GPU main slot vs từng pool slot tại đỉnh
                // đầu/giữa của draw — encoder có thể bind pool slot chứa dữ
                // liệu stale/zero (flush sót khi xoay slot) trong khi main
                // slot (thứ dump vẫn đọc) lành: khớp mọi triệu chứng (đen +
                // vệt) mà mọi snapshot CPU đều sạch. Không cần CPU shadow
                // (vốn rỗng trên Apple) — so GPU với GPU.
                if ((nm == "Position" || nm == "Color") && isTerrainDump &&
                    bbit != c.buffers.end() && bbit->second.gpu &&
                    !bbit->second.pool.empty() && a.stride > 0) {
                    auto& bo = bbit->second;
                    size_t vlen = (size_t)a.stride;
                    size_t o0 = base + a.relativeOffset;
                    size_t oM = (midVtxApplied >= 0)
                                    ? o0 + (size_t)midVtxApplied * vlen
                                    : SIZE_MAX;
                    const uint8_t* mp =
                        (const uint8_t*)bo.gpu->contents();
                    std::string mask;
                    for (size_t si = 0; si < bo.pool.size(); ++si) {
                        const metal::IBuffer* g = bo.pool[si].buf.get();
                        int mm = -1;
                        if (g && mp && g->length() >= o0 + vlen &&
                            bo.gpu->length() >= o0 + vlen) {
                            mm = memcmp(mp + o0, (const uint8_t*)g->contents() + o0,
                                        vlen) == 0
                                     ? 1
                                     : 0;
                            if (mm == 1 && oM != SIZE_MAX) {
                                if (g->length() < oM + vlen ||
                                    bo.gpu->length() < oM + vlen)
                                    mm = -1;
                                else
                                    mm = memcmp(mp + oM,
                                                (const uint8_t*)g->contents() + oM,
                                                vlen) == 0
                                             ? 1
                                             : 0;
                            }
                        }
                        mask += (mm == 1 ? '1' : (mm == 0 ? '0' : '-'));
                    }
                    fprintf(stderr,
                            "[TGLMT]   poolchk %s buf=%u pool=%zu mask=[%s]\n",
                            nm.c_str(), a.buffer, bo.pool.size(), mask.c_str());
                    fflush(stderr);
                }
                // vtxbad (fix18): quét mọi đỉnh trong khoảng draw đọc (GPU
                // contents qua fptr) — huge/NaN là vệt kéo dài trên màn hình.
                // Tọa độ local section hợp lệ trong cube 0..16; ngưỡng bắt
                // chỉ nổ (>4096/NaN/Inf) để không báo giả cho geometry lạ.
                // fix19: kèm colscan — đếm đỉnh Color=(0,0,0,0) trong cùng
                // khoảng: video fix18 cho thấy frame đen phủ đúng footprint
                // mặt nước (đen đồng đều, chuyển abrupt) + vệt kelp cùng lúc
                // ⇒ nghi vertex buffer GPU sai cả Position lẫn Color.
                if (nm == "Color" && isTerrainDump && fptr && scanLo >= 0 &&
                    scanHi >= scanLo && a.stride > 0 && a.type == 0x1401 &&
                    a.size == 4) {
                    int64_t lo = std::max<int64_t>(scanLo, 0);
                    int64_t hi = scanHi;
                    size_t maxVerts = favail / (size_t)a.stride;
                    if (hi >= (int64_t)maxVerts)
                        hi = (int64_t)maxVerts - 1;
                    if (hi - lo > 500000) hi = lo + 499999;
                    int zeroN = 0;
                    int64_t firstZero = -1;
                    for (int64_t vi = lo; vi <= hi; ++vi) {
                        const uint8_t* cp =
                            fptr + (size_t)vi * (size_t)a.stride;
                        if (cp[0] == 0 && cp[1] == 0 && cp[2] == 0 &&
                            cp[3] == 0) {
                            if (firstZero < 0) firstZero = vi;
                            ++zeroN;
                        }
                    }
                    fprintf(stderr,
                            "[TGLMT]   colscan prog@%u buf=%u range=[%lld,%lld] zero=%d "
                            "firstZero=%lld\n",
                            prog, a.buffer, (long long)lo, (long long)hi, zeroN,
                            (long long)firstZero);
                    fflush(stderr);
                }
                if (nm == "Position" && isTerrainDump && fptr && scanLo >= 0 &&
                    scanHi >= scanLo && a.stride > 0 && a.type == 0x1406 &&
                    a.size >= 3) {
                    int64_t lo = std::max<int64_t>(scanLo, 0);
                    int64_t hi = scanHi;
                    size_t maxVerts =
                        favail / (size_t)a.stride;
                    if (hi >= (int64_t)maxVerts)
                        hi = (int64_t)maxVerts - 1;
                    int badN = 0;
                    int64_t firstBad = -1;
                    float fbv[3] = {0, 0, 0};
                    int64_t rangeN = hi >= lo ? hi - lo + 1 : 0;
                    if (rangeN > 500000) hi = lo + 499999;
                    for (int64_t vi = lo; vi <= hi; ++vi) {
                        const float* fp =
                            (const float*)(fptr + (size_t)vi * (size_t)a.stride);
                        bool bad = !std::isfinite(fp[0]) ||
                                   !std::isfinite(fp[1]) ||
                                   !std::isfinite(fp[2]) ||
                                   std::fabs(fp[0]) > 4096.0f ||
                                   std::fabs(fp[1]) > 4096.0f ||
                                   std::fabs(fp[2]) > 4096.0f;
                        if (bad) {
                            if (firstBad < 0) {
                                firstBad = vi;
                                fbv[0] = fp[0]; fbv[1] = fp[1]; fbv[2] = fp[2];
                            }
                            ++badN;
                        }
                    }
                    fprintf(stderr,
                            "[TGLMT]   vtxscan prog@%u buf=%u range=[%lld,%lld] bad=%d "
                            "firstBad=%lld val=(%g,%g,%g)\n",
                            prog, a.buffer, (long long)lo, (long long)hi, badN,
                            (long long)firstBad, fbv[0], fbv[1], fbv[2]);
                    fflush(stderr);
                }
                fprintf(stderr,
                        "[TGLMT]   attr slot%d=%s %dx0x%x%s bind=%u rel=%zu stride=%d "
                        "buf=%u base=%zu v0=[%s]%s\n",
                        i, nm.c_str(), a.size, a.type, a.normalized ? "N" : "", a.binding,
                        a.relativeOffset, a.stride, a.buffer, base, bytes.c_str(),
                        fdec.c_str());
            }
            // UBO per-stage (vsSlots/fsSlots khớp [[buffer(17+bi)]] MSL).
            auto slotOf = [&](const std::vector<std::string>& lst,
                              const std::string& nm) -> int {
                for (size_t i = 0; i < lst.size(); ++i)
                    if (lst[i] == nm) return 17 + (int)i;
                return -1;
            };
            for (auto& b : pr.uniformBlocks) {
                int vsSlot = slotOf(pr.vsBlocks, b.name);
                int fsSlot = slotOf(pr.fsBlocks, b.name);
                auto bit = c.uniformBindPoints.find(b.binding);
                if (bit == c.uniformBindPoints.end() || !bit->second.buffer) {
                    fprintf(stderr, "[TGLMT]   ubo %s: UNBOUND (binding %u vsSlot=%d fsSlot=%d)\n",
                            b.name.c_str(), b.binding, vsSlot, fsSlot);
                    continue;
                }
                auto t = c.buffers.find(bit->second.buffer);
                size_t off = (bit->second.offset > 0) ? (size_t)bit->second.offset : 0;
                size_t have =
                    (t == c.buffers.end() || off >= BufferLen(t->second))
                        ? 0
                        : BufferLen(t->second) - off;
                if (!have) {
                    fprintf(stderr, "[TGLMT]   ubo %s: NODATA (have 0B)\n", b.name.c_str());
                    continue;
                }
                const float* m = (const float*)(BufferBytes(t->second) + off);
                size_t nf = have / 4;
                auto F = [&](size_t k) { return k < nf ? m[k] : 0.0f; };
                // Full vec4 đầu (11 vec4 = 176B: ModelViewMat + ColorModulator +
                // ModelOffset + TextureMat cho DynamicTransforms): ColorModulator
                // = 0 là đen toàn bộ menu dù matrices đúng (mọi FS đều nhân nó).
                int nvec = (int)std::min<size_t>(have / 16, 11);
                std::string full;
                char fb[48];
                for (int vi = 0; vi < nvec; ++vi) {
                    snprintf(fb, sizeof(fb), "%s(%.4g,%.4g,%.4g,%.4g)", vi ? " " : "", F(vi * 4),
                             F(vi * 4 + 1), F(vi * 4 + 2), F(vi * 4 + 3));
                    full += fb;
                }
                fprintf(stderr,
                        "[TGLMT]   ubo %s (bindpt %u vsSlot=%d fsSlot=%d, buf %u+%zu, have %zuB need %zuB): "
                        "diag=(%g,%g,%g,%g) row0=(%g,%g,%g,%g)\n[TGLMT]     full=[%s]\n",
                        b.name.c_str(), b.binding, vsSlot, fsSlot, bit->second.buffer, off,
                        have, b.minSize, F(0), F(5),
                        F(10), F(15), F(0), F(1), F(2), F(3), full.c_str());
                // gpuchk (fix17): UBO GPU contents vs CPU shadow (chỉ khi
                // không-mapped; mapped thì shadow không phải nguồn thật).
                if (t != c.buffers.end() && !t->second.mapped &&
                    t->second.gpu && !t->second.data.empty()) {
                    size_t shadowAvail =
                        t->second.data.size() > off
                            ? t->second.data.size() - off
                            : (size_t)0;
                    size_t cmpLen =
                        std::min({have, (size_t)b.minSize, shadowAvail});
                    int mm = -1;
                    if (cmpLen > 0 &&
                        t->second.gpu->length() >= off + cmpLen) {
                        const uint8_t* gp =
                            (const uint8_t*)t->second.gpu->contents() + off;
                        mm = memcmp(gp, t->second.data.data() + off, cmpLen) == 0
                                 ? 1
                                 : 0;
                    }
                    fprintf(stderr,
                            "[TGLMT]   gpuchk ubo %s buf=%u off=%zu cmp=%zu match=%d\n",
                            b.name.c_str(), bit->second.buffer, off, cmpLen, mm);
                    fflush(stderr);
                }
            }
            // Texture theo sampler (unit, id, WxH, format, gpu?, pixel đầu).
            auto dumpSamp = [&](const std::string& name, bool isVS) {
                GLuint unit = 0;
                auto uit = pr.samplerUnits.find(name);
                if (uit != pr.samplerUnits.end()) unit = uit->second;
                GLuint texId = c.state.BoundTexture(unit, KindTarget(KindOf(pr.samplerKind, name)));
                auto tit = c.textures.find(texId);
                if (tit == c.textures.end()) {
                    fprintf(stderr, "[TGLMT]   samp %s: unit=%u tex#%u MISSING\n", name.c_str(),
                            unit, texId);
                    return;
                }
                auto& tx = tit->second;
                // Minfilter thực (quyết định mipmap completeness): sampler object
                // đã bind, else texture params, else default GL (NEAREST_MIPMAP).
                uint32_t minF = 0x2601, magF = 0x2601;
                {
                    GLuint sid = c.state.BoundSampler(unit);
                    auto sit = c.samplers.find(sid);
                    const std::unordered_map<GLenum, GLint>* pp = &tx.params;
                    if (sid && sit != c.samplers.end()) pp = &sit->second.iparams;
                    auto g = [&](GLenum k, uint32_t d) {
                        auto it = pp->find(k);
                        return it == pp->end() ? d : (uint32_t)it->second;
                    };
                    minF = g(0x2801, minF);
                    magF = g(0x2800, magF);
                }
                std::string px0 = "none";
                if (!tx.pixels.empty() && tx.pixels.size() >= 4) {
                    char b[32];
                    snprintf(b, sizeof(b), "%02X%02X%02X%02X", tx.pixels[0], tx.pixels[1],
                             tx.pixels[2], tx.pixels[3]);
                    px0 = std::string("shadow") + b;
                }
                // Occupancy shadow: tỉ lệ pixel khác 0 (sample ≤8K) — "atlas rỗng
                // → FS discard → sprite/nút biến mất" trả lời ngay tại draw này.
                std::string occ;
                if (!tx.pixels.empty() && tx.w && tx.h) {
                    size_t npx = (size_t)tx.w * tx.h;
                    size_t bppS = tx.pixels.size() / npx;
                    if (bppS) {
                        size_t stride = std::max<size_t>(1, npx / 8192);
                        size_t nz = 0, tot = 0;
                        for (size_t i = 0; i < npx; i += stride) {
                            const uint8_t* q = tx.pixels.data() + i * bppS;
                            bool any = false;
                            for (size_t b = 0; b < bppS; ++b)
                                if (q[b]) { any = true; break; }
                            nz += any;
                            ++tot;
                        }
                        char ob[48];
                        snprintf(ob, sizeof(ob), " shnz=%zu/%zu", nz, tot);
                        occ = ob;
                    } else {
                        occ = " shnz=short";
                    }
                }
                // Ground truth GPU cho texture vừa/nhỏ (atlas lớn đọc tốn RAM).
                // 512 (logo/widgets/menu) đọc 1 lần/combo để soi nội dung thật.
                if (tx.gpu && tx.w <= 512 && tx.h <= 512 && tx.w > 0 && tx.h > 0) {
                    auto wt = c.device->wrapAsTarget(tx.gpu.get(), nullptr);
                    if (wt) {
                        std::vector<uint8_t> tb((size_t)tx.w * tx.h * 4, 0);
                        if (wt->readback(tb.data(), (size_t)tx.w * 4)) {
                            char b[32];
                            snprintf(b, sizeof(b), "gpu%02X%02X%02X%02X", tb[0], tb[1], tb[2],
                                     tb[3]);
                            px0 += std::string("+") + b;
                            // gpunz: 0 = GPU trỏng/trắng trong suốt dù shadow có data
                            // (upload không tới card → bug texture path).
                            size_t npx = (size_t)tx.w * tx.h;
                            size_t stride = std::max<size_t>(1, npx / 8192);
                            size_t nz = 0, tot = 0;
                            for (size_t i = 0; i < npx; i += stride) {
                                const uint8_t* q = tb.data() + i * 4;
                                bool any = q[0] | q[1] | q[2] | q[3];
                                nz += any;
                                ++tot;
                            }
                            char ob[48];
                            snprintf(ob, sizeof(ob), " gpunz=%zu/%zu", nz, tot);
                            occ += ob;
                        }
                    }
                }
                fprintf(stderr,
                        "[TGLMT]   samp %s (%s): unit=%u tex=%u %ux%u fmt=0x%x gpu=%d "
                        "min=0x%x mag=0x%x lv=%d tgt=0x%x px0=%s%s\n",
                        name.c_str(), isVS ? "vs" : "fs", unit, texId, tx.w, tx.h,
                        tx.internalFormat, (int)(tx.gpu != nullptr), minF, magF, tx.levels,
                        tx.target, px0.c_str(), occ.c_str());
            };
            for (auto& s : pr.vsSamplers) dumpSamp(s, true);
            for (auto& s : pr.fsSamplers) dumpSamp(s, false);
            // State raster.
            {
                float bc[4];
                c.state.GetBlendColor(bc);
                auto sc = c.state.GetScissor();
                ViewportState vp0 = c.state.GetViewport(0);
                uint32_t rtW = target ? target->width() : 0, rtH = target ? target->height() : 0;
                uint32_t ff = c.state.FrontFace();
                if (c.state.ClipOrigin() != 0x8CA2)
                    ff = (ff == 0x0900) ? 0x0901u : 0x0900u;
                fprintf(stderr,
                        "[TGLMT]   state blend=%d cull=%d/%d depth=%d scissor=%d[%d,%d,%d,%d] "
                        "clear=(%.2f,%.2f,%.2f,%.2f) "
                        "vp=(%.0f,%.0f,%.0fx%.0f) rt=%ux%u frontF=0x%x mask=%d\n",
                        (int)c.state.IsEnabled(0x0BE2), (int)c.state.IsEnabled(0x0B44),
                        c.state.CullMode(), (int)c.state.IsEnabled(0x0B71),
                        (int)c.state.IsEnabled(0x0C11), sc.x, sc.y, sc.w, sc.h, c.clearColor[0],
                        c.clearColor[1], c.clearColor[2], c.clearColor[3],
                        vp0.x, vp0.y, vp0.w, vp0.h, rtW, rtH, ff,
                        (int)c.state.ColorMask(0));
            }
            fflush(stderr);
        }
    } else {
        ++c.appleStats.diagSkipped;
    }
    return true;
}

// ===== GEOMETRY SHADER (GS) — LƯỢT VẼ CUỐI (passthrough vertex + FS) =====
// Được gọi từ gl::GeometryStageDraw (src/gl/gl_geometry_emulation.cpp) sau khi
// compute pass đã mở rộng primitive. Vertex shader = passthrough (đọc buffer
// output mở rộng qua [[buffer(n)]]), fragment shader = FS của program.
// State (target, blend, depth, viewport, scissor, sampler) theo draw path thường.
namespace gl {
bool AppleDrawGeometryExpanded(Context& c, GLuint program, const GsProgramInfo& info,
                                const GsDrawBuffers& bufs) {
    if (!c.device || c.device->isNull()) return false;
    if (!info.passLib || !info.fsLib) return false;
    if (!bufs.idx || bufs.indexCount == 0) return false;
    auto pit = c.programs.find(program);
    if (pit == c.programs.end()) return false;
    ProgramObject& pr = pit->second;
    // 1. Target: FBO 0 → default; khác → wrap các slot glDrawBuffers (+depth).
    std::shared_ptr<metal::IRenderTarget> target;
    bool hasDepthTex = false;
    bool anyColor = false;
    metal::ITexture* colPtrs[8] = {};
    metal::PixelFormat slotFmts[8] = {};
    uint32_t nSlots = 1;
    if (c.state.BoundDrawFBO() == 0) {
        target = c.device->defaultRenderTarget();
        if (!target) { c.appleStats.noTarget++; return false; }
    } else {
        auto fit = c.fbos.find(c.state.BoundDrawFBO());
        if (fit == c.fbos.end()) { c.appleStats.miscFail++; return false; }
        const auto& dbs = fit->second.drawBuffers;
        nSlots = (uint32_t)std::min<size_t>(dbs.size(), 8);
        for (uint32_t s = 0; s < nSlots; ++s) {
            GLint a = DrawBufferAttachmentIndex(dbs[s]);
            if (a < 0) continue;   // GL_NONE
            auto cit = fit->second.colorTex.find(a);
            if (cit == fit->second.colorTex.end()) continue;
            auto tit = c.textures.find(cit->second);
            if (tit == c.textures.end() || !tit->second.gpu) continue;
            auto lit = fit->second.colorLevel.find(a);
            GLint fboLevel = (lit == fit->second.colorLevel.end()) ? 0 : lit->second;
            auto layit = fit->second.colorLayer.find(a);
            GLint fboLayer = (layit == fit->second.colorLayer.end()) ? -1 : layit->second;
            metal::ITexture* dstTex = LevelView(tit->second, fboLevel, fboLayer);
            if (!dstTex) continue;
            colPtrs[s] = dstTex;
            slotFmts[s] = dstTex->pixelFormat();
        }
        metal::ITexture* dep = nullptr;
        if (fit->second.depthTex) {
            auto dit = c.textures.find(fit->second.depthTex);
            if (dit != c.textures.end() && dit->second.gpu) {
                dep = LevelView(dit->second, fit->second.depthLevel, fit->second.depthLayer);
                hasDepthTex = dep != nullptr;
            }
        }
        for (uint32_t s = 0; s < nSlots; ++s) if (colPtrs[s]) { anyColor = true; break; }
        if (!anyColor && !dep) { c.appleStats.miscFail++; return false; }
        target = c.WrapTarget(c.state.BoundDrawFBO(), colPtrs, nSlots, dep);
        if (!target) { c.appleStats.noTarget++; return false; }
    }
    // 2. Pipeline opts (depth / stencil / blend / color count) — cùng quy tắc với
    //    draw path thường (AppleDrawGL).
    metal::PipelineOpts opts;
    opts.samples = target->sampleCount();
    // GL_SAMPLE_ALPHA_TO_COVERAGE (0x8010) → PipelineOpts.alphaToCoverageEnabled
    // (bridge bake vào MTLRenderPipelineDescriptor; PipelineKey cũng mang cờ).
    opts.alphaToCoverageEnabled = c.state.IsEnabled(0x8010);
    opts.depth = c.state.IsEnabled(0x0B71) &&
                 (c.state.BoundDrawFBO() == 0 ? target->hasDepth() : hasDepthTex);
    opts.stencil = target->hasStencil();
    opts.depthFmt = (opts.depth || opts.stencil) ? target->depthFormat()
                                                : metal::PixelFormat::Invalid;
    if (opts.stencil) {
        const auto& sf = c.state.StencilFront();
        const auto& sb = c.state.StencilBack();
        auto fillFace = [](metal::StencilFaceDesc& d, const StencilFace& g) {
            d.func = g.func; d.ref = g.ref; d.readMask = g.valueMask;
            d.writeMask = g.writeMask; d.sfail = g.sfail; d.dpfail = g.dpfail;
            d.dppass = g.dppass;
        };
        fillFace(opts.stencilDesc.front, sf);
        fillFace(opts.stencilDesc.back, sb);
        opts.stencilDesc.enabled = c.state.IsEnabled(0x0B90);
    }
    const bool defaultFB = (c.state.BoundDrawFBO() == 0);
    opts.colorCount = defaultFB ? 1u : (anyColor ? nSlots : 0u);
    for (uint32_t s = 0; s < opts.colorCount && s < 8; ++s) {
        opts.colorFmts[s] = colPtrs[s] ? slotFmts[s] : metal::PixelFormat::Invalid;
        const BlendState& b = c.state.Blend()[s];
        metal::AttachmentBlend& ab = opts.blends[s];
        ab.enabled = c.state.IsEnabled(0x0BE2, s) && !c.state.IsEnabled(0x0BF2) &&
                     (defaultFB ? s == 0 : colPtrs[s] != nullptr);
        ab.srcRGB = b.srcRGB; ab.dstRGB = b.dstRGB;
        ab.srcAlpha = b.srcAlpha; ab.dstAlpha = b.dstAlpha;
        ab.rgbOp = b.rgbEq; ab.alphaOp = b.alphaEq;
        ab.writeMask = defaultFB ? c.state.ColorMask(0) : c.state.ColorMask(s);
    }
    // 3. Pipeline: passthrough vertex (không có stage_in attribute) + FS.
    auto fsLib = (opts.samples > 1 && pr.appleFSMasked) ? pr.appleFSMasked : info.fsLib;
    metal::PixelFormat pipeFmt = target->pixelFormat();
    auto pipe = c.device->makeCustomPipeline(info.passLib.get(), "TGLMT_gs_vs",
                                             fsLib.get(), "TGLMT_fs", pipeFmt,
                                             nullptr, 0, 0, &opts);
    if (!pipe) { c.appleStats.noPipeline++; return false; }
    metal::ClearColor cc{(double)c.clearColor[0], (double)c.clearColor[1],
                         (double)c.clearColor[2], (double)c.clearColor[3]};
    auto enc = c.device->makeRenderEncoderActions(target.get(), pipe.get(), cc, 1.0,
                                                   metal::LoadOp::Load, metal::LoadOp::Load);
    if (!enc) { c.appleStats.miscFail++; return false; }
    // 4. Viewport + scissor (như draw path thường).
    {
        ViewportState vp0 = c.state.GetViewport(0);
        bool upper = c.state.ClipOrigin() == 0x8CA2;
        bool z10 = c.state.ClipDepth() == 0x935F;
        metal::Viewport mvp = GLViewportToMetal(vp0.x, vp0.y, vp0.w, vp0.h, vp0.n, vp0.f,
                                               (int)target->height(), upper, z10);
        if (vp0.w <= 0 || vp0.h <= 0) {
            double H = (double)target->height();
            double W = (double)target->width();
            mvp = upper ? metal::Viewport{0, 0, W, H, 0, 1}
                        : metal::Viewport{0, H, W, -H, 0, 1};
        }
        enc->setViewport(mvp);
        bool scissorOn = c.state.IsEnabled(0x0C11);
        if (scissorOn) {
            auto sc = c.state.GetScissor(0);
            metal::ScissorRect mr = GLScissorToMetal(sc.x, sc.y, sc.w, sc.h,
                                                    (int)target->height(), upper);
            if (mr.x < target->width() && mr.y < target->height()) {
                if (mr.x + mr.w > target->width()) mr.w = target->width() - mr.x;
                if (mr.y + mr.h > target->height()) mr.h = target->height() - mr.y;
                enc->setScissorRect(mr);
            }
        } else {
            metal::ScissorRect full{0, 0, (uint32_t)target->width(),
                                    (uint32_t)target->height()};
            enc->setScissorRect(full);
        }
    }
    // 5. Cull.
    {
        bool cullOn = c.state.IsEnabled(0x0B44);
        uint32_t frontF = c.state.FrontFace();
        if (c.state.ClipOrigin() != 0x8CA2)
            frontF = (frontF == 0x0900) ? 0x0901u : 0x0900u;
        enc->setCullMode(cullOn, c.state.CullMode(), frontF);
    }
    // 6. Buffer output mở rộng → vertex buffer slot 0..n-1 (passthrough VS đọc
    //    qua [[buffer(n)]]).
    for (size_t i = 0; i < bufs.outBufs.size(); ++i) {
        if (!bufs.outBufs[i]) { c.appleStats.miscFail++; return false; }
        enc->setVertexBuffer(bufs.outBufs[i], 0, (uint32_t)i);
    }
    // 7. Uniform của FS (buffer(16)).
    if (bufs.fsUniform) enc->setFragmentBuffer(bufs.fsUniform, 0, 16);
    // 8. Sampler của FS.
    for (size_t k = 0; k < pr.fsSamplers.size(); ++k) {
        const std::string& name = pr.fsSamplers[k];
        auto uit = pr.samplerUnits.find(name);
        GLuint unit = (uit == pr.samplerUnits.end()) ? 0 : uit->second;
        auto kit = pr.samplerKind.find(name);
        char kind = (kit == pr.samplerKind.end()) ? '2' : kit->second;
        const TextureObject* txp = nullptr;
        metal::ITexture* gpu = nullptr;
        if (unit < 32) {
            GLuint texId = c.state.BoundTexture(unit, KindTarget(kind));
            auto tit = c.textures.find(texId);
            if (tit != c.textures.end() && tit->second.gpu) {
                txp = &tit->second;
                gpu = tit->second.gpu.get();
                c.StampTextureRead(tit->second, texId); // đang sample texture này (CB-gen)
                c.NoteTextureUsed(texId);
            }
        }
        std::shared_ptr<metal::ISamplerState> ss;
        std::shared_ptr<metal::ITexture> swzKeep;
        if (!gpu) {
            gpu = FallbackForKind(c, kind).get();
            if (!gpu) continue;
            static thread_local TextureObject dummyTex;
            ss = SamplerForUnit(c, 0, dummyTex, kind == 'S');
        } else {
            ss = SamplerForUnit(c, unit, *txp, kind == 'S');
            if (txp) {
                auto* s = SwzOrBase(*txp, swzKeep);
                if (s) gpu = s;
            }
        }
        enc->setFragmentTexture(gpu, (uint32_t)k);
        if (ss) {
            auto sk = pr.samplerSlots.find(name);
            enc->setFragmentSamplerState(
                ss.get(), (uint32_t)(sk == pr.samplerSlots.end() ? k : sk->second));
        }
    }
    // 9. Draw phần đã mở rộng.
    enc->drawIndexed(bufs.prim, bufs.indexCount, metal::IndexType::UInt32, bufs.idx, 0, 1);
    if (!enc->endAndCommit()) return false;
    return true;
}
} // namespace gl

} // namespace tglmt
