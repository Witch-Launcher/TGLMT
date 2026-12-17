// AppleMetalBridge.mm — Objective-C++ cầu sang <Metal/Metal.h> gốc Apple (M5: encode thật).
// Tương đương 1-1 với metal-cpp (MTL::Device::newBuffer, newLibraryWithSource, ...).
// Phạm vi M5 (ghi rõ): offscreen render target + pipeline layout chuẩn TGLMT
// (pos float2 @0 + color float4 @1, stride 24) + readback. Đường GL-driven
// dùng makeCustomPipeline (CustomAttrib -> MTLVertexDescriptor, PipelineOpts
// bake depth/stencil/blend) — VAO map qua đường đó, không phải layout chuẩn.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h> // presentTarget (cả iOS lẫn macOS đều có QuartzCore)
#import <TargetConditionals.h> // phân biệt iOS/macOS: synchronizeResource chỉ tồn tại trên macOS
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
#include <os/proc.h> // os_proc_available_memory (ngân sách Jetsam per-process)
#endif
#include "tglmt/MetalInterface.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <unordered_map>

namespace tglmt::metal {
#ifdef TGLMT_APPLE_METAL
std::shared_ptr<IDevice> CreateAppleDevice(LogFn log);
#endif
} // namespace tglmt::metal


#ifdef TGLMT_APPLE_METAL
namespace tglmt::metal {

// --- p6: CB đã commit nhưng chưa chắc GPU xong --------------------------------
// Mọi CB (batch/blit/present/rare) đi qua cùng 1 serial queue nên thứ tự đúng
// tuyệt đối. Context::ThrottleGpu chờ ĐÚNG CB CŨ NHẤT thay vì commitAndWait:
// commitAndWait tạo CB MỚI rồi đợi nó ⇒ phải đợi cả (gap+1) frame GPU
// (đo p5: stall 23.1ms/frame = 45% dt, thr=9592/9600).
// File-static có chủ đích: GL context là đơn luồng và chỉ có 1 AppleDevice
// hoạt động; site hiếm (mipmaps/cube upload) không push → chỉ over-wait nhẹ.
static std::deque<id<MTLCommandBuffer>> gInflightCB;
static const size_t kInflightCap = 32;
// Điều tra Jetsam: log allocation GPU lớn (>=8MB) kèm tổng luỹ kế. Launcher
// không thấy bộ nhớ Metal trong "graphics footprint" → đây là cách duy nhất
// biết TGLMT (theo yêu cầu của game) đã cấp thêm bao nhiêu.
static std::atomic<uint64_t> gAllocCumBytes{0};
static std::atomic<uint32_t> gAllocLogged{0};
static void NoteBigAlloc(const char* kind, uint64_t bytes, uint64_t total) {
    uint64_t cum = gAllocCumBytes.fetch_add(total) + total;
    if (bytes < (8ull << 20)) return;               // chỉ log khối lớn
    if (gAllocLogged.fetch_add(1) >= 96) return;    // chặn spam
    fprintf(stderr,
            "[TGLMT] alloc#%u %s +%.1fMB cum=%.1fMB\n",
            (unsigned)gAllocLogged.load(), kind, (double)bytes / 1048576.0,
            (double)cum / 1048576.0);
    fflush(stderr);
}

static void NoteInflightCB(id<MTLCommandBuffer> cb) {
    if (!cb) return;
    gInflightCB.push_back(cb);
    while (gInflightCB.size() > kInflightCap) gInflightCB.pop_front();
}

// macOS không cho phép MTLStorageModeShared cho texture (Intel/AMD và Apple Silicon
// đều phải Managed/Private); iOS/TVDR unified memory dùng Shared. Depth luôn Private.
static MTLStorageMode DefaultTextureStorage() {
#if TARGET_OS_OSX
    // Test hook: ép đường Shared (như iOS/A11) trên macOS để tái hiện race
    // CPU replaceRegion vs CB GPU đang bay (test_mc12111_atlas_anim_apple).
    static const bool forceShared = [] {
        const char* e = std::getenv("TGLMT_APPLE_STORAGE_SHARED");
        return e && *e && *e != '0';
    }();
    if (!forceShared) return MTLStorageModeManaged;
#endif
    return MTLStorageModeShared;
}

static MTLPixelFormat ToMTL(PixelFormat f) {
    switch (f) {
        case PixelFormat::RGBA8Unorm: return MTLPixelFormatRGBA8Unorm;
        case PixelFormat::RGBA8Unorm_sRGB: return MTLPixelFormatRGBA8Unorm_sRGB;
        case PixelFormat::RGBA8Uint: return MTLPixelFormatRGBA8Uint;
        case PixelFormat::BGRA8Unorm: return MTLPixelFormatBGRA8Unorm;
        case PixelFormat::BGRA8Unorm_sRGB: return MTLPixelFormatBGRA8Unorm_sRGB;
        case PixelFormat::R8Unorm: return MTLPixelFormatR8Unorm;
        case PixelFormat::R8Snorm: return MTLPixelFormatR8Snorm;
        case PixelFormat::RG8Unorm: return MTLPixelFormatRG8Unorm;
        case PixelFormat::RG8Snorm: return MTLPixelFormatRG8Snorm;
        case PixelFormat::RGBA8Snorm: return MTLPixelFormatRGBA8Snorm;
        // Shader pack (CR) colortex HDR: R11F_G11F_B10F/RGB16F/RGBA16F/16 → RGBA16F
        // (renderable + filterable trên A11; RG11B10F rủi ro driver cũ).
        case PixelFormat::RG11B10Float: return MTLPixelFormatRG11B10Float;
        case PixelFormat::RGBA16Float: return MTLPixelFormatRGBA16Float;
        case PixelFormat::RGBA32Float: return MTLPixelFormatRGBA32Float;
        case PixelFormat::R32Float: return MTLPixelFormatR32Float;
        case PixelFormat::R32Sint: return MTLPixelFormatR32Sint;
        case PixelFormat::R32Uint: return MTLPixelFormatR32Uint;
        case PixelFormat::R8Sint: return MTLPixelFormatR8Sint;
        case PixelFormat::R8Uint: return MTLPixelFormatR8Uint;
        case PixelFormat::R16Sint: return MTLPixelFormatR16Sint;
        case PixelFormat::R16Uint: return MTLPixelFormatR16Uint;
        case PixelFormat::R16Float: return MTLPixelFormatR16Float;
        case PixelFormat::Depth32Float: return MTLPixelFormatDepth32Float;
        // Depth32Float_Stencil8 có mặt trên mọi Metal device; Depth24Unorm_Stencil8
        // bị một số macOS/GPU từ chối (validation "invalid pixelFormat 255").
        case PixelFormat::Depth24Stencil8: return MTLPixelFormatDepth32Float_Stencil8;
        // --- Format nén: số = MTLPixelFormat thật (MTLPixelFormat.h) ---
        case PixelFormat::BC1_RGBA: return MTLPixelFormatBC1_RGBA;
        case PixelFormat::BC1_RGBA_sRGB: return MTLPixelFormatBC1_RGBA_sRGB;
        case PixelFormat::BC2_RGBA: return MTLPixelFormatBC2_RGBA;
        case PixelFormat::BC2_RGBA_sRGB: return MTLPixelFormatBC2_RGBA_sRGB;
        case PixelFormat::BC3_RGBA: return MTLPixelFormatBC3_RGBA;
        case PixelFormat::BC3_RGBA_sRGB: return MTLPixelFormatBC3_RGBA_sRGB;
        case PixelFormat::BC4_RUnorm: return MTLPixelFormatBC4_RUnorm;
        case PixelFormat::BC4_RSnorm: return MTLPixelFormatBC4_RSnorm;
        case PixelFormat::BC5_RGUnorm: return MTLPixelFormatBC5_RGUnorm;
        case PixelFormat::BC5_RGSnorm: return MTLPixelFormatBC5_RGSnorm;
        case PixelFormat::BC6H_RGBFloat: return MTLPixelFormatBC6H_RGBFloat;
        case PixelFormat::BC6H_RGBUfloat: return MTLPixelFormatBC6H_RGBUfloat;
        case PixelFormat::BC7_RGBAUnorm: return MTLPixelFormatBC7_RGBAUnorm;
        case PixelFormat::BC7_RGBAUnorm_sRGB: return MTLPixelFormatBC7_RGBAUnorm_sRGB;
        case PixelFormat::EAC_R11Unorm: return MTLPixelFormatEAC_R11Unorm;
        case PixelFormat::EAC_R11Snorm: return MTLPixelFormatEAC_R11Snorm;
        case PixelFormat::EAC_RG11Unorm: return MTLPixelFormatEAC_RG11Unorm;
        case PixelFormat::EAC_RG11Snorm: return MTLPixelFormatEAC_RG11Snorm;
        case PixelFormat::EAC_RGBA8: return MTLPixelFormatEAC_RGBA8;
        case PixelFormat::EAC_RGBA8_sRGB: return MTLPixelFormatEAC_RGBA8_sRGB;
        case PixelFormat::ETC2_RGB8: return MTLPixelFormatETC2_RGB8;
        case PixelFormat::ETC2_RGB8_sRGB: return MTLPixelFormatETC2_RGB8_sRGB;
        case PixelFormat::ETC2_RGB8A1: return MTLPixelFormatETC2_RGB8A1;
        case PixelFormat::ETC2_RGB8A1_sRGB: return MTLPixelFormatETC2_RGB8A1_sRGB;
        case PixelFormat::ASTC_4x4_LDR: return MTLPixelFormatASTC_4x4_LDR;
        case PixelFormat::ASTC_5x4_LDR: return MTLPixelFormatASTC_5x4_LDR;
        case PixelFormat::ASTC_5x5_LDR: return MTLPixelFormatASTC_5x5_LDR;
        case PixelFormat::ASTC_6x5_LDR: return MTLPixelFormatASTC_6x5_LDR;
        case PixelFormat::ASTC_6x6_LDR: return MTLPixelFormatASTC_6x6_LDR;
        case PixelFormat::ASTC_8x5_LDR: return MTLPixelFormatASTC_8x5_LDR;
        case PixelFormat::ASTC_8x6_LDR: return MTLPixelFormatASTC_8x6_LDR;
        case PixelFormat::ASTC_8x8_LDR: return MTLPixelFormatASTC_8x8_LDR;
        case PixelFormat::ASTC_10x5_LDR: return MTLPixelFormatASTC_10x5_LDR;
        case PixelFormat::ASTC_10x6_LDR: return MTLPixelFormatASTC_10x6_LDR;
        case PixelFormat::ASTC_10x8_LDR: return MTLPixelFormatASTC_10x8_LDR;
        case PixelFormat::ASTC_10x10_LDR: return MTLPixelFormatASTC_10x10_LDR;
        case PixelFormat::ASTC_12x10_LDR: return MTLPixelFormatASTC_12x10_LDR;
        case PixelFormat::ASTC_12x12_LDR: return MTLPixelFormatASTC_12x12_LDR;
        default: return MTLPixelFormatInvalid;
    }
}
// Bảng ánh xạ GL enum (giá trị đã đối chiếu gl46_types.h) → MTL. Không đoán.
// Dual-source (GL 3.3 core): SRC1_* → MTLBlendFactorSource1* (Metal hỗ trợ
// native khi FS ghi [[color(1)]] cùng attachment).
static MTLBlendFactor ToMTLBlend(uint32_t g) {
    switch (g) {
        case 0: return MTLBlendFactorZero;
        case 1: return MTLBlendFactorOne;
        case 0x0300: return MTLBlendFactorSourceColor;
        case 0x0301: return MTLBlendFactorOneMinusSourceColor;
        case 0x0302: return MTLBlendFactorSourceAlpha;
        case 0x0303: return MTLBlendFactorOneMinusSourceAlpha;
        case 0x0304: return MTLBlendFactorDestinationAlpha;
        case 0x0305: return MTLBlendFactorOneMinusDestinationAlpha;
        case 0x0306: return MTLBlendFactorDestinationColor;
        case 0x0307: return MTLBlendFactorOneMinusDestinationColor;
        case 0x0308: return MTLBlendFactorSourceAlphaSaturated;
        case 0x8001: return MTLBlendFactorBlendColor;
        case 0x8002: return MTLBlendFactorOneMinusBlendColor;
        case 0x8003: return MTLBlendFactorBlendAlpha;
        case 0x8004: return MTLBlendFactorOneMinusBlendAlpha;
        // Dual-source (gl.xml): SRC1_COLOR=0x88F9, ONE_MINUS_SRC1_COLOR=0x88FA,
        // SRC1_ALPHA=0x8589, ONE_MINUS_SRC1_ALPHA=0x88FB.
        case 0x88F9: return MTLBlendFactorSource1Color;
        case 0x88FA: return MTLBlendFactorOneMinusSource1Color;
        case 0x8589: return MTLBlendFactorSource1Alpha;
        case 0x88FB: return MTLBlendFactorOneMinusSource1Alpha;
        default: return MTLBlendFactorOne;
    }
}
static MTLBlendOperation ToMTLBlendOp(uint32_t g) {
    switch (g) {
        case 0x8006: return MTLBlendOperationAdd;
        case 0x800A: return MTLBlendOperationSubtract;
        case 0x800B: return MTLBlendOperationReverseSubtract;
        case 0x8007: return MTLBlendOperationMin;
        case 0x8008: return MTLBlendOperationMax;
        default: return MTLBlendOperationAdd;
    }
}
static MTLCompareFunction ToMTLCompare(uint32_t g) {
    switch (g) {
        case 0x0200: return MTLCompareFunctionNever;
        case 0x0201: return MTLCompareFunctionLess;
        case 0x0202: return MTLCompareFunctionEqual;
        case 0x0203: return MTLCompareFunctionLessEqual;
        case 0x0204: return MTLCompareFunctionGreater;
        case 0x0205: return MTLCompareFunctionNotEqual;
        case 0x0206: return MTLCompareFunctionGreaterEqual;
        default: return MTLCompareFunctionAlways;
    }
}
static MTLStencilOperation ToMTLStencilOp(uint32_t g) {
    switch (g) {
        case 0x0000: return MTLStencilOperationZero;
        case 0x1E01: return MTLStencilOperationReplace;
        case 0x1E02: return MTLStencilOperationIncrementClamp;
        case 0x1E03: return MTLStencilOperationDecrementClamp;
        case 0x150A: return MTLStencilOperationInvert;
        case 0x8507: return MTLStencilOperationIncrementWrap;
        case 0x8508: return MTLStencilOperationDecrementWrap;
        default: return MTLStencilOperationKeep;
    }
}
static MTLSamplerMinMagFilter ToMTLFilter(uint32_t g) {
    return (g == 0x2600) ? MTLSamplerMinMagFilterNearest : MTLSamplerMinMagFilterLinear;
}
static MTLSamplerAddressMode ToMTLWrap(uint32_t g) {
    switch (g) {
        case 0x2901: return MTLSamplerAddressModeRepeat;
        case 0x8370: return MTLSamplerAddressModeMirrorRepeat;
        case 0x812D: return MTLSamplerAddressModeClampToBorderColor;
        case 0x8743: // GL_MIRROR_CLAMP_TO_EDGE (mirror-clamp lặp, kẹp mép)
            return MTLSamplerAddressModeMirrorClampToEdge;
        default: return MTLSamplerAddressModeClampToEdge; // 0x812F CLAMP_TO_EDGE
    }
}
// GL_ARB_texture_border_clamp: Metal KHÔNG có border color float4 tùy ý —
// MTLSamplerDescriptor.borderColor là ENUM với đúng 3 màu (trong suốt đen /
// đen đục / trắng đục). Ta chọn màu Metal gần nhất với GL_TEXTURE_BORDER_COLOR
// (float4): ứng dụng dùng GL màu viền tùy ý vẫn được viền hợp lý thay vì
// trong suốt như trước đây.
static MTLSamplerBorderColor ToMTLSamplerBorderColor(const float* c) {
    if (c[3] <= 0.0f) return MTLSamplerBorderColorTransparentBlack; // {0,0,0,0}
    if (c[0] <= 0.0f && c[1] <= 0.0f && c[2] <= 0.0f)
        return MTLSamplerBorderColorOpaqueBlack;                    // {0,0,0,1}
    if (c[0] >= 1.0f && c[1] >= 1.0f && c[2] >= 1.0f)
        return MTLSamplerBorderColorOpaqueWhite;                    // {1,1,1,1}
    // Màu lạ (đỏ, xanh...) → chọn theo độ sáng trung bình (Rec.709).
    float lum = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
    return lum >= 0.5f ? MTLSamplerBorderColorOpaqueWhite
                       : MTLSamplerBorderColorOpaqueBlack;
}
static MTLPrimitiveType ToMTLPrim(PrimitiveType t) {
    switch (t) {
        case PrimitiveType::Point: return MTLPrimitiveTypePoint;
        case PrimitiveType::Line: return MTLPrimitiveTypeLine;
        case PrimitiveType::LineStrip: return MTLPrimitiveTypeLineStrip;
        case PrimitiveType::TriangleStrip: return MTLPrimitiveTypeTriangleStrip;
        // Metal không có Fan/Patches trong drawPrimitives thường:
        // Fan được expand ở EmitDraw khi đi đường GPU (M5b); Patches đi drawPatches.
        // Default ở đây chỉ là lưới an toàn cho trace-encoder (không encode GPU).
        default: return MTLPrimitiveTypeTriangle;
    }
}

class AppleBuffer : public IBuffer {
public:
    explicit AppleBuffer(id<MTLBuffer> b) : buf_(b) {}
    void* contents() override { return [buf_ contents]; }
    const void* contents() const override { return [buf_ contents]; }
    size_t length() const override { return [buf_ length]; }
    void didModifyRange(size_t off, size_t len) override {
#if TARGET_OS_OSX
        // MTLStorageModeManaged + didModifyRange chỉ tồn tại trên macOS.
        // iOS unified memory: Shared luôn đồng bộ, không cần gọi.
        if ([buf_ storageMode] == MTLStorageModeManaged)
            [buf_ didModifyRange:NSMakeRange(off, len)];
#else
        (void)off; (void)len;
#endif
    }
    id<MTLBuffer> get() const { return buf_; }
private:
    id<MTLBuffer> buf_;
};

// Tập depth texture đã qua first-clear (per-texture, sống theo device +
// mọi AppleTexture depth còn giữ ref → không UAF, không leak cross-test).
struct DepthInitSet {
    std::mutex mu;
    std::set<void*> inited;
};

class AppleTexture : public ITexture {
public:
    AppleTexture(id<MTLTexture> t, uint32_t w, uint32_t h, PixelFormat f, uint32_t d = 1,
                 bool compressed = false)
        : tex_(t), w_(w), h_(h), f_(f), d_(d), compressed_(compressed) {}
    // Depth Private khởi đầu rác: device nhớ texture nào đã init (per-texture,
    // không per-wrapper — wrapper tạo mới mỗi draw nên flag trên wrapper sai
    // thành force-clear mọi encoder mới = mất depth giữa frame = X-RAY).
    // Giữ shared_ptr tới set để an toàn teardown (device có thể chết trước).
    ~AppleTexture() {
        if (depthInitSet_ && tex_) {
            std::lock_guard<std::mutex> l(depthInitSet_->mu);
            depthInitSet_->inited.erase((__bridge void*)tex_);
        }
    }
    void trackDepthInit(std::shared_ptr<struct DepthInitSet> s) { depthInitSet_ = s; }
    // GPU blit/full-define đã ghi nội dung depth hợp lệ: lần dùng depth attachment
    // kế tiếp phải LOAD (không first-clear) — nếu không nội dung vừa copy bị xóa
    // (Iris copyPreTranslucentDepth/handDepth: copy depth rồi render depth-test).
    void markDepthInited() override {
        if (!depthInitSet_ || !tex_) return;
        std::lock_guard<std::mutex> l(depthInitSet_->mu);
        depthInitSet_->inited.insert((__bridge void*)tex_);
    }
    uint32_t width() const override { return w_; }
    uint32_t height() const override { return h_; }
    uint32_t depth() const override { return d_; }
    PixelFormat pixelFormat() const override { return f_; }
    // Texture nén: GL layer cần biết để không upload kiểu texel thường.
    bool isCompressed() const override { return compressed_; }
    uint32_t levelCount() const override {
        @try { return (uint32_t)[tex_ mipmapLevelCount]; } @catch (NSException*) { return 1; }
    }
    uint32_t attachmentSlice() const override { return slice_; }
    uint32_t attachmentLevel() const override { return level_; }
    id<MTLTexture> get() const { return tex_; }
    // Shared-storage CPU upload (replaceRegion) KHÔNG xếp hàng trên
    // MTLCommandQueue: nếu CB GPU đang bay ghi vào cùng texture (vd blit
    // promote mip chain copy level0 cũ→mới) chạy SAU lần ghi CPU thì nó đè
    // nội dung vừa upload bằng dữ liệu cũ (A11: frame texture 16x16 2 level
    // của MC 1.21.11 bị zero → nước/kelp biến mất khỏi atlas). Ghi nhận CB
    // ghi gần nhất trên wrapper này; upload Shared phải chờ đúng CB đó.
    void noteGpuWrite(id<MTLCommandBuffer> cb) { if (cb) pendingGpuWrite_ = cb; }
    void waitPendingGpuWrite() {
        if (!pendingGpuWrite_) return;
        @try {
            if ([pendingGpuWrite_ status] != MTLCommandBufferStatusCompleted)
                [pendingGpuWrite_ waitUntilCompleted];
        } @catch (NSException*) {
        }
        pendingGpuWrite_ = nil;
    }
    // EXT_texture_swizzle: view MTLTextureSwizzle (chỉ đúng trên texture —
    // MTLColorSwizzle/rgbaSwizzle trên sampler KHÔNG tồn tại trong SDK).
    // tex_ bất biến trong suốt đời wrapper → view cache an toàn; texture
    // re-upload tạo wrapper MỚI → cache mới tự sạch.
    std::shared_ptr<ITexture> swizzledView(uint8_t r, uint8_t g, uint8_t b,
                                           uint8_t a) override {
        if (r == 2 && g == 3 && b == 4 && a == 5) return nullptr; // identity
        if (!tex_) return nullptr;
        uint32_t key = (uint32_t)r | ((uint32_t)g << 4) | ((uint32_t)b << 8) |
                       ((uint32_t)a << 12);
        auto it = swzCache_.find(key);
        if (it != swzCache_.end()) return it->second;
        @try {
            uint32_t lv = (uint32_t)[tex_ mipmapLevelCount];
            uint32_t sl = (uint32_t)[tex_ arrayLength];
            if (!lv || !sl) return nullptr;
            MTLTextureSwizzleChannels s = {SwzOf(r), SwzOf(g), SwzOf(b), SwzOf(a)};
            id<MTLTexture> v =
                [tex_ newTextureViewWithPixelFormat:[tex_ pixelFormat]
                                       textureType:[tex_ textureType]
                                            levels:NSMakeRange(0, lv)
                                            slices:NSMakeRange(0, sl)
                                           swizzle:s];
            if (!v) return nullptr;
            auto p = std::make_shared<AppleTexture>(v, w_, h_, f_);
            p->trackDepthInit(depthInitSet_);
            swzCache_[key] = p;
            return p;
        } @catch (NSException*) {
            return nullptr;
        }
    }
private:
    static MTLTextureSwizzle SwzOf(uint8_t c) {
        switch (c) {
            case 0: return MTLTextureSwizzleZero;
            case 1: return MTLTextureSwizzleOne;
            case 3: return MTLTextureSwizzleGreen;
            case 4: return MTLTextureSwizzleBlue;
            case 5: return MTLTextureSwizzleAlpha;
            default: return MTLTextureSwizzleRed; // 2 = Red
        }
    }
    id<MTLTexture> tex_;
    uint32_t w_, h_;
    uint32_t d_ = 1;
    uint32_t level_ = 0;
    uint32_t slice_ = 0;
    PixelFormat f_;
    bool compressed_ = false;
    std::shared_ptr<struct DepthInitSet> depthInitSet_;
    id<MTLCommandBuffer> pendingGpuWrite_ = nil;
    std::unordered_map<uint32_t, std::shared_ptr<AppleTexture>> swzCache_;
    // P10 ARB_texture_view: Metal texture view chia sẻ storage (mip/slice/format).
    std::shared_ptr<ITexture> textureView(PixelFormat fmt, uint32_t baseLevel,
                                          uint32_t levelCount, uint32_t baseSlice,
                                          uint32_t sliceCount) override {
        if (!tex_) return nullptr;
        @try {
            MTLPixelFormat mfmt = ToMTL(fmt);
            // Giữ textureType gốc (2D/Array/Cube — view không đổi target ở đây;
            // target convert phức tạp, giữ nguyên để an toàn).
            MTLTextureType ttype = [tex_ textureType];
            id<MTLTexture> v =
                [tex_ newTextureViewWithPixelFormat:mfmt
                                       textureType:ttype
                                            levels:NSMakeRange(baseLevel, levelCount)
                                            slices:NSMakeRange(baseSlice, sliceCount)];
            if (!v) return nullptr;
            // Kích thước view = mip baseLevel của gốc (w>>baseLevel).
            uint32_t vw = w_ >> baseLevel, vh = h_ >> baseLevel;
            if (!vw) vw = 1; if (!vh) vh = 1;
            auto p = std::make_shared<AppleTexture>(v, vw, vh, fmt);
            p->trackDepthInit(depthInitSet_);
            return p;
        } @catch (NSException*) {
            return nullptr; // format incompatible → caller fallback share base
        }
    }
    // View 2D của một layer/face/slice cho FBO attachment. Chỉ texture 3D,
    // 2D array/cube mới có layer; 2D thường trả nullptr (dùng base).
    std::shared_ptr<ITexture> textureLayerView(uint32_t level, uint32_t layer) override {
        if (!tex_) return nullptr;
        @try {
            MTLTextureType src = [tex_ textureType];
            // Metal không cho view 3D → 2D/2DArray (validation assert trên macOS
            // 26). Render pass vẫn nhận 3D trực tiếp qua depthPlane — wrapper giữ
            // nguyên texture, chỉ đánh dấu slice/level cho encoder.
            if (src == MTLTextureType3D) {
                if (layer >= d_) return nullptr;
                uint32_t vw = w_ >> level, vh = h_ >> level;
                if (!vw) vw = 1; if (!vh) vh = 1;
                auto p = std::make_shared<AppleTexture>(tex_, vw, vh, f_, 1);
                p->level_ = level;
                p->slice_ = layer;
                p->trackDepthInit(depthInitSet_);
                return p;
            }
            if (src != MTLTextureType2DArray &&
                src != MTLTextureTypeCube && src != MTLTextureTypeCubeArray)
                return nullptr;
            id<MTLTexture> v =
                [tex_ newTextureViewWithPixelFormat:[tex_ pixelFormat]
                                       textureType:MTLTextureType2D
                                            levels:NSMakeRange(level, 1)
                                            slices:NSMakeRange(layer, 1)];
            if (!v) return nullptr;
            uint32_t vw = w_ >> level, vh = h_ >> level;
            if (!vw) vw = 1; if (!vh) vh = 1;
            auto p = std::make_shared<AppleTexture>(v, vw, vh, f_);
            p->trackDepthInit(depthInitSet_);
            return p;
        } @catch (NSException*) {
            return nullptr;
        }
    }
};

// Serial toàn cục: mỗi AppleLibrary sinh 1 số thứ tự duy nhất. Dùng làm
// identity cho cache pipeline — xem ILibrary::identity() (giải thích vì sao
// KHÔNG dùng con trỏ: glLinkProgram giải phóng library cũ, allocator hay trả
// lại đúng địa chỉ cũ ⇒ cache trùng ⇒ dùng lại pipeline của shader cũ).
static std::atomic<uint64_t> gLibrarySerial{1};
// Serial từng AppleDevice (xem IDevice::deviceSerial). Bắt đầu từ 2:
// số 1 dành cho NullDevice để serial duy nhất trên toàn process.
static std::atomic<uint64_t> gDeviceSerial{2};

class AppleLibrary : public ILibrary {
public:
    explicit AppleLibrary(id<MTLLibrary> l)
        : lib_(l), serial_(gLibrarySerial.fetch_add(1, std::memory_order_relaxed)) {}
    id<MTLLibrary> get() const { return lib_; }
    uint64_t identity() const override { return serial_; }
private:
    id<MTLLibrary> lib_;
    uint64_t serial_;
};

class ApplePipeline : public IRenderPipeline {
public:
    explicit ApplePipeline(id<MTLRenderPipelineState> p, bool depth = false,
                           bool stencil = false)
        : pso_(p), hasDepth_(depth), hasStencil_(stencil) {}
    id<MTLRenderPipelineState> get() const { return pso_; }
    // Pipeline có depthAttachmentPixelFormat không? Pass phải khớp (TBDR strict).
    bool hasDepth() const { return hasDepth_; }
    bool hasStencil() const { return hasStencil_; }
    uint64_t nativeHandle() const override { return (uint64_t)(__bridge void*)pso_; }
private:
    id<MTLRenderPipelineState> pso_;
    bool hasDepth_;
    bool hasStencil_;
};

class AppleSampler : public ISamplerState {
public:
    explicit AppleSampler(id<MTLSamplerState> s) : samp_(s) {}
    id<MTLSamplerState> get() const { return samp_; }
private:
    id<MTLSamplerState> samp_;
};

class AppleDepthStencil : public IDepthStencilState {
public:
    explicit AppleDepthStencil(id<MTLDepthStencilState> s) : ds_(s) {}
    id<MTLDepthStencilState> get() const { return ds_; }
private:
    id<MTLDepthStencilState> ds_;
};

class AppleComputePipeline : public IComputePipeline {
public:
    explicit AppleComputePipeline(id<MTLComputePipelineState> p) : pso_(p) {}
    id<MTLComputePipelineState> get() const { return pso_; }
private:
    id<MTLComputePipelineState> pso_;
};

// Ngữ cảnh CB gần nhất + cờ fault dùng chung cho compute/render CB.
struct SharedDiag {
    std::mutex mu;
    std::string lastCtx;
    bool firstErrLogged = false;
    int faultLogs = 0;
};

class AppleComputeEncoder : public IComputeEncoder {
public:
    AppleComputeEncoder(id<MTLCommandBuffer> cb, LogFn log,
                        std::shared_ptr<SharedDiag> diag)
        : cb_(cb), log_(std::move(log)), diag_(std::move(diag)) {
        enc_ = cb ? [cb computeCommandEncoder] : nil;
    }
    // Encoder bị huỷ khi chưa endEncoding → Metal abort "released without
    // endEncoding". Tự kết thúc tại đây (CHỈ endEncoding, không commit —
    // việc commit thuộc về caller/device như đường thường).
    ~AppleComputeEncoder() {
        if (!ended_ && !committed_ && enc_) {
            @try { [enc_ endEncoding]; } @catch (NSException*) {}
            ended_ = true;
            enc_ = nil;
        }
    }
    void setPipeline(IComputePipeline* p) override {
        if (!enc_ || !p) return;
        AppleComputePipeline* ap = dynamic_cast<AppleComputePipeline*>(p);
        if (!ap) return;
        [enc_ setComputePipelineState:ap->get()];
    }
    void setTexture(ITexture* t, uint32_t idx) override {
        if (!enc_ || !t) return;
        AppleTexture* at = dynamic_cast<AppleTexture*>(t);
        if (!at) return;
        [enc_ setTexture:at->get() atIndex:idx];
    }
    void setSamplerState(ISamplerState* s, uint32_t idx) override {
        if (!enc_ || !s) return;
        AppleSampler* as = dynamic_cast<AppleSampler*>(s);
        if (!as) return;
        [enc_ setSamplerState:as->get() atIndex:idx];
    }
    void setBuffer(IBuffer* b, uint32_t idx) override {
        if (!enc_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        [enc_ setBuffer:ab->get() offset:0 atIndex:idx];
    }
    // P9: offset cho atomic counter (layout(offset) trong buffer).
    void setBuffer(IBuffer* b, uint32_t idx, size_t offset) override {
        if (!enc_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        [enc_ setBuffer:ab->get() offset:(NSUInteger)offset atIndex:idx];
    }
    void dispatch2D(uint32_t w, uint32_t h) override {
        if (!enc_) return;
        MTLSize grid = {(NSUInteger)(w ? w : 1), (NSUInteger)(h ? h : 1), 1};
        MTLSize tg = {8, 8, 1};
        [enc_ dispatchThreads:grid threadsPerThreadgroup:tg];
    }
    // P6f: threadsPerThreadgroup từ layout(local_size_x/y/z) của compute shader.
    void dispatch3D(uint32_t gx, uint32_t gy, uint32_t gz,
                    uint32_t tx, uint32_t ty, uint32_t tz) override {
        if (!enc_) return;
        MTLSize grid = {(NSUInteger)(gx ? gx : 1), (NSUInteger)(gy ? gy : 1), (NSUInteger)(gz ? gz : 1)};
        MTLSize tg = {(NSUInteger)(tx ? tx : 1), (NSUInteger)(ty ? ty : 1), (NSUInteger)(tz ? tz : 1)};
        [enc_ dispatchThreads:grid threadsPerThreadgroup:tg];
    }
    void dispatchGroups3D(uint32_t gx, uint32_t gy, uint32_t gz,
                          uint32_t tx, uint32_t ty, uint32_t tz) override {
        if (!enc_) return;
        MTLSize groups = {(NSUInteger)(gx ? gx : 1), (NSUInteger)(gy ? gy : 1), (NSUInteger)(gz ? gz : 1)};
        MTLSize tg = {(NSUInteger)(tx ? tx : 1), (NSUInteger)(ty ? ty : 1), (NSUInteger)(tz ? tz : 1)};
        [enc_ dispatchThreadgroups:groups threadsPerThreadgroup:tg];
    }
    // P1 glDispatchComputeIndirect: num_workgroups đọc từ GPU buffer lúc GPU
    // execute (GL ≡ MTLDispatchThreadgroupsIndirectArguments — cùng layout
    // 3×uint32). Zero count do GPU quyết định (shader pack cull → 0) — Metal
    // không validate nội dung indirect buffer nên pass-through hợp lệ.
    void dispatchThreadgroupsIndirect(IBuffer* b, size_t offset,
                                      uint32_t tx, uint32_t ty, uint32_t tz) override {
        if (!enc_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        MTLSize tg = {(NSUInteger)(tx ? tx : 1), (NSUInteger)(ty ? ty : 1), (NSUInteger)(tz ? tz : 1)};
        [enc_ dispatchThreadgroupsWithIndirectBuffer:ab->get()
                              indirectBufferOffset:(NSUInteger)offset
                             threadsPerThreadgroup:tg];
    }
    // P1 deferred: in-flight tracking (ThrottleGpu + staging hazard) cần thấy CB
    // compute như CB render.
    void setCounters(std::shared_ptr<std::atomic<uint64_t>> committed,
                     std::shared_ptr<std::atomic<uint64_t>> completed) {
        countCommitted_ = committed;
        countCompleted_ = completed;
    }
    // Device báo "CB này vừa commit" → mốc thời gian GPU cho GL_TIME_ELAPSED.
    void setCommitObserver(std::function<void(void*)> obs) override {
        commitObs_ = std::move(obs);
    }
    void endEncodingNoCommit() override {
        if (!enc_) { ended_ = true; return; }
        [enc_ endEncoding];
        ended_ = true;
        enc_ = nil;
    }
    void commitNoWait() override {
        if (!cb_ || committed_) return;
        if (countCompleted_) {
            auto done = countCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb_ addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        if (countCommitted_) countCommitted_->fetch_add(1, std::memory_order_relaxed);
        // Compute CB cũng phải log fault: nếu compute hỏng, các render CB sau
        // chỉ thấy status=5 "prior errors" và che mất nguyên nhân gốc.
        if (log_) {
            LogFn log = log_;
            std::shared_ptr<SharedDiag> diag = diag_;
            std::string commitCtx;
            if (diag) {
                std::lock_guard<std::mutex> l(diag->mu);
                commitCtx = diag->lastCtx;
            }
            [cb_ addCompletedHandler:^(id<MTLCommandBuffer> b) {
              if ([b status] != MTLCommandBufferStatusCompleted && log) {
                  bool first = false;
                  int n = 0;
                  if (diag) {
                      std::lock_guard<std::mutex> l(diag->mu);
                      first = !diag->firstErrLogged;
                      if (first) diag->firstErrLogged = true;
                      n = ++diag->faultLogs;
                  }
                  if (first || n <= 16 || (n % 120) == 0) {
                      std::string msg = std::string(first ? "[TGLMT] FIRST computeCB fault ctx={" : "[TGLMT] computeCB status=") +
                          (first ? commitCtx + "} status=" : "") +
                          std::to_string((long)[b status]) + " err=" +
                          ([[b error] localizedDescription] ? [[[b error] localizedDescription] UTF8String] : "?") +
                          " label=" + ([b label] ? [[b label] UTF8String] : "?");
                      log(msg);
                  }
              }
            }];
        }
        NoteInflightCB(cb_); // ThrottleGpu chờ CB này thay vì drain cả pipeline
        [cb_ commit];
        if (commitObs_) commitObs_((__bridge void*)cb_);
        committed_ = true;
    }
    bool endAndCommit() override {
        if (!enc_ || !cb_) return false;
        endEncodingNoCommit();
        commitNoWait();
        [cb_ waitUntilCompleted];
        return [cb_ status] == MTLCommandBufferStatusCompleted;
    }
private:
    id<MTLCommandBuffer> cb_;
    id<MTLComputeCommandEncoder> enc_;
    std::function<void(void*)> commitObs_; // báo device CB vừa commit
    LogFn log_;
    std::shared_ptr<SharedDiag> diag_;
    std::shared_ptr<std::atomic<uint64_t>> countCommitted_, countCompleted_;
    bool committed_ = false;
    bool ended_ = false;
};

// Render target đầy đủ: color (+resolve khi MSAA) + depth tùy chọn.
// readback luôn đọc từ resolve/color Shared (không đọc MSAA/Private trực tiếp).
class AppleTarget : public IRenderTarget {
public:
    AppleTarget(id<MTLTexture> color, PixelFormat fmt, id<MTLTexture> resolve,
                id<MTLTexture> depth, uint32_t w, uint32_t h, bool msaa,
                bool depthFirstClear, uint32_t samples = 1, id<MTLTexture> stencil = nil)
        : color_(color), resolve_(resolve ? resolve : color), depth_(depth),
          stencil_(stencil), w_(w), h_(h), msaa_(msaa),
          depthFirstClear_(depthFirstClear), samples_(samples) {
        colors_[0] = color;
        resolves_[0] = resolve_ ? resolve_ : color;
        fmts_[0] = fmt;
        nColors_ = 1;
        if (color_) colorTex_[0] = std::make_shared<AppleTexture>(color_, w, h, fmt);
        if (resolve_) resolveTex_ = std::make_shared<AppleTexture>(resolve_, w, h, fmt);
    }
    // MRT: colors[i] theo slot glDrawBuffers (nullptr = slot rỗng/GL_NONE).
    AppleTarget(id<MTLTexture> const* colors, const PixelFormat* fmts, uint32_t nColors,
                id<MTLTexture> depth, uint32_t w, uint32_t h, bool depthFirstClear,
                id<MTLTexture> stencil = nil)
        : depth_(depth), stencil_(stencil), w_(w), h_(h), msaa_(false),
          depthFirstClear_(depthFirstClear), samples_(1) {
        if (nColors > 8) nColors = 8;
        nColors_ = nColors ? nColors : 1;
        for (uint32_t i = 0; i < nColors_; ++i) {
            colors_[i] = colors[i];
            resolves_[i] = colors[i];
            fmts_[i] = fmts[i];
        }
        color_ = colors_[0];
        resolve_ = resolves_[0] ? resolves_[0] : color_;
        for (uint32_t i = 0; i < nColors_; ++i)
            if (colors_[i]) colorTex_[i] = std::make_shared<AppleTexture>(colors_[i], w, h, fmts_[i]);
    }
    PixelFormat pixelFormat() const override { return fmts_[0]; }
    uint32_t width() const override { return w_; }
    uint32_t height() const override { return h_; }
    bool readback(void* dst, size_t bpr) override {
        id<MTLTexture> rd = resolve();
        if (!dst || !rd) return false;
        @try {
            MTLTextureType tt = [rd textureType];
            if (tt == MTLTextureType3D) {
                [rd getBytes:dst bytesPerRow:bpr bytesPerImage:bpr * h_
                   fromRegion:MTLRegionMake3D(0, 0, slices_[0], w_, h_, 1)
                  mipmapLevel:levels_[0] slice:0];
            } else if (tt == MTLTextureType2DArray) {
                [rd getBytes:dst bytesPerRow:bpr bytesPerImage:bpr * h_
                   fromRegion:MTLRegionMake2D(0, 0, w_, h_)
                  mipmapLevel:levels_[0] slice:slices_[0]];
            } else {
                [rd getBytes:dst bytesPerRow:bpr
                   fromRegion:MTLRegionMake2D(0, 0, w_, h_) mipmapLevel:levels_[0]];
            }
        } @catch (NSException*) { return false; }
        return true;
    }
    id<MTLTexture> color() const { return color_; }
    id<MTLTexture> color(uint32_t i) const { return i < 8 ? colors_[i] : nil; }
    id<MTLTexture> resolve(uint32_t i) const { return i < 8 ? resolves_[i] : nil; }
    PixelFormat pixelFormat(uint32_t i) const { return i < 8 ? fmts_[i] : PixelFormat::Invalid; }
    uint32_t colorCount() const override { return nColors_; }
    id<MTLTexture> forSlot(uint32_t i) const { return i < 8 ? resolves_[i] : nil; }
    id<MTLTexture> resolve() const { return resolve_; }
    id<MTLTexture> depth() const { return depth_; }
    bool isMSAA() const { return msaa_; }
    bool hasDepth() const override { return depth_ != nil; }
    bool hasStencil() const override { return stencil_ != nil; }
    id<MTLTexture> stencil() const { return stencil_; }
    uint32_t sampleCount() const override { return samples_; }
    void setColorAttachmentInfo(uint32_t slot, uint32_t level, uint32_t slice) {
        if (slot < 8) { levels_[slot] = level; slices_[slot] = slice; }
    }
    void setDepthAttachmentInfo(uint32_t level, uint32_t slice) {
        depthLevel_ = level; depthSlice_ = slice;
    }
    void setStencilAttachmentInfo(uint32_t level, uint32_t slice) {
        stencilLevel_ = level; stencilSlice_ = slice;
    }
    uint32_t colorLevel(uint32_t slot) const { return slot < 8 ? levels_[slot] : 0; }
    uint32_t colorSlice(uint32_t slot) const { return slot < 8 ? slices_[slot] : 0; }
    uint32_t depthLevel() const { return depthLevel_; }
    uint32_t depthSlice() const { return depthSlice_; }
    uint32_t stencilLevel() const { return stencilLevel_; }
    uint32_t stencilSlice() const { return stencilSlice_; }
    void setColorAttachmentLayer(uint32_t slot, uint32_t layer) override {
        if (slot < 8) slices_[slot] = layer;
    }
    void setDepthAttachmentLayer(uint32_t layer) override { depthSlice_ = layer; }
    void setSamplePositions(const float* xy, uint32_t count) override {
        customSamplePositions_.clear();
        if (!xy || count == 0 || count > 32) return;
        customSamplePositions_.reserve(count);
        for (uint32_t i = 0; i < count; ++i)
            customSamplePositions_.push_back(MTLSamplePositionMake(xy[2 * i], xy[2 * i + 1]));
    }
    bool hasCustomSamplePositions() const { return !customSamplePositions_.empty(); }
    const MTLSamplePosition* customSamplePositions() const {
        return customSamplePositions_.empty() ? nullptr : customSamplePositions_.data();
    }
    uint32_t customSamplePositionCount() const {
        return (uint32_t)customSamplePositions_.size();
    }
    ITexture* colorTexture(uint32_t slot = 0) override {
        return (slot < nColors_ && colors_[slot]) ? colorTex_[slot].get() : nullptr;
    }
    std::shared_ptr<ITexture> resolvedTexture() override { return resolveTex_; }
    // Depth Private khởi đầu rác → lần đầu dùng phải Clear (sau đó theo loadAction).
    bool takeDepthFirstClear() {
        bool r = depth_ && depthFirstClear_;
        depthFirstClear_ = false;
        return r;
    }
private:
    id<MTLTexture> colors_[8] = {};
    id<MTLTexture> resolves_[8] = {};
    std::shared_ptr<AppleTexture> colorTex_[8];
    PixelFormat fmts_[8] = {};
    uint32_t nColors_ = 0;
    id<MTLTexture> color_, resolve_, depth_, stencil_;
    uint32_t w_, h_;
    bool msaa_;
    bool depthFirstClear_ = true;
    uint32_t samples_ = 1;
    uint32_t levels_[8] = {};
    uint32_t slices_[8] = {};
    uint32_t depthLevel_ = 0, depthSlice_ = 0;
    uint32_t stencilLevel_ = 0, stencilSlice_ = 0;
    std::vector<MTLSamplePosition> customSamplePositions_;
    std::shared_ptr<AppleTexture> resolveTex_;
};

// Texture 3D làm FBO: attachment là chính MTLTextureType3D + depthPlane/level
// (Metal cấm view 2D từ 3D). Array/cube dùng view nên level/slice = 0.
static void SetAttachmentSlice(MTLRenderPassAttachmentDescriptor* a,
                               uint32_t level, uint32_t slice) {
    a.level = level;
    if (!a.texture) return;
    MTLTextureType tt = [a.texture textureType];
    if (tt == MTLTextureType3D)
        a.depthPlane = slice;
    else if (tt == MTLTextureType2DArray || tt == MTLTextureType2DMultisampleArray ||
             tt == MTLTextureTypeCube || tt == MTLTextureTypeCubeArray)
        a.slice = slice;
}
static void SetColorResolveSlice(MTLRenderPassColorAttachmentDescriptor* a,
                                 uint32_t level, uint32_t slice) {
    if (!a || !a.resolveTexture) return;
    a.resolveLevel = level;
    MTLTextureType rt = [a.resolveTexture textureType];
    if (rt == MTLTextureType3D)
        a.resolveDepthPlane = slice;
    else if (rt == MTLTextureType2DArray)
        a.resolveSlice = slice;
}

static void ApplyAttachmentPlanes(MTLRenderPassDescriptor* rp, AppleTarget* at) {
    if (!rp || !at) return;
    for (uint32_t i = 0; i < at->colorCount() && i < 8; ++i) {
        SetAttachmentSlice(rp.colorAttachments[i], at->colorLevel(i), at->colorSlice(i));
        SetColorResolveSlice(rp.colorAttachments[i], at->colorLevel(i), at->colorSlice(i));
    }
    if (at->depth())
        SetAttachmentSlice(rp.depthAttachment, at->depthLevel(), at->depthSlice());
    if (at->stencil())
        SetAttachmentSlice(rp.stencilAttachment, at->stencilLevel(), at->stencilSlice());
}

// ARB_sample_locations: MTLRenderPassDescriptor.setSamplePositions phải gọi
// trước renderCommandEncoderWithDescriptor. Chỉ có hiệu lực khi MSAA >1.
static void ApplySamplePositions(MTLRenderPassDescriptor* rp, AppleTarget* at) {
    if (!rp || !at || at->sampleCount() <= 1 || !at->hasCustomSamplePositions()) return;
    if (@available(macOS 10.13, iOS 11.0, *))
        [rp setSamplePositions:at->customSamplePositions()
                         count:at->customSamplePositionCount()];
}

// Tracer cho đường GL dispatch cũ (giữ trace như Null, không encode GPU).
class TraceEncoder : public IEncoder {
public:
    explicit TraceEncoder(std::vector<DrawTrace>& t) : trace_(t) {}
    void setViewport(const Viewport&) override {}
    void drawPrimitives(PrimitiveType t, uint32_t s, uint32_t c, uint32_t inst) override {
        trace_.push_back({t, c, inst, false, s});
    }
    void drawIndexed(PrimitiveType t, uint32_t c, IndexType, IBuffer*, size_t, uint32_t inst) override {
        trace_.push_back({t, c, inst, true, 0});
    }
    void setVertexBuffer(IBuffer*, size_t, uint32_t) override {}
    void endEncoding() override {}
private:
    std::vector<DrawTrace>& trace_;
};

class AppleRenderEncoder : public IRenderEncoder {
public:
    AppleRenderEncoder(id<MTLCommandBuffer> cb, id<MTLRenderCommandEncoder> enc,
                       id<MTLTexture> target, LogFn log = nullptr,
                       std::shared_ptr<SharedDiag> diag = nullptr,
                       std::shared_ptr<std::atomic<uint64_t>> committed = nullptr,
                       std::shared_ptr<std::atomic<uint64_t>> completed = nullptr,
                       bool ownCB = true)
        : cb_(cb), enc_(enc), target_(target), log_(log), diag_(diag),
          countCommitted_(committed), countCompleted_(completed), ok_(cb && enc),
          ownCB_(ownCB) {
        // Occlusion query: Metal chỉ đếm được SỐ sample (mode Counting) trên
        // GPU family Apple3+ (Metal feature set tables). GPU cũ chỉ có Boolean.
        // `@available` phải là GUARD của khối if (không được dùng như một
        // biểu thức trong &&) — nếu không clang báo
        // -Wunsupported-availability-guard.
        if (@available(macOS 10.15, iOS 13.0, *)) {
            if (cb) visCounting_ = [cb.device supportsFamily:MTLGPUFamilyApple3];
        }
    }
    // Encoder bị huỷ khi chưa endEncoding → Metal abort. Tự kết thúc tại đây
    // (CHỈ endEncoding, không commit — caller/device sở hữu việc commit như
    // đường thường; clear-batch dùng chung CB vẫn được flushClearBatch commit).
    ~AppleRenderEncoder() {
        if (!ended_ && enc_) {
            @try { [enc_ endEncoding]; } @catch (NSException*) {}
            ended_ = true;
            enc_ = nil;
        }
        NotifyEndOnce(); // encoder bị huỷ chưa end → device bớt đếm encoder đang mở
    }
    // Same-CB batching: device đếm encoder đang MỞ trên batch CB để không bao
    // giờ commit CB giữa chừng 1 encoder (commit khi encoder còn mở = Metal
    // validation abort). Callback bắn ĐÚNG 1 lần tại lần endEncoding đầu tiên
    // (endAndCommitNoWait / endAndCommit / huỷ object), chỉ gắn cho encoder
    // dùng chung batch CB (ownCB=false) — xem NewRenderEncoder.
    void setEndObserver(std::function<void()> f) { endObs_ = std::move(f); }
    // endAndCommit (bản CHỜ GPU) trên encoder dùng chung batch: nhờ device
    // flush batch CB (commit + observer đóng dấu) rồi chờ đúng CB đó, giữ
    // hợp đồng "end + commit + wait" của IRenderEncoder cho người dùng trực
    // tiếp device (test/tess/GS) thay vì lặng lẽ chỉ endEncoding.
    void setBatchFlush(std::function<id<MTLCommandBuffer>()> f) { batchFlush_ = std::move(f); }
    void setVisibilitySlotProvider(std::function<uint64_t()> p) override {
        visSlotProvider_ = std::move(p);
    }
    // Device báo "CB này vừa commit" → device lấy mốc thời gian GPU cho
    // GL_TIME_ELAPSED (Metal chỉ có timestamp theo command buffer).
    void setCommitObserver(std::function<void(void*)> obs) override {
        commitObs_ = std::move(obs);
    }
    void setViewport(const Viewport& vp) override {
        if (!ok_) return;
        MTLViewport m = {vp.x, vp.y, vp.w, vp.h, vp.n, vp.f};
        [enc_ setViewport:m];
    }
    void setVertexBuffer(IBuffer* b, size_t off, uint32_t idx) override {
        if (!ok_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        [enc_ setVertexBuffer:ab->get() offset:off atIndex:idx];
    }
    void setPipeline(IRenderPipeline* p) override {
        if (!ok_ || !p) return;
        ApplePipeline* ap = dynamic_cast<ApplePipeline*>(p);
        if (!ap || !ap->get()) return;
        [enc_ setRenderPipelineState:ap->get()];
    }
    void drawPrimitives(PrimitiveType t, uint32_t start, uint32_t count, uint32_t inst) override {
        if (!ok_) { ok_ = false; return; }
        if (inst <= 1) [enc_ drawPrimitives:ToMTLPrim(t) vertexStart:start vertexCount:count];
        else [enc_ drawPrimitives:ToMTLPrim(t) vertexStart:start vertexCount:count instanceCount:inst];
    }
    void drawIndexed(PrimitiveType t, uint32_t count, IndexType it, IBuffer* ib, size_t off, uint32_t inst) override {
        if (!ok_ || !ib) { ok_ = false; return; }
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(ib);
        if (!ab) { ok_ = false; return; }
        MTLIndexType m = (it == IndexType::UInt16) ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32;
        if (inst <= 1) [enc_ drawIndexedPrimitives:ToMTLPrim(t) indexCount:count indexType:m
                        indexBuffer:ab->get() indexBufferOffset:off];
        else [enc_ drawIndexedPrimitives:ToMTLPrim(t) indexCount:count indexType:m
              indexBuffer:ab->get() indexBufferOffset:off instanceCount:inst];
    }
    void drawPrimitivesBaseInstance(PrimitiveType t, uint32_t start, uint32_t count,
                                    uint32_t inst, uint32_t baseInstance) override {
        if (!ok_) { ok_ = false; return; }
        [enc_ drawPrimitives:ToMTLPrim(t) vertexStart:start vertexCount:count
               instanceCount:(inst ? inst : 1) baseInstance:baseInstance];
    }
    void drawIndexedBaseInstance(PrimitiveType t, uint32_t count, IndexType it, IBuffer* ib,
                                 size_t off, uint32_t inst, uint32_t baseInstance) override {
        if (!ok_ || !ib) { ok_ = false; return; }
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(ib);
        if (!ab) { ok_ = false; return; }
        MTLIndexType m = (it == IndexType::UInt16) ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32;
        [enc_ drawIndexedPrimitives:ToMTLPrim(t) indexCount:count indexType:m
                        indexBuffer:ab->get() indexBufferOffset:off
                      instanceCount:(inst ? inst : 1) baseVertex:0 baseInstance:baseInstance];
    }
    void setTessellationFactorBuffer(IBuffer* b, size_t off, size_t stride) override {
        if (!ok_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        [enc_ setTessellationFactorBuffer:ab->get() offset:off instanceStride:stride];
    }
    void drawPatches(uint32_t controlPoints, uint32_t patchStart, uint32_t patchCount) override {
        if (!ok_) return;
        [enc_ drawPatches:(NSUInteger)controlPoints patchStart:(NSUInteger)patchStart
               patchCount:(NSUInteger)patchCount patchIndexBuffer:nil patchIndexBufferOffset:0
               instanceCount:1 baseInstance:0];
    }
    void drawMesh(uint32_t groups) override {
        if (!ok_) return;
        // drawMeshThreadgroups cần macOS 13+/iOS 16+ — gate runtime, OS cũ fail mềm.
        SEL sel = @selector(drawMeshThreadgroups:threadsPerObjectThreadgroup:threadsPerMeshThreadgroup:);
        if (![enc_ respondsToSelector:sel]) { ok_ = false; return; }
        MTLSize g = {(NSUInteger)(groups ? groups : 1), 1, 1};
        MTLSize t = {1, 1, 1};
        [enc_ drawMeshThreadgroups:g threadsPerObjectThreadgroup:t threadsPerMeshThreadgroup:t];
    }
    void setTriangleFillModeLines(bool lines) override {
        if (!ok_) return;
        [enc_ setTriangleFillMode:lines ? MTLTriangleFillModeLines : MTLTriangleFillModeFill];
    }
    void setScissorRect(const ScissorRect& r) override {
        if (!ok_) return;
        MTLScissorRect m = {(NSUInteger)r.x, (NSUInteger)r.y, (NSUInteger)r.w, (NSUInteger)r.h};
        [enc_ setScissorRect:m];
    }
    void setDepthStencilState(IDepthStencilState* s) override {
        if (!ok_ || !s) return;
        AppleDepthStencil* ad = dynamic_cast<AppleDepthStencil*>(s);
        if (!ad) return;
        [enc_ setDepthStencilState:ad->get()];
    }
    void setStencilReference(int front, int back) override {
        if (!ok_) return;
        stencilFront_ = front;
        stencilBack_ = back;
        [enc_ setStencilFrontReferenceValue:(uint32_t)front
                       backReferenceValue:(uint32_t)back];
    }
    void setFragmentTexture(ITexture* t, uint32_t idx) override {
        if (!ok_ || !t) return;
        AppleTexture* at = dynamic_cast<AppleTexture*>(t);
        if (!at) return;
        [enc_ setFragmentTexture:at->get() atIndex:idx];
    }
    void setFragmentSamplerState(ISamplerState* s, uint32_t idx) override {
        if (!ok_ || !s) return;
        AppleSampler* as = dynamic_cast<AppleSampler*>(s);
        if (!as) return;
        [enc_ setFragmentSamplerState:as->get() atIndex:idx];
    }
    void setVertexTexture(ITexture* t, uint32_t idx) override {
        if (!ok_ || !t) return;
        AppleTexture* at = dynamic_cast<AppleTexture*>(t);
        if (!at) return;
        [enc_ setVertexTexture:at->get() atIndex:idx];
    }
    void setVertexSamplerState(ISamplerState* s, uint32_t idx) override {
        if (!ok_ || !s) return;
        AppleSampler* as = dynamic_cast<AppleSampler*>(s);
        if (!as) return;
        [enc_ setVertexSamplerState:as->get() atIndex:idx];
    }
    void setFragmentBuffer(IBuffer* b, size_t off, uint32_t idx) override {
        if (!ok_ || !b) return;
        AppleBuffer* ab = dynamic_cast<AppleBuffer*>(b);
        if (!ab) return;
        [enc_ setFragmentBuffer:ab->get() offset:off atIndex:idx];
    }
    void setFragmentBytes(const void* p, size_t n, uint32_t idx) override {
        if (!ok_ || !p || n == 0) return;
        [enc_ setFragmentBytes:p length:n atIndex:idx];
    }
    void setCullMode(bool enabled, uint32_t cullModeGL, uint32_t frontFaceGL) override {
        if (!ok_) return;
        if (!enabled) {
            [enc_ setCullMode:MTLCullModeNone];
            return;
        }
        [enc_ setCullMode:(cullModeGL == 0x0404) ? MTLCullModeFront : MTLCullModeBack];
        [enc_ setFrontFacingWinding:(frontFaceGL == 0x0900) ? MTLWindingClockwise
                                                           : MTLWindingCounterClockwise];
    }
    void setDepthClipMode(bool clamp) override {
        // GL_DEPTH_CLAMP (ARB_depth_clamp): clamp → depth vượt near/far không bị clip.
        if (!ok_) return;
        [enc_ setDepthClipMode:clamp ? MTLDepthClipModeClamp : MTLDepthClipModeClip];
    }
    void setBlendColor(float r, float g, float b, float a) override {
        if (!ok_) return;
        [enc_ setBlendColorRed:r green:g blue:b alpha:a];
    }
    void setDepthBias(float bias, float slopeScale, float clamp) override {
        // ARB_polygon_offset_clamp: Metal không có "depth bias clamp" ở descriptor,
        // nó nằm ngay trên encoder. Clamp == 0 theo convention Vulkan/Metal nghĩa là
        // KHÔNG clamp (khác GL: glPolygonOffset không có tham số clamp).
        if (!ok_) return;
        [enc_ setDepthBias:bias slopeScale:slopeScale clamp:clamp];
    }
    void setVisibilityResult(IBuffer* b, uint64_t off, bool enable) override {
        // Occlusion: buffer đã đính trên render pass descriptor (attachVis) —
        // encoder chỉ đổi MODE. enable=false → ModeDisabled.
        (void)b; // buffer luôn là device->visibilityBuffer(); mode quyết định ghi
        if (!ok_) return;
        if (!enable) {
            [enc_ setVisibilityResultMode:MTLVisibilityResultModeDisabled offset:0];
            return;
        }
        // Mỗi draw ghi 1 slot riêng (Metal ghi ĐÈ offset → nếu mọi draw dùng
        // chung 1 offset thì chỉ còn kết quả draw cuối, mất tổng của query).
        if (visSlotProvider_) off = visSlotProvider_();
        [enc_ setVisibilityResultMode:(visCounting_ ? MTLVisibilityResultModeCounting
                                                     : MTLVisibilityResultModeBoolean)
                               offset:off];
    }
    bool endAndCommitNoWait() override {
        if (!enc_ || !cb_) return false;
        [enc_ endEncoding];
        ended_ = true;
        enc_ = nil;
        NotifyEndOnce(); // batch CB hết encoder mở này (device được phép commit lại)
        // p7 + same-CB batching: encoder dùng chung command buffer
        // (ownCB_=false: clear-ONLY và render thường) — chỉ endEncoding,
        // KHÔNG commit. Device commit 1 lần cho cả batch (flushClearBatch)
        // → mỗi glClear/glDraw không còn tốn 1 MTLCommandBuffer riêng.
        if (!ownCB_) return ok_;
        // Đếm command buffer để Context biết còn frame nào đang bay (xem
        // setCommandBufferCounters). Handler gắn cho MỌI commit: một queue Metal
        // thực thi in-order nên completed là "đã xong tới đây". Không handler
        // thì không biết khi nào an toàn ghi lại shared memory → phải
        // commitAndWait mỗi frame (mất pipeline, +latency).
        if (countCompleted_) {
            auto done = countCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb_ addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        {
            // Chẩn đoán đen màn hình: GPU có thể error CB mà CPU không hay (A11).
            // Bắt fault ĐẦU TIÊN kèm ngữ cảnh draw (prog/vao).
            // (Ban submissions của iOS làm mọi CB sau đều status=5 "prior errors",
            // che mất nguyên nhân gốc.)
            // Bản cũ sample 1/120 → fault của bake encoder (hiếm, đúng cái cần)
            // gần như luôn lọt. Block rẻ (~13 commit/frame); chỉ log khi fault:
            // FIRST luôn log, sau đó cap 16 + 1/120 để không spam khi bị ban.
            if (log_) {
                LogFn log = log_;
                std::shared_ptr<SharedDiag> diag = diag_;
                [cb_ addCompletedHandler:^(id<MTLCommandBuffer> b) {
                  if ([b status] != MTLCommandBufferStatusCompleted && log) {
                      NSString* e = [[b error] localizedDescription];
                      std::string ctx;
                      bool first = false;
                      int n = 0;
                      if (diag) {
                          std::lock_guard<std::mutex> l(diag->mu);
                          ctx = diag->lastCtx;
                          first = !diag->firstErrLogged;
                          if (first) diag->firstErrLogged = true;
                          n = ++diag->faultLogs;
                      }
                      if (first || n <= 16 || (n % 120) == 0) {
                          std::string msg = std::string(first ? "[TGLMT] FIRST drawCB fault ctx={" : "[TGLMT] drawCB status=") +
                              (first ? ctx + "} status=" : "") +
                              std::to_string((long)[b status]) + " err=" +
                              (e ? [e UTF8String] : "?") +
                              " label=" + ([b label] ? [[b label] UTF8String] : "?");
                          log(msg);
                      }
                  }
                }];
            }
        }
        NoteCommit();
        [cb_ commit];
        if (commitObs_) commitObs_((__bridge void*)cb_);
        NoteInflightCB(cb_); // p6: ThrottleGpu chờ CB này thay vì drain cả pipeline
        return ok_;
    }
    void setCompletedCounter(std::shared_ptr<std::atomic<uint64_t>> c) { countCompleted_ = c; }
    void noteCommit() { NoteCommit(); }
    bool endAndCommit() override {
        if (!enc_ || !cb_) return false;
        [enc_ endEncoding];
        ended_ = true;
        enc_ = nil;
        NotifyEndOnce(); // batch CB hết encoder mở này trước khi flush bên dưới
        // Same-CB batching: encoder dùng chung CB (ownCB_=false) chưa tự
        // commit được, nhưng endAndCommit theo hợp đồng IRenderEncoder là
        // "end + commit + chờ GPU xong" (caller trực tiếp device — test,
        // tess, GS emulation — đọc texture ngay sau đó mà không qua Context
        // flush). Flush batch qua device (commit + observer đóng dấu) rồi
        // chờ đúng CB đó; macOS Managed phải synchronize TRƯỚC khi commit
        // như đường own-CB ở dưới.
        if (!ownCB_) {
            if (!batchFlush_) return ok_;
#if TARGET_OS_OSX
            if (target_) {
                id<MTLBlitCommandEncoder> blit = [cb_ blitCommandEncoder];
                if (blit) { [blit synchronizeResource:target_]; [blit endEncoding]; }
            }
#endif
            id<MTLCommandBuffer> flushed = batchFlush_();
            if (!flushed) return ok_; // batch đã được flush ở nơi khác / còn encoder mở khác
            [flushed waitUntilCompleted];
            return ok_ && [flushed status] == MTLCommandBufferStatusCompleted;
        }
#if TARGET_OS_OSX
        // macOS discrete GPU: bắt buộc synchronize trước khi CPU đọc Shared texture.
        // iOS/TVDR unified memory không có API này (không cần) → guard để biên dịch được cho iOS.
        id<MTLBlitCommandEncoder> blit = [cb_ blitCommandEncoder];
        if (blit && target_) { [blit synchronizeResource:target_]; [blit endEncoding]; }
#endif
        // Đếm như mọi đường commit khác (present/NoWait): thiếu handler thì
        // completed hụt so với committed → ThrottleGpu tưởng còn frame bay.
        if (countCompleted_) {
            auto done = countCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb_ addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        NoteCommit();
        [cb_ commit];
        if (commitObs_) commitObs_((__bridge void*)cb_);
        [cb_ waitUntilCompleted];
        return ok_ && [cb_ status] == MTLCommandBufferStatusCompleted;
    }
private:
    // Cache bind đã encode (xem setVertexBuffer). Sống theo encoder ⇒ tự đúng
    // với vòng đời state Metal (encoder mới → state rỗng).
    static constexpr uint32_t kBindSlots = 32;
    id<MTLBuffer> lastVertBuf_[kBindSlots] = {nil};
    size_t lastVertBufOff_[kBindSlots] = {0};
    id<MTLBuffer> lastFragBuf_[kBindSlots] = {nil};
    size_t lastFragBufOff_[kBindSlots] = {0};
    id<MTLTexture> lastVertTex_[kBindSlots] = {nil};
    id<MTLTexture> lastFragTex_[kBindSlots] = {nil};
    id<MTLSamplerState> lastVertSamp_[kBindSlots] = {nil};
    id<MTLSamplerState> lastFragSamp_[kBindSlots] = {nil};
    void NoteCommit() {
        if (countCommitted_) countCommitted_->fetch_add(1, std::memory_order_relaxed);
    }
    // Bắn end-observer đúng 1 lần (xem setEndObserver): move ra trước rồi gọi
    // để đường huỷ object / end lần 2 không trừ đếm trùng.
    void NotifyEndOnce() {
        if (endObs_) {
            auto f = std::move(endObs_);
            endObs_ = nullptr;
            f();
        }
    }
    id<MTLCommandBuffer> cb_;
    id<MTLRenderCommandEncoder> enc_;
    id<MTLTexture> target_;
    LogFn log_;
    std::shared_ptr<SharedDiag> diag_;
    std::shared_ptr<std::atomic<uint64_t>> countCommitted_, countCompleted_;
    bool ended_ = false;
    int stencilFront_ = 0, stencilBack_ = 0;
    bool ok_;
    bool ownCB_ = true; // false = encoder dùng chung CB batch (clear + render)
    std::function<void()> endObs_;                    // báo hết encoder mở (batch CB)
    std::function<id<MTLCommandBuffer>()> batchFlush_; // endAndCommit: flush+commit batch
    bool visCounting_ = false;               // Metal Counting mode (đếm số sample)
    std::function<uint64_t()> visSlotProvider_; // cấp slot visibility cho draw
    std::function<void(void*)> commitObs_;       // báo device CB vừa commit
};

// macOS Managed storage: sau replaceRegion, GPU copy KHÔNG tự cập nhật. Cách
// chuẩn để đẩy dữ liệu CPU lên GPU copy là blit từ staging buffer — KHÔNG dùng
// synchronizeResource: vì trên driver Intel một số máy nó chép ngược GPU copy
// (rỗng) đè lên CPU copy, làm texture mất nội dung NGẪU NHIÊN (~10% lần; đã tái
// hiện: post-sync getBytes và blit-readback đều 0x00000000 dù CPU copy = FF0000FF
// ngay trước sync). Helper uploadTexBytes kiểm soát toàn bộ dữ liệu nên tất định.

class AppleDevice : public IDevice {
public:
    explicit AppleDevice(id<MTLDevice> d, LogFn log)
        : dev_(d), queue_([d newCommandQueue]), log_(log),
          diag_(std::make_shared<SharedDiag>()) {
        // Metal Counting mode (đếm SỐ sample cho GL_SAMPLES_PASSED) chỉ có
        // trên GPU family Apple3+ (Metal feature set tables). GPU cũ chỉ có
        // Boolean → ANY_SAMPLES dùng được, SAMPLES_PASSED không có số.
        if (@available(macOS 10.15, iOS 13.0, *))
            visCounting_ = [dev_ supportsFamily:MTLGPUFamilyApple3];
    }
    uint32_t maxTessellationFactor() const override {
        NSUInteger m = 64;
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
        if (![dev_ supportsFamily:MTLGPUFamilyApple5]) m = 16;
#endif
        return (uint32_t)m;
    }
    void noteDrawContext(const std::string& s) override {
        if (!diag_) return;
        std::lock_guard<std::mutex> l(diag_->mu);
        diag_->lastCtx = s;
    }
    std::string name() const override {
        return std::string("TGLMT Apple (") +
            ([dev_.name UTF8String] ? [dev_.name UTF8String] : "MTLDevice") + ")";
    }
    std::string gpuModelName() const override {
        return dev_.name.UTF8String ? std::string(dev_.name.UTF8String) : std::string();
    }
    int metalFamilyTier() const override {
        // supportedFamily là bậc lũy tiến: family cao nhất được hỗ trợ = tầng
        // của device (A11 → Apple3). Enum mới hơn OS cũ trả NO an toàn.
        static const MTLGPUFamily kApple[] = {
            MTLGPUFamilyApple1, MTLGPUFamilyApple2, MTLGPUFamilyApple3,
            MTLGPUFamilyApple4, MTLGPUFamilyApple5, MTLGPUFamilyApple6,
            MTLGPUFamilyApple7, MTLGPUFamilyApple8,
        };
        for (int i = 7; i >= 0; --i)
            if ([dev_ supportsFamily:kApple[i]]) return i + 1;
        if (@available(macOS 10.15, iOS 13.0, *)) {
            if ([dev_ supportsFamily:MTLGPUFamilyMac2]) return 2;
            if ([dev_ supportsFamily:MTLGPUFamilyMac1]) return 1;
        }
        return 0;
    }
    std::string osVersionString() const override {
        NSOperatingSystemVersion v = [[NSProcessInfo processInfo] operatingSystemVersion];
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
        const char* os = "iOS";
#else
        const char* os = "macOS";
#endif
        char buf[64];
        snprintf(buf, sizeof(buf), "%s %lld.%lld.%lld", os,
                 (long long)v.majorVersion, (long long)v.minorVersion,
                 (long long)v.patchVersion);
        return std::string(buf);
    }
    bool isNull() const override { return false; }
    uint64_t deviceSerial() const override { return serial_; }
    size_t availableMemoryBytes() const override {
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
        return (size_t)os_proc_available_memory();
#else
        return (size_t)-1;
#endif
    }
    void getDefaultSamplePositions(uint32_t count, float* outXY) override {
        if (!outXY || !count || count > 32) return;
        if (@available(macOS 10.13, iOS 11.0, *)) {
            MTLSamplePosition p[32] = {};
            [dev_ getDefaultSamplePositions:p count:(NSUInteger)count];
            for (uint32_t i = 0; i < count; ++i) {
                outXY[2 * i] = p[i].x;
                outXY[2 * i + 1] = p[i].y;
            }
        }
    }
    bool supportsProgrammableSamplePositions() const override {
        if (@available(macOS 10.13, iOS 11.0, *))
            return [dev_ areProgrammableSamplePositionsSupported] ? true : false;
        return false;
    }
    std::shared_ptr<IBuffer> newBuffer(size_t n, StorageMode) override {
        id<MTLBuffer> b = [dev_ newBufferWithLength:(NSUInteger)(n ? n : 1)
                            options:MTLResourceStorageModeShared];
        if (b) NoteBigAlloc("buf", (uint64_t)n, (uint64_t)n);
        return b ? std::make_shared<AppleBuffer>(b) : nullptr;
    }
    std::shared_ptr<IBuffer> newBufferWithBytes(const void* p, size_t n, StorageMode) override {
        if (!p || !n) return newBuffer(n, StorageMode::Shared);
        id<MTLBuffer> b = [dev_ newBufferWithBytes:p length:(NSUInteger)n
                            options:MTLResourceStorageModeShared];
        if (b) NoteBigAlloc("buf", (uint64_t)n, (uint64_t)n);
        return b ? std::make_shared<AppleBuffer>(b) : nullptr;
    }
    // Occlusion ANY_SAMPLES: buffer visibility dùng chung, đính trên mọi render
    // pass descriptor (set được vì tạo trước encoder). Shared (unified memory)
    // để CPU đọc kết quả sau khi GPU xong.
    IBuffer* visibilityBuffer() override {
        if (!visWrap_) {
            NSUInteger len = 256 * 8; // 256 slot × 8 byte = 2KB
            id<MTLBuffer> b = [dev_ newBufferWithLength:len
                                options:MTLResourceStorageModeShared];
            if (!b) return nullptr;
            memset([b contents], 0, len);
            visWrap_ = std::make_shared<AppleBuffer>(b);
        }
        return visWrap_.get();
    }
    // Gắn visibility buffer lên render pass descriptor (phải trước khi tạo
    // encoder — Metal không setVisibilityResultBuffer trên encoder được).
    void attachVis(MTLRenderPassDescriptor* rp) {
        if (!rp || !visWrap_) return;
        rp.visibilityResultBuffer = visWrap_->get();
    }
    // ---- Occlusion query: bộ đếm slot + tổng số sample ----
    // Metal visibility buffer: mỗi draw ghi kết quả (số sample nếu Counting
    // mode, 0/1 nếu Boolean) vào offset của nó, GHI ĐÈ giá trị cũ → nếu mọi
    // draw trong query dùng chung offset thì chỉ còn draw cuối. TGLMT cấp mỗi
    // draw 1 slot riêng (vòng 256 slot) rồi CỘNG tổng → đúng nghĩa
    // GL_SAMPLES_PASSED (số sample pass depth test trong CẢ query).
    // Query > 256 draw thì slot bị dùng lại → tổng chỉ tính slot đang giữ
    // (thiếu draw cũ hơn) — giới hạn đã biết, ghi rõ trong log khi xảy ra.
    void beginVisibilityQuery(uint32_t queryId) override {
        visQueryId_ = queryId;
        visQuerySlots_[queryId].clear();
        // Giữ số query còn kết quả trong giới hạn (query cũ không ai đọc
        // nữa → bỏ để không phình bộ nhớ).
        while (visQuerySlots_.size() > 16) visQuerySlots_.erase(visQuerySlots_.begin());
    }
    uint64_t nextVisibilitySlot() {
        uint64_t slot = visNextSlot_;
        visNextSlot_ = (visNextSlot_ + 1) % kVisNumSlots;
        auto& list = visQuerySlots_[visQueryId_];
        bool dup = false;
        for (uint64_t s : list) { if (s == slot) { dup = true; break; } }
        if (!dup) list.push_back(slot);
        return slot * 8; // byte offset trong visibility buffer
    }
    uint64_t visibilitySampleTotal(uint32_t queryId) override {
        auto it = visQuerySlots_.find(queryId);
        if (it == visQuerySlots_.end()) return 0;
        IBuffer* vis = visibilityBuffer();
        if (!vis || !vis->contents()) return 0;
        const char* p = (const char*)vis->contents();
        uint64_t sum = 0;
        // Counting mode: mỗi slot = số sample của draw đó → tổng = số sample
        // của CẢ query. Boolean mode: mỗi slot = 0/1 → tổng = số draw có
        // fragment nhìn thấy (ANY_SAMPLES chỉ cần biết có > 0 hay không).
        for (uint64_t slot : it->second)
            sum += *(volatile uint64_t*)(p + slot * 8);
        return sum;
    }
    bool visibilityCountingSupported() const override { return visCounting_; }
    // Tạo encoder + gắp 2 hook: cấp slot visibility (mỗi draw 1 slot để cộng
    // dồn tổng số sample của query) và báo device khi CB commit (mốc thời gian
    // GPU cho GL_TIME_ELAPSED). `this` an toàn: Context giữ device lâu hơn
    // encoder (device khai báo trước pendingEncoder → hủy theo thứ tự ngược).
    std::shared_ptr<IRenderEncoder> NewRenderEncoder(id<MTLCommandBuffer> cb,
            id<MTLRenderCommandEncoder> enc, id<MTLTexture> target, bool ownCB = true) {
        auto e = std::make_shared<AppleRenderEncoder>(cb, enc, target, log_, diag_,
                                                      cbCommitted_, cbCompleted_, ownCB);
        e->setVisibilitySlotProvider([this]() { return nextVisibilitySlot(); });
        e->setCommitObserver([this](void* p) {
            RegisterCB((__bridge id<MTLCommandBuffer>)p);
        });
        // Same-CB batching: encoder dùng chung batch CB phải được đếm là
        // "đang mở" từ lúc tạo tới lần endEncoding đầu tiên, để
        // FlushClearBatchCB không bao giờ commit CB giữa chừng encoder.
        // `this` an toàn: Context giữ device lâu hơn encoder (xem ghi chú
        // đầu hàm — cùng pattern với commit observer ở trên).
        if (!ownCB && enc && cb) {
            ++batchOpenEnc_;
            e->setEndObserver([this]() {
                if (batchOpenEnc_ > 0) --batchOpenEnc_;
            });
            e->setBatchFlush([this]() -> id<MTLCommandBuffer> {
                return FlushClearBatchCB();
            });
        }
        return e;
    }
    // ---- Mốc thời gian GPU (GL_TIME_ELAPSED) ----
    // Metal chỉ có timestamp ở ranh giới command buffer (GPUStartTime/
    // GPUEndTime — macOS 10.15+/iOS 10.3+). Sổ dưới đây đánh số CB theo thứ tự
    // commit để GL lấy mốc "CB kết thúc lúc nào" → đo thời gian GPU.
    void RegisterCB(id<MTLCommandBuffer> cb) {
        if (!cb) return;
        ++gpuCbCount_;
        gpuCbs_.push_back(cb);
        while (gpuCbs_.size() > kGpuCbKeep) {
            gpuCbs_.erase(gpuCbs_.begin());
            ++gpuCbBase_;
        }
    }
    // Mốc A/B của query TIME_ELAPSED = CB đã commit ngay trước khi gọi.
    void beginTimerQuery(uint32_t queryId) override { timerStart_[queryId] = gpuCbCount_; }
    void endTimerQuery(uint32_t queryId) override { timerEnd_[queryId] = gpuCbCount_; }
    uint64_t timerQueryElapsedNs(uint32_t queryId) override {
        auto a = timerStart_.find(queryId);
        auto b = timerEnd_.find(queryId);
        if (a == timerStart_.end() || b == timerEnd_.end()) return 0;
        uint64_t ta = gpuCommandBufferEndTimeNs(a->second);
        uint64_t tb = gpuCommandBufferEndTimeNs(b->second);
        if (!ta || !tb || tb <= ta) return 0;
        return tb - ta;
    }
    bool timerQueryDisjoint(uint32_t queryId) override {
        auto a = timerStart_.find(queryId);
        auto b = timerEnd_.find(queryId);
        if (a == timerStart_.end() || b == timerEnd_.end()) return true;
        // Đờc được khi Cả HAI mốc đểu có timestamp GPU.
        return !gpuCommandBufferEndTimeNs(a->second) || !gpuCommandBufferEndTimeNs(b->second);
    }
    // Query đã xong chưa (KHÔNG chờ GPU): cả hai command buffer của query
    // phải ở trạng thái Completed. Đây là đường KHÔNG chặn cho
    // GL_QUERY_RESULT_AVAILABLE — MC poll nó mỗi frame.
    bool timerQueryReady(uint32_t queryId) override {
        auto a = timerStart_.find(queryId);
        auto b = timerEnd_.find(queryId);
        if (a == timerStart_.end() || b == timerEnd_.end()) return false;
        return gpuCommandBufferCompleted(a->second) && gpuCommandBufferCompleted(b->second);
    }
    bool gpuCommandBufferCompleted(uint64_t index) const {
        if (index < gpuCbBase_ || index > gpuCbCount_) return false;
        size_t i = (size_t)(index - gpuCbBase_);
        if (i >= gpuCbs_.size()) return false;
        id<MTLCommandBuffer> cb = gpuCbs_[i];
        return cb && [cb status] == MTLCommandBufferStatusCompleted;
    }
    uint64_t gpuCommandBufferEndTimeNs(uint64_t index) const {
        if (index < gpuCbBase_ || index > gpuCbCount_) return 0;
        size_t i = (size_t)(index - gpuCbBase_);
        if (i >= gpuCbs_.size()) return 0;
        id<MTLCommandBuffer> cb = gpuCbs_[i];
        if (!cb) return 0;
        if ([cb status] != MTLCommandBufferStatusCompleted) return 0;
        if (@available(macOS 10.15, iOS 10.3, *)) {
            double t = [cb GPUEndTime];
            if (t <= 0) return 0;
            return (uint64_t)(t * 1e9);
        }
        return 0;
    }
    // Đẩy vùng dữ liệu CPU vào 1 level texture bằng staging buffer + blit.
    // 3D: z nằm trong origin (slice = 0); array/cube: slice = layer/face.
    bool uploadTexBytes(id<MTLTexture> t, NSUInteger level, NSUInteger slice,
                        NSUInteger x, NSUInteger y, NSUInteger z,
                        NSUInteger w, NSUInteger h,
                        const void* data, size_t bytesPerRow,
                        AppleTexture* owner = nullptr) {
        if (!t || !data || !queue_ || !w || !h) return false;
        size_t rowBytes = bytesPerRow;
        size_t len = rowBytes * h;
        @try {
            // iOS/Shared: ghi TRỰC TIẾP vào texture (zero-copy, không staging).
            // Trước đây luôn tạo MTLBuffer tạm đúng bằng vùng upload → atlas
            // 2048/4096 (16-64MB) là khoản RAM tạm lớn dưới áp lực Jetsam.
            // macOS Managed vẫn staging+blit: replaceRegion+synchronizeResource
            // trên máy này từng chép GPU copy (rỗng) đè CPU copy → mất dữ liệu.
            // Invariant clear-batch: commit clear đang dồn TRƯỚC mọi CB/upload
            // mới để thứ tự queue = thứ tự gọi GL. Nhánh Managed tạo CB blit
            // trên cùng queue nên chỉ cần commit trước (GPU tự tuần tự).
            id<MTLCommandBuffer> flushedClr = FlushClearBatchCB();
            if ([t storageMode] == MTLStorageModeShared) {
                // Ghi CPU thẳng vào shared memory KHÔNG đi qua GPU queue: nếu
                // clear-batch vừa commit còn đang bay, GPU clear có thể chạy
                // SAU lần ghi này và đè mất dữ liệu → chờ đúng CB clear đó.
                if (flushedClr) [flushedClr waitUntilCompleted];
                if (owner) owner->waitPendingGpuWrite();
                if ([t textureType] == MTLTextureType3D) {
                    [t replaceRegion:MTLRegionMake3D(x, y, z, w, h, 1)
                         mipmapLevel:level slice:0 withBytes:data
                         bytesPerRow:rowBytes bytesPerImage:len];
                } else {
                    [t replaceRegion:MTLRegionMake2D(x, y, w, h)
                         mipmapLevel:level slice:slice withBytes:data
                         bytesPerRow:rowBytes bytesPerImage:len];
                }
                return true;
            }
            id<MTLBuffer> stage = [dev_ newBufferWithBytes:data length:(NSUInteger)len
                                                   options:MTLResourceStorageModeShared];
            NoteBigAlloc("stage", (uint64_t)len, (uint64_t)len);
            if (!stage) return false;
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
            if (!blit) return false;
            if ([t textureType] == MTLTextureType3D) {
                [blit copyFromBuffer:stage sourceOffset:0
                   sourceBytesPerRow:rowBytes sourceBytesPerImage:len
                            sourceSize:MTLSizeMake(w, h, 1)
                           toTexture:t destinationSlice:0 destinationLevel:level
                  destinationOrigin:MTLOriginMake(x, y, z)];
            } else {
                [blit copyFromBuffer:stage sourceOffset:0
                   sourceBytesPerRow:rowBytes sourceBytesPerImage:len
                            sourceSize:MTLSizeMake(w, h, 1)
                           toTexture:t destinationSlice:slice destinationLevel:level
                  destinationOrigin:MTLOriginMake(x, y, 0)];
            }
            [blit endEncoding];
            [cb commit];
            NoteInflightCB(cb);
            return true;
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<ITexture> newTexture(uint32_t w, uint32_t h, PixelFormat f) override {
        // Guard: validateWithDevice THIẾU width/height quá max là abort không
        // catch được (đã crash thật: buffer texture width 710178 > 16384).
        // MTLDevice không expose maxTextureDimension2D → mọi Apple GPU A9+ = 16384.
        const NSUInteger maxD = 16384;
        if (w == 0 || h == 0 || w > maxD || h > maxD) {
            if (log_)
                log_("TGLMT: newTexture " + std::to_string(w) + "x" + std::to_string(h) +
                     " vuot Metal max (" + std::to_string(maxD) + ") → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:ToMTL(f)
                                            width:w height:h mipmapped:NO];
        // Integer/float-buffer textures chỉ đọc (.read), không render target
        // (R32Sint làm RT có thể fail validation trên TBDR).
        if (f == PixelFormat::R32Sint || f == PixelFormat::R32Uint || f == PixelFormat::R32Float)
            d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        else
            d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead |
                      MTLTextureUsageShaderWrite;
        // Depth/Stencil CẤM Shared/Managed (validateWithDevice abort — đã crash
        // thật khi glTexImage2D DEPTH_COMPONENT32F). Giống newDepthTexture: Private.
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            d.storageMode = MTLStorageModePrivate;
        else
            d.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = [dev_ newTextureWithDescriptor:d];
        if (!t) return nullptr;
        NoteBigAlloc("tex", (uint64_t)w * h * PixelFormatBytes(f),
                     (uint64_t)w * h * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    // Texture NÉN (BC/ETC2/EAC/ASTC).
    // Metal: pixel format nén là pixel format hợp lệ cho texture2D — tạo được
    // bằng newTextureWithDescriptor (KHÔNG cần descriptor "compressionMode" như
    // một số API khác). Điều kiện: usage KHÔNG được có RenderTarget (Metal
    // validation: compressed format không renderable) và texture phải là 2D.
    // Upload: replaceRegion với bytesPerRow = số byte MỘT HÀNG block nén
    // (ceil(w/blockW) * bytesPerBlock) — Metal nhận bytesPerRow theo block.
    bool deviceSupportsBC() const {
        // supportsBCTextureCompression: iOS 16.4+ / macOS 11+. Không có API
        // này trên OS cũ → coi như không hỗ trợ BC (ETC2/EAC/ASTC vẫn dùng được).
        if (@available(iOS 16.4, macOS 11.0, tvOS 16.4, *))
            return [dev_ supportsBCTextureCompression];
        return false;
    }
    static bool isBCFormat(PixelFormat f) {
        switch (f) {
            case PixelFormat::BC1_RGBA: case PixelFormat::BC1_RGBA_sRGB:
            case PixelFormat::BC2_RGBA: case PixelFormat::BC2_RGBA_sRGB:
            case PixelFormat::BC3_RGBA: case PixelFormat::BC3_RGBA_sRGB:
            case PixelFormat::BC4_RUnorm: case PixelFormat::BC4_RSnorm:
            case PixelFormat::BC5_RGUnorm: case PixelFormat::BC5_RGSnorm:
            case PixelFormat::BC6H_RGBFloat: case PixelFormat::BC6H_RGBUfloat:
            case PixelFormat::BC7_RGBAUnorm: case PixelFormat::BC7_RGBAUnorm_sRGB:
                return true;
            default: return false;
        }
    }
    // ETC2/EAC/ASTC: mọi GPU iOS (A7+) có; trên macOS chỉ GPU Apple (Apple
    // Silicon) có — GPU Intel/AMD sẽ ABORT bằng Metal validation (lỗi
    // validation không bắt được bằng @try) nên phải chặn TRƯỚC khi tạo.
    bool deviceSupportsETC2ASTC() const {
#if TARGET_OS_OSX
        if (@available(macOS 10.13, *))
            return [dev_ supportsFamily:MTLGPUFamilyApple3];
        return false;
#else
        return true;
#endif
    }
    // Ghi vùng block nén vào MTLTexture nén. Tách riêng khỏi updateCompressedTexture
    // vì lúc tạo texture chưa có wrapper AppleTexture.
    static bool writeCompressedRegion(id<MTLTexture> t, uint32_t level, uint32_t x,
            uint32_t y, uint32_t w, uint32_t h, const void* data, size_t bytesPerRow,
            uint32_t blockRows) {
        if (!t || !data || !w || !h || !bytesPerRow) return false;
        @try {
            // replaceRegion: bytesPerRow tính theo HÀNG BLOCK (ceil(w/blockW) block),
            // bytesPerImage = cả ảnh (số hàng block × bytesPerRow).
            [t replaceRegion:MTLRegionMake2D(x, y, w, h) mipmapLevel:level slice:0
                 withBytes:data bytesPerRow:bytesPerRow
              bytesPerImage:bytesPerRow * (size_t)blockRows];
            return true;
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<ITexture> newCompressedTexture(uint32_t w, uint32_t h, PixelFormat f,
            uint32_t levels, const void* data, size_t bytesPerRow) override {
        // GL cho TexImage level vượt chain tối đa (dims clamp 1x1, VD MC
        // 16x16 levels 0..5) → Metal validation abort nếu giữ nguyên.
        // Clamp chain GPU xuống maxLevel hợp lệ; LOD cao hơn sẽ clamp ở
        // sampler như GL clamp dims 1x1.
        { uint32_t mx = w > h ? w : h, ml = 1; while (mx > 1) { mx >>= 1; ++ml; }
          if (levels > ml) levels = ml; }
        CompressedBlockInfo bi = CompressedBlock(f);
        if (!bi.bytes || !w || !h || !levels) return nullptr;
        const NSUInteger maxD = 16384;
        if (w > maxD || h > maxD) return nullptr;
        if (isBCFormat(f) && !deviceSupportsBC()) {
            // iOS < 16.4: Metal không có BC. Trả nullptr → GL layer giữ shadow
            // CPU (không crash, texture đen thay vì abort validation).
            if (log_)
                log_("TGLMT: compressed BC không hỗ trợ trên device này → bỏ qua");
            return nullptr;
        }
        if (!isBCFormat(f) && !deviceSupportsETC2ASTC()) {
            // GPU không có ETC2/EAC/ASTC (macOS Intel/AMD) → không tạo texture
            // nén (Metal validation sẽ abort process, không catch được).
            if (log_)
                log_("TGLMT: compressed ETC2/EAC/ASTC không hỗ trợ trên GPU này → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* d = [[MTLTextureDescriptor alloc] init];
        d.textureType = MTLTextureType2D;
        d.pixelFormat = ToMTL(f);
        d.width = w;
        d.height = h;
        d.mipmapLevelCount = levels;
        // Format nén KHÔNG renderable → chỉ ShaderRead (thêm RenderTarget sẽ bị
        // Metal validation abort ngay khi tạo texture).
        d.usage = MTLTextureUsageShaderRead;
        d.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:d]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        NoteBigAlloc("texC", (uint64_t)w * h, (uint64_t)w * h);
        if (data && bytesPerRow) {
            uint32_t blockRows = (h + bi.height - 1) / bi.height;
            if (!writeCompressedRegion(t, 0, 0, 0, w, h, data, bytesPerRow, blockRows))
                return nullptr;
        }
        return std::make_shared<AppleTexture>(t, w, h, f, 1, true);
    }
    bool updateCompressedTexture(ITexture* tex, uint32_t level, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !a->isCompressed() || !data || !w || !h) return false;
        CompressedBlockInfo bi = CompressedBlock(a->pixelFormat());
        if (!bi.bytes) return false;
        @try {
            if (level >= (uint32_t)[a->get() mipmapLevelCount]) return false;
        } @catch (NSException*) { return false; }
        uint32_t blockRows = (h + bi.height - 1) / bi.height;
        return writeCompressedRegion(a->get(), level, x, y, w, h, data, bytesPerRow, blockRows);
    }
    std::shared_ptr<ITexture> newTexture3D(uint32_t w, uint32_t h, uint32_t d,
            PixelFormat f) override {
        if (!w || !h || !d) return nullptr;
        const NSUInteger maxD = 2048; // maxTextureDimension3D A9+ = 2048
        if (w > maxD || h > maxD || d > maxD) {
            if (log_)
                log_("TGLMT: newTexture3D " + std::to_string(w) + "x" +
                     std::to_string(h) + "x" + std::to_string(d) +
                     " vuot Metal max 3D (" + std::to_string(maxD) + ") → bỏ qua");
            return nullptr;
        }
        // Metal depth/stencil chỉ hỗ trợ 2D/2DArray/Cube; 3D depth abort
        // validateWithDevice. Từ chối sớm thay vì crash process.
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8) {
            if (log_) log_("TGLMT: newTexture3D depth/stencil unsupported → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* td = [[MTLTextureDescriptor alloc] init];
        td.textureType = MTLTextureType3D;
        td.pixelFormat = ToMTL(f);
        td.width = w;
        td.height = h;
        td.depth = d;
        td.mipmapLevelCount = 1;
        // 3D vừa sample vừa làm FBO slice (render pass dùng depthPlane).
        td.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite |
                   MTLTextureUsageRenderTarget;
        // Depth/Stencil CẤM Shared/Managed (validateWithDevice abort): Private.
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            td.storageMode = MTLStorageModePrivate;
        else
            td.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:td]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        NoteBigAlloc("tex3d", (uint64_t)w * h * d * PixelFormatBytes(f),
                     (uint64_t)w * h * d * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f, d);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    std::shared_ptr<ITexture> newTexture2DArray(uint32_t w, uint32_t h,
                                                uint32_t layers, PixelFormat f) override {
        if (!w || !h || !layers) return nullptr;
        // Trần như newTexture (2D: 16384) + arrayLength (khớp GL_MAX_ARRAY_TEXTURE_LAYERS=2048).
        const NSUInteger maxD = 16384;
        const NSUInteger maxLayers = 2048;
        if (w > maxD || h > maxD || layers > maxLayers) {
            if (log_)
                log_("TGLMT: newTexture2DArray " + std::to_string(w) + "x" +
                     std::to_string(h) + "x" + std::to_string(layers) +
                     " vuot Metal max (dim " + std::to_string(maxD) + ", layers " +
                     std::to_string(maxLayers) + ") → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* td = [[MTLTextureDescriptor alloc] init];
        td.textureType = MTLTextureType2DArray;
        td.pixelFormat = ToMTL(f);
        td.width = w;
        td.height = h;
        td.arrayLength = layers;
        td.mipmapLevelCount = 1;
        td.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget |
                   MTLTextureUsageShaderWrite;
        // Depth/Stencil CẤM Shared/Managed (validateWithDevice abort): Private.
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            td.storageMode = MTLStorageModePrivate;
        else
            td.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:td]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        NoteBigAlloc("tex2da", (uint64_t)w * h * layers * PixelFormatBytes(f),
                     (uint64_t)w * h * layers * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f, layers);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    std::shared_ptr<ITexture> newTexture2DArrayLevels(uint32_t w, uint32_t h,
                                                      uint32_t layers,
                                                      uint32_t levels,
                                                      PixelFormat f) override {
        if (!w || !h || !layers || !levels) return nullptr;
        { uint32_t mx = w > h ? w : h, ml = 1; while (mx > 1) { mx >>= 1; ++ml; }
          if (levels > ml) levels = ml; } // clamp như newCompressedTexture
        const NSUInteger maxD = 16384;
        const NSUInteger maxLayers = 2048;
        if (w > maxD || h > maxD || layers > maxLayers) {
            if (log_)
                log_("TGLMT: newTexture2DArrayLevels " + std::to_string(w) + "x" +
                     std::to_string(h) + "x" + std::to_string(layers) +
                     " vuot Metal max (dim " + std::to_string(maxD) + ", layers " +
                     std::to_string(maxLayers) + ") → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* td = [[MTLTextureDescriptor alloc] init];
        td.textureType = MTLTextureType2DArray;
        td.pixelFormat = ToMTL(f);
        td.width = w;
        td.height = h;
        td.arrayLength = layers;
        td.mipmapLevelCount = levels;
        td.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget |
                   MTLTextureUsageShaderWrite;
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            td.storageMode = MTLStorageModePrivate;
        else
            td.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:td]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        NoteBigAlloc("tex2da", (uint64_t)w * h * layers * PixelFormatBytes(f),
                     (uint64_t)w * h * layers * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f, layers);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    std::shared_ptr<ITexture> newTexture3DLevels(uint32_t w, uint32_t h, uint32_t d,
                                                  uint32_t levels, PixelFormat f) override {
        if (!w || !h || !d || !levels) return nullptr;
        { uint32_t mx = w > h ? w : h; if (d > mx) mx = d;
          uint32_t ml = 1; while (mx > 1) { mx >>= 1; ++ml; }
          if (levels > ml) levels = ml; } // clamp như newCompressedTexture
        // Trần như newTexture3D (maxTextureDimension3D A9+ = 2048).
        const NSUInteger maxD = 2048;
        if (w > maxD || h > maxD || d > maxD) {
            if (log_)
                log_("TGLMT: newTexture3DLevels " + std::to_string(w) + "x" +
                     std::to_string(h) + "x" + std::to_string(d) +
                     " vuot Metal max 3D (" + std::to_string(maxD) + ") → bỏ qua");
            return nullptr;
        }
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8) {
            if (log_) log_("TGLMT: newTexture3DLevels depth/stencil unsupported → bỏ qua");
            return nullptr;
        }
        MTLTextureDescriptor* td = [[MTLTextureDescriptor alloc] init];
        td.textureType = MTLTextureType3D;
        td.pixelFormat = ToMTL(f);
        td.width = w;
        td.height = h;
        td.depth = d;
        td.mipmapLevelCount = levels;
        td.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget |
                   MTLTextureUsageShaderWrite;
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            td.storageMode = MTLStorageModePrivate;
        else
            td.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:td]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        NoteBigAlloc("tex3d", (uint64_t)w * h * d * PixelFormatBytes(f),
                     (uint64_t)w * h * d * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f, d);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    bool updateTexture3DLevel(ITexture* tex, uint32_t level, uint32_t z,
            uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* data,
            size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || !w || !h || level >= (uint32_t)[a->get() mipmapLevelCount])
            return false;
        @try {
            MTLTextureType type = [a->get() textureType];
            if (type == MTLTextureType3D) {
                return uploadTexBytes(a->get(), level, 0, x, y, z, w, h, data, bytesPerRow, a);
            } else if (type == MTLTextureType2DArray) {
                return uploadTexBytes(a->get(), level, z, x, y, 0, w, h, data, bytesPerRow, a);
            }
            return false;
        } @catch (NSException*) { return false; }
    }
    bool updateTexture3D(ITexture* tex, uint32_t z, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || !w || !h) return false;
        @try {
            MTLTextureType type = [a->get() textureType];
            if (type == MTLTextureType3D) {
                // API 3D: slice = 0 (z nằm trong region origin).
                return uploadTexBytes(a->get(), 0, 0, x, y, z, w, h, data, bytesPerRow, a);
            } else if (type == MTLTextureType2DArray) {
                return uploadTexBytes(a->get(), 0, z, x, y, 0, w, h, data, bytesPerRow, a);
            }
            return false;
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<IEncoder> makeEncoder() override {
        return std::make_shared<TraceEncoder>(trace_);
    }
    void setCommandBufferCounters(std::shared_ptr<std::atomic<uint64_t>> committed,
                                  std::shared_ptr<std::atomic<uint64_t>> completed) override {
        cbCommitted_ = committed;
        cbCompleted_ = completed;
    }
    // p6: chờ đúng CB CŨ NHẤT. Bỏ qua CB đã Completed/Error (giá 0) rồi mới
    // waitUntilCompleted — không tạo CB mới, không drain cả pipeline.
    size_t inflightCount() const override { return gInflightCB.size(); }
    bool waitOldestInflight() override {
        flushClearBatch(); // p7: clear đang dồn phải commit (đi trước mọi CB khác)
        while (!gInflightCB.empty()) {
            id<MTLCommandBuffer> cb = gInflightCB.front();
            MTLCommandBufferStatus st = [cb status];
            if (st == MTLCommandBufferStatusCompleted ||
                st == MTLCommandBufferStatusError) {
                gInflightCB.pop_front();
                continue;
            }
            [cb waitUntilCompleted];
            gInflightCB.pop_front();
            return true;
        }
        return false;
    }
    void clearInflight() override { gInflightCB.clear(); }
    // p7 + same-CB batching: MỌI render encoder (draw lẫn clear-ONLY) của một
    // frame dồn vào MỘT command buffer (clrCB_ — giữ nguyên tên biến từ thời
    // chỉ batch clear). Trước đây mỗi render encoder tự tạo 1 MTLCommandBuffer
    // (~16,6 CB/frame in-world với Iris/BSL); nay cả frame ~3 CB (batch +
    // blit/compute + present). Metal cho phép N render encoder nối tiếp trên
    // cùng CB (endEncoding rồi renderCommandEncoderWithDescriptor lần nữa).
    // Commit CHỈ ở các điểm flush có sẵn: mọi method tạo CB riêng (present/
    // blit/mipgen/compute/flip/fill-region/readback-upload/barrier) đều
    // flushClearBatch() TRƯỚC khi tạo CB của mình; render/clear encoder tạo
    // encoder mới thì KHÔNG flush mà nối vào batch qua AcquireBatchCB().
    // Invariant mới: clrCB_ != nil ⟺ batch chưa commit (có thể chứa nhiều
    // encoder ĐÃ endEncoding); commit khi còn encoder MỞ bị chặn ở
    // FlushClearBatchCB (batchOpenEnc_ > 0 → bỏ qua, caller tạo CB riêng đi
    // trước trong queue như thời mỗi encoder 1 CB — xem ghi chú ở đó).
    void flushClearBatch() override { (void)FlushClearBatchCB(); }
    void setBatchCommitObserver(std::function<void()> f) override {
        batchCommitObserver_ = std::move(f);
    }
    // Lấy batch CB cho render encoder mới. Đủ 64 encoder → commit batch cũ
    // trước rồi mở CB mới. Còn encoder batch đang MỞ (chưa endEncoding —
    // Metal cấm 2 encoder chồng lấn trên cùng CB) → trả nil + *sharedOut=false
    // để caller rơi về CB riêng (ownCB=true) đúng hành vi trước batching;
    // đường GL qua Context không bao giờ rơi vào nhánh này (encoder cũ
    // luôn được EndPendingEncoderOnly trước khi tạo encoder mới).
    id<MTLCommandBuffer> AcquireBatchCB(bool* sharedOut) {
        if (sharedOut) *sharedOut = false;
        if (!queue_) return nil;
        if (batchOpenEnc_ > 0) return nil;
        if (clrCB_ && batchEncCount_ >= kBatchMaxEncoders) FlushClearBatchCB();
        if (!clrCB_) clrCB_ = [queue_ commandBuffer];
        if (!clrCB_) return nil;
        if (sharedOut) *sharedOut = true;
        return clrCB_;
    }
    // Bản trả handle CB batch vừa commit (nil nếu không có batch nào đang dồn
    // HOẶC còn encoder mở nên chưa commit được) cho caller cần chờ ĐÚNG CB đó
    // (uploadTexBytes nhánh CPU-shared). Giao diện IDevice giữ void
    // flushClearBatch() như contract cũ.
    id<MTLCommandBuffer> FlushClearBatchCB() {
        if (!clrCB_) return nil;
        // GUARD encoder đang mở: commit CB khi 1 render encoder trên đó chưa
        // endEncoding là Metal validation abort. Trường hợp này chỉ xảy ra
        // khi caller dùng device trực tiếp mà không end encoder trước (đường
        // GL qua Context luôn end trước qua FlushPendingEncoder) hoặc các
        // điểm upload/mipgen xen giữa pass. Bỏ qua commit: CB riêng của caller
        // xếp trước batch trong queue (đúng thứ tự tương đối như trước khi
        // batching, khi encoder render còn CB riêng chưa commit), batch sẽ
        // commit ở flush hợp lệ kế tiếp sau khi encoder được end.
        if (batchOpenEnc_ > 0) return nil;
        id<MTLCommandBuffer> cb = clrCB_;
        clrCB_ = nil;
        clrEncN_ = 0;
        batchEncCount_ = 0;
        ++clrCBCommits_;
        FinishCB(cb); // commit + counters + batchCommitObserver (đóng dấu gen thật)
        return cb;
    }
    uint64_t clearBatchCommits() const override { return clrCBCommits_; }
    void commitAndWait() override {
        flushClearBatch(); // p7: clear đang dồn phải commit trước barrier
        // Barrier thật: commit rỗng + đợi → xả hết draws NoWait trước đó (cho
        // glFinish/glReadPixels). Không ảnh hưởng throughput frame thường.
        if (!queue_) return;
        id<MTLCommandBuffer> cb = [queue_ commandBuffer];
        if (!cb) return;
        if (cbCompleted_) {
            auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        NoteCommit(cb);
        [cb commit];
        [cb waitUntilCompleted];
        gInflightCB.clear(); // barrier: mọi CB trước đã xong
        // Chẩn đoán đen màn hình: CPU-side đếm encode đủ mà GPU không chạy gì
        // (A11) thì status ở đây lộ ra (error/timeout/device-removed...).
        if ([cb status] != MTLCommandBufferStatusCompleted && log_) {
            static long lastLogged = 0;
            long st = (long)[cb status];
            if (st != lastLogged) {
                lastLogged = st;
                std::string msg = "[TGLMT] commitAndWait status=" + std::to_string(st);
                if ([cb error]) msg += " err=" + std::string([[[cb error] localizedDescription] UTF8String] ? [[[cb error] localizedDescription] UTF8String] : "?");
                log_(msg);
            }
        }
    }
    const std::vector<DrawTrace>& drawTrace() const override { return trace_; }
    void clearTrace() override { trace_.clear(); }

    std::shared_ptr<ILibrary> compileLibrary(const std::string& msl, std::string& err) override {
        NSError* e = nil;
        NSString* src = [NSString stringWithUTF8String:msl.c_str()];
        auto t0 = std::chrono::steady_clock::now();
        id<MTLLibrary> lib = [dev_ newLibraryWithSource:src options:nil error:&e];
        long ms =
            (long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
        // MSL vanilla lớn (terrain/entity) compile hàng giây trên A11 — log để
        // biết render thread có đang kẹt ở đây (đen màn hình + ít swap).
        static int nLib = 0;
        if (log_ && (++nLib <= 80 || ms > 500))
            log_("[TGLMT] mslLib #" + std::to_string(nLib) + " " + std::to_string(ms) +
                 "ms bytes=" + std::to_string(msl.size()) + (lib ? "" : " NIL"));
        if (!lib) {
            err = e ? [[e localizedDescription] UTF8String] : "unknown metal compile error";
            return nullptr;
        }
        err.clear();
        return std::make_shared<AppleLibrary>(lib);
    }
    std::shared_ptr<IRenderPipeline> makeRenderPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt,
            bool usesStageIn = true) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !vsFn || !fsFn) return nullptr;
        // Key bằng std::string (không dùng buffer cố định: 2 con trỏ + tên hàm
        // dài có thể vượt 64 byte gây cắt key và đụng cache sai pipeline).
        std::string key = std::to_string(alVs->identity()) + "|" + vsFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt) +
                          "|I" + std::to_string(usesStageIn ? 1 : 0);
        {   // pipeline cache (M5): cùng key không biên dịch lại
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end()) return std::make_shared<ApplePipeline>(it->second);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:vsFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        // Layout chuẩn TGLMT M5: pos float2 @0, color float4 @1 (xem triangle.metal).
        MTLRenderPipelineDescriptor* d = basePipelineDesc(vs, fs, fmt, false);
        if (!usesStageIn) d.vertexDescriptor = nil;
        NSError* e = nil;
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        if (!pso) {
            if (log_ && e) log_("pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso);
    }
    // Helper dựng pipeline descriptor chung (non-tess + tess chỉ khác 4 dòng).
    MTLRenderPipelineDescriptor* basePipelineDesc(id<MTLFunction> vs, id<MTLFunction> fs,
                                                 PixelFormat fmt, bool depth) {
        MTLVertexDescriptor* vd = [MTLVertexDescriptor vertexDescriptor];
        vd.attributes[0].format = MTLVertexFormatFloat2;
        vd.attributes[0].offset = 0; vd.attributes[0].bufferIndex = 0;
        vd.attributes[1].format = MTLVertexFormatFloat4;
        vd.attributes[1].offset = 8; vd.attributes[1].bufferIndex = 0;
        vd.layouts[0].stride = 24; vd.layouts[0].stepFunction = MTLVertexStepFunctionPerVertex;
        MTLRenderPipelineDescriptor* d = [[MTLRenderPipelineDescriptor alloc] init];
        d.vertexFunction = vs; d.fragmentFunction = fs;
        d.vertexDescriptor = vd;
        d.colorAttachments[0].pixelFormat = ToMTL(fmt);
        // depthAttachmentPixelFormat phải khớp render pass có depth (validation Metal).
        if (depth) d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
        return d;
    }
    std::shared_ptr<IRenderPipeline> makeDepthPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt,
            bool usesStageIn = true) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !vsFn || !fsFn) return nullptr;
        std::string key = "depth|" + std::to_string(alVs->identity()) + "|" + vsFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt) +
                          "|I" + std::to_string(usesStageIn ? 1 : 0);
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end()) return std::make_shared<ApplePipeline>(it->second, true);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:vsFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        MTLRenderPipelineDescriptor* d = basePipelineDesc(vs, fs, fmt, true);
        if (!usesStageIn) d.vertexDescriptor = nil;
        NSError* e = nil;
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        if (!pso) {
            if (log_ && e) log_("depth pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso, true);
    }
    std::shared_ptr<IRenderPipeline> makeTessPipeline(ILibrary* vsLib, const char* postTessFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt, uint32_t controlPoints,
            uint32_t samples = 1, const PixelFormat* colorFmts = nullptr,
            uint32_t colorCount = 1, uint32_t partitionMode = 0, bool depth = false,
            bool usesStageIn = true) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !postTessFn || !fsFn) return nullptr;
        if (controlPoints == 0 || controlPoints > 32) return nullptr; // MSL spec: N 0..32
        if (partitionMode > 2) return nullptr; // 0=equal, 1=frac_even, 2=frac_odd
        std::string key = "tess|" + std::to_string(alVs->identity()) + "|" + postTessFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt) + "|" + std::to_string(controlPoints) +
                          "|S" + std::to_string(samples) + "|C" +
                          std::to_string(colorFmts ? colorCount : 1) +
                          "|P" + std::to_string(partitionMode) +
                          "|D" + std::to_string(depth ? 1 : 0) +
                          "|I" + std::to_string(usesStageIn ? 1 : 0);
        if (colorFmts) for (uint32_t i = 0; i < colorCount && i < 8; ++i)
            key += "|" + std::to_string((uint32_t)colorFmts[i]);
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end())
                return std::make_shared<ApplePipeline>(it->second, depth);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:postTessFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        MTLRenderPipelineDescriptor* d = basePipelineDesc(vs, fs, fmt, depth);
        if (samples < 1) samples = 1;
        if (samples > 4) samples = 4;
        d.rasterSampleCount = samples;
        if (colorFmts) {
            uint32_t n = colorCount > 8 ? 8 : (colorCount ? colorCount : 1);
            for (uint32_t i = 0; i < n; ++i)
                d.colorAttachments[i].pixelFormat = ToMTL(colorFmts[i]);
        }
        // GL TES path không dùng [[stage_in]]: control-point/patch data đi qua
        // buffer args (tessSlots). Vertex descriptor thừa khiến Metal validation
        // đòi bind buffer 0 dù shader không đọc. Native test dùng stage_in thì giữ
        // descriptor + PerPatchControlPoint.
        if (usesStageIn) {
            d.vertexDescriptor.layouts[0].stepFunction = MTLVertexStepFunctionPerPatchControlPoint;
        } else {
            d.vertexDescriptor = nil;
        }
        d.tessellationPartitionMode = partitionMode == 1
            ? MTLTessellationPartitionModeFractionalEven
            : partitionMode == 2 ? MTLTessellationPartitionModeFractionalOdd
                                 : MTLTessellationPartitionModeInteger;
        // Apple3/4 (A9-A11) chỉ hỗ trợ factor tối đa 16; Apple5+ (A12+) và Mac 64.
        // Đặt 64 trên A11 làm Metal validation abort ngay khi tạo PSO.
        NSUInteger maxTess = 64;
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
        if (![dev_ supportsFamily:MTLGPUFamilyApple5]) maxTess = 16;
#endif
        d.maxTessellationFactor = maxTess;
        d.tessellationFactorScaleEnabled = NO;
        d.tessellationFactorFormat = MTLTessellationFactorFormatHalf;
        d.tessellationControlPointIndexType = MTLTessellationControlPointIndexTypeNone;
        d.tessellationFactorStepFunction = MTLTessellationFactorStepFunctionPerPatch;
        NSError* e = nil;
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        if (!pso) {
            if (log_ && e) log_("tess pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso, depth);
    }
    std::shared_ptr<IRenderTarget> makeRenderTarget(uint32_t w, uint32_t h, PixelFormat f) override {
        auto t = std::dynamic_pointer_cast<AppleTexture>(newTexture(w, h, f));
        if (!t) return nullptr;
        return std::make_shared<AppleTarget>(t->get(), f, nil, nil, w, h, false, false);
    }
    // Depth first-clear PER-TEXTURE (không per-wrapper): wrapper tạo mới mỗi
    // draw mà flag ở wrapper thì mọi encoder mới đều force-clear depth → mất
    // occlusion giữa frame (mây/nước/entity nhìn xuyên tường = X-RAY).
    bool takeDepthInit(id<MTLTexture> t) {
        if (!t) return false;
        std::lock_guard<std::mutex> l(depthInit_->mu);
        void* key = (__bridge void*)t;
        if (depthInit_->inited.count(key)) return false;
        depthInit_->inited.insert(key);
        return true;
    }
    std::shared_ptr<IRenderTarget> wrapAsTarget(ITexture* color, ITexture* depth) override {
        AppleTexture* c = dynamic_cast<AppleTexture*>(color);
        AppleTexture* d = dynamic_cast<AppleTexture*>(depth);
        if (!c && !d) return nullptr;
        // Depth-only FBO (clearDepthTexture: glFramebufferTexture2D color=0) →
        // target không color; makeClearEncoder gắn depth-attachment không color.
        if (!c) {
            auto t = std::make_shared<AppleTarget>(nil, d->pixelFormat(), nil, d->get(),
                                                   d->width(), d->height(), false,
                                                   takeDepthInit(d->get()), 1,
                                                   d->pixelFormat() == PixelFormat::Depth24Stencil8
                                                       ? d->get() : nil);
            t->setDepthAttachmentInfo(d->attachmentLevel(), d->attachmentSlice());
            return t;
        }
        auto t = std::make_shared<AppleTarget>(c->get(), c->pixelFormat(), nil,
                                               d ? d->get() : nil, c->width(), c->height(), false,
                                               d ? takeDepthInit(d->get()) : false, 1,
                                               (d && d->pixelFormat() == PixelFormat::Depth24Stencil8)
                                                   ? d->get() : nil);
        t->setColorAttachmentInfo(0, c->attachmentLevel(), c->attachmentSlice());
        if (d) t->setDepthAttachmentInfo(d->attachmentLevel(), d->attachmentSlice());
        return t;
    }
    std::shared_ptr<IRenderTarget> wrapAsTarget(const ITexture* const* colors,
            uint32_t nColors, ITexture* depth) override {
        if (nColors <= 1) {
            return wrapAsTarget(nColors ? const_cast<ITexture*>(colors[0]) : nullptr, depth);
        }
        if (nColors > 8) nColors = 8;
        AppleTexture* d = dynamic_cast<AppleTexture*>(depth);
        id<MTLTexture> mtl[8] = {};
        PixelFormat fmts[8] = {};
        uint32_t w = 0, h = 0;
        for (uint32_t i = 0; i < nColors; ++i) {
            AppleTexture* at = dynamic_cast<AppleTexture*>(const_cast<ITexture*>(colors[i]));
            if (!at) continue; // slot rỗng (GL_NONE) — hợp lệ
            mtl[i] = at->get();
            fmts[i] = at->pixelFormat();
            if (!w) { w = at->width(); h = at->height(); }
        }
        if (!w && d) { w = d->width(); h = d->height(); }
        if (!w && !d) return nullptr;
        auto t = std::make_shared<AppleTarget>(mtl, fmts, nColors,
                                               d ? d->get() : nil, w, h,
                                               d ? takeDepthInit(d->get()) : false,
                                               (d && d->pixelFormat() == PixelFormat::Depth24Stencil8)
                                                   ? d->get() : nil);
        for (uint32_t i = 0; i < nColors; ++i) {
            AppleTexture* at = dynamic_cast<AppleTexture*>(const_cast<ITexture*>(colors[i]));
            if (at) t->setColorAttachmentInfo(i, at->attachmentLevel(), at->attachmentSlice());
        }
        if (d) t->setDepthAttachmentInfo(d->attachmentLevel(), d->attachmentSlice());
        return t;
    }
    void setDefaultRenderTarget(std::shared_ptr<IRenderTarget> t) override { defaultTarget_ = t; }
    std::shared_ptr<IRenderTarget> defaultRenderTarget() override { return defaultTarget_; }
    bool presentTarget(IRenderTarget* target, void* metalLayer) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        if (!at || !metalLayer || !queue_) return false;
        CAMetalLayer* layer = (__bridge CAMetalLayer*)metalLayer;
        // Ám xanh menu (2026-12-13): toàn bộ đường GL→Metal là byte-preserving
        // (present không encode/decode — log presentflipcheck 63→63). Giá trị
        // xuất ra là sRGB (GL framebuffer mặc định); CAMetalLayer không gắn
        // colorspace sẽ được hệ thống diễn giải trên panel wide-gamut (P3)
        // → bão hoà, xanh dương đậm hơn desktop. Gắn sRGB tường minh cho
        // drawable (áp dụng cả launcher ngoài repo — layer thuộc về app nhưng
        // ta là người present). Rẻ: chỉ so con trỏ mỗi frame sau lần đầu.
        {
            static CGColorSpaceRef srgbSpace = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
            if (srgbSpace && layer.colorspace != srgbSpace) layer.colorspace = srgbSpace;
        }
        // Opaque tường minh: nguồn của ta không bao giờ có alpha "thật"
        // (default FB alpha theo clear/draw), mà compositor chỉ trộn với nền
        // sau cửa sổ khi layer.opaque==NO và alpha<1 ở vùng nào đó → ám màu
        // theo nền hệ thống. Ép YES để alpha không còn ý nghĩa hiển thị,
        // không đổi dữ liệu pixel (flip vẫn byte-exact như cũ).
        if (!layer.opaque) layer.opaque = YES;
        @try {
            flushClearBatch(); // p7: clear đang dồn phải commit TRƯỚC present CB
            id<CAMetalDrawable> drawable = [layer nextDrawable];
            if (!drawable) {
                if (log_) log_("presentTarget: nextDrawable nil (layer chưa vào window?)");
                return false;
            }
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) {
                if (log_) log_("presentTarget: commandBuffer nil");
                return false;
            }
            // Copy min(target, drawable) — lệch size (xoay màn hình) thì letterbox
            // phần còn lại thay vì overrun validation. Cùng RGBA8Unorm.
            NSUInteger dw = drawable.texture.width, dh = drawable.texture.height;
            NSUInteger cw = at->width() < dw ? at->width() : dw;
            NSUInteger ch = at->height() < dh ? at->height() : dh;
            // Chẩn đoán tỉ lệ màn hình: log size drawable vs target (3 lần đầu +
            // khi lệch — lệch là zoom/crop toàn màn hình ở khâu present).
            {
                static int nPres = 0;
                if ((++nPres <= 3 || at->width() != dw || at->height() != dh) && log_) {
                    char b[128];
                    snprintf(b, sizeof(b),
                             "[TGLMT] present #%d drawable=%lux%lu target=%ux%u copy=%lux%lu",
                             nPres, (unsigned long)dw, (unsigned long)dh, at->width(),
                             at->height(), (unsigned long)cw, (unsigned long)ch);
                    log_(b);
                }
            }
            if (cw == 0 || ch == 0) return false;
            if (drawable.texture.pixelFormat != at->resolve().pixelFormat) {
                if (log_) log_("presentTarget: drawable/target format lệch");
                fprintf(stderr, "[TGLMT] presentTarget FORMAT MISMATCH drawable=%u target=%u\n",
                        (unsigned)drawable.texture.pixelFormat,
                        (unsigned)at->resolve().pixelFormat);
                fflush(stderr);
                return false;
            }
            // Memory target = GL-order (hàng 0 = đáy GL); drawable hàng 0 = trên
            // màn hình → present phải LẬT DỌC.
            // Bản cũ: loop từng hàng (1242 lệnh copyFromTexture / frame ở
            // 2208x1242) — mỗi lệnh là 1 blit command có setup cost riêng nên
            // nuốt phần lớn frame time trên A11 (đo được ~90ms/frame).
            // Nay: 1 render pass + 1 fullscreen triangle lấy texture với v đảo —
            // ~1 draw thay vì ~1242 blit.
            if (!EnsureFlipPipeline(at->pixelFormat())) {
                // Fallback: blit từng hàng (chậm hơn nhiều nhưng LUÔN đúng hình).
                // Chỉ xảy ra nếu Metal từ chối shader flip — không bao giờ màn đen.
                if (log_) log_("presentTarget: flip pipeline unavailable → row blit");
                return PresentRowBlit(cb, at, drawable, cw, ch);
            }
            // Letterbox khi drawable ≠ target (VD xoay màn hình: drawable
            // 744x1324 dọc vs target 1324x744 ngang): viewport fullscreen
            // drawable sẽ kéo giãn toàn bộ frame (UV phủ cả drawable).
            // Fit theo tỉ lệ target vào drawable (scale = min(dw/tw, dh/th),
            // so sánh bằng tích chéo tránh float): viewport con vw×vh căn
            // giữa vẫn nhận trọn UV 0..1 của flip triangle ⇒ không méo.
            // (cw/ch = min từng trục ở trên chỉ đúng khi một trục trùng
            // nhau; case hoán vị trục cho 744x744 — vẫn méo.)
            const NSUInteger tw = at->width(), th = at->height();
            NSUInteger vw = dw, vh = dh;
            if (tw != dw || th != dh) {
                if ((uint64_t)dw * th <= (uint64_t)dh * tw) {
                    vw = dw;
                    vh = (NSUInteger)((uint64_t)th * dw / tw);
                } else {
                    vh = dh;
                    vw = (NSUInteger)((uint64_t)tw * dh / th);
                }
                if (vw == 0) vw = 1;
                if (vh == 0) vh = 1;
                if (vw > dw) vw = dw;
                if (vh > dh) vh = dh;
            }
            const NSUInteger ox = (dw - vw) / 2, oy = (dh - vh) / 2;
            const bool letterbox = (vw != dw || vh != dh);
            MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
            rp.colorAttachments[0].texture = drawable.texture;
            if (letterbox) {
                // Ngoài viewport con không ai ghi: DontCare để rác không
                // xác định. Clear đen toàn drawable trước (chỉ khi lệch
                // size; path khớp size giữ DontCare như cũ).
                rp.colorAttachments[0].loadAction = MTLLoadActionClear;
                rp.colorAttachments[0].clearColor = MTLClearColorMake(0.0, 0.0, 0.0, 1.0);
            } else {
                rp.colorAttachments[0].loadAction = MTLLoadActionDontCare;
            }
            rp.colorAttachments[0].storeAction = MTLStoreActionStore;
            attachVis(rp);
            id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
            if (!enc) return false;
            [enc setRenderPipelineState:flipPipe_];
            MTLViewport vp = {(double)ox, (double)oy, (double)vw, (double)vh, 0.0, 1.0};
            [enc setViewport:vp];
            [enc setFragmentTexture:at->resolve() atIndex:0];
            if (flipSampler_) [enc setFragmentSamplerState:flipSampler_ atIndex:0];
            [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [enc endEncoding];
            // Đọc texture TRƯỚC present: sau present, drawable.texture là
            // không hợp lệ (log "should not be called after already presenting").
            id<MTLTexture> dtex = drawable.texture;
            [cb presentDrawable:drawable];
            // Handler + đếm cho MỌI frame present (không chỉ 3 frame probe):
            // thiếu → cbCommitted - cbCompleted âm/dương sai, ThrottleGpu phải
            // CommitAndWait mỗi frame.
            if (cbCompleted_) {
                auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
                [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                    done->fetch_add(1, std::memory_order_relaxed);
                }];
            }
            NoteCommit(cb);
            // PHẢI commit ở đây cho mọi frame. Nhánh probe trước đây nuốt
            // commit → frame ≥ 4 không bao giờ present (màn đóng băng đúng
            // loading frame 3) và drawable giữ bởi CB không commit làm
            // nextDrawable chặn vô hạn → treo hình.
            [cb commit];
            NoteInflightCB(cb); // p6
            // Tự kiểm: 3 frame đầu, đọc ngược 1 pixel giữa drawable sau khi
            // GPU xong và so với pixel nguồn. Nếu lệch (hoặc đen) thì flip
            // hỏng trên máy này → log rõ thay vì chỉ hiện "màn đen" giống
            // nhau. Chỉ 3 lần, không ảnh hưởng throughput.
            const bool probe = (presentProbe_ < 3);
            if (probe) {
                [cb waitUntilCompleted];
                ++presentProbe_;
                uint8_t got[4] = {0, 0, 0, 0}, want[4] = {0, 0, 0, 0}, notWant[4] = {0, 0, 0, 0};
                // Drawable row 0 = trên; nguồn row 0 = đáy GL ⇒ điểm ở giữa
                // viewport (letterbox: giữa vùng nội dung, không phải giữa
                // drawable — vùng đen ngoài nội dung sẽ báo động giả) phải
                // khớp pixel ở hàng ĐẢO của nguồn. Size khớp → trùng hệt
                // công thức cũ (ox=oy=0, vw=dw, vh=dh).
                NSUInteger hSrc = (NSUInteger)at->height(), wSrc = (NSUInteger)at->width();
                NSUInteger sy = (hSrc > 1) ? (hSrc - 1 - (NSUInteger)(hSrc / 2)) : 0;
                NSUInteger sx = (wSrc > 1) ? (NSUInteger)(wSrc / 2) : 0;
                if (sx >= wSrc) sx = wSrc - 1;
                if (sy >= hSrc) sy = hSrc - 1;
                @try {
                    [dtex getBytes:got bytesPerRow:4
                         fromRegion:MTLRegionMake2D(ox + vw / 2, oy + vh / 2, 1, 1)
                      mipmapLevel:0];
                    [at->resolve() getBytes:want bytesPerRow:4
                                fromRegion:MTLRegionMake2D(sx, sy, 1, 1) mipmapLevel:0];
                    // cùng cách nhưng KHÔNG lật → phải KHÁC (nếu bằng nhau thì
                    // flip không làm gì).
                    NSUInteger ny = (hSrc > 1) ? (NSUInteger)(hSrc / 2) : 0;
                    if (ny >= hSrc) ny = hSrc - 1;
                    [at->resolve() getBytes:notWant bytesPerRow:4
                                fromRegion:MTLRegionMake2D(sx, ny, 1, 1) mipmapLevel:0];
                } @catch (NSException*) {}
                // Chỉ kết luận "flip hỏng" khi drawable ĐEN trong khi nguồn có
                // màu: đó đúng là triệu chứng màn đen. Không so trung tâm ảnh
                // (gradient nên ±1 mức xanh là bình thường và gây báo động giả
                // → tự ép về row-blit chậm).
                const bool drawableBlack = (got[0] | got[1] | got[2] | got[3]) == 0;
                const bool srcHasColor = (want[0] | want[1] | want[2] | want[3]) != 0;
                const bool ok = !(drawableBlack && srcHasColor);
                if (log_) {
                    char b[224];
                    snprintf(b, sizeof(b),
                             "[TGLMT] presentflipcheck drawable=(%u,%u,%u,%u) "
                             "src-mirror=(%u,%u,%u,%u) src-plain=(%u,%u,%u,%u) -> %s",
                             got[0], got[1], got[2], got[3], want[0], want[1], want[2],
                             want[3], notWant[0], notWant[1], notWant[2], notWant[3],
                             ok ? "OK (flip dung)"
                                : (got[0] == notWant[0] && got[1] == notWant[1])
                                      ? "KHONG FLIP -> row blit"
                                      : "MA THAY -> row blit");
                    log_(b);
                }
                if (!ok) {
                    flipFmt_ = 0; // ép fallback ở các frame sau
                    flipPipe_ = nil;
                }
                return true;
            }
            return true;
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<ITexture> newTextureWithBytes(uint32_t w, uint32_t h, PixelFormat f,
            const void* data, size_t bytesPerRow) override {
        auto t = std::dynamic_pointer_cast<AppleTexture>(newTexture(w, h, f));
        if (!t || !data) return t;
        @try {
            [t->get() replaceRegion:MTLRegionMake2D(0, 0, w, h) mipmapLevel:0
                          withBytes:data bytesPerRow:bytesPerRow];
        } @catch (NSException*) { return nullptr; }
        uploadTexBytes(t->get(), 0, 0, 0, 0, 0, w, h, data, bytesPerRow, t.get());
        return t;
    }
    std::shared_ptr<ITexture> newDepthTexture(uint32_t w, uint32_t h, PixelFormat f) override {
        MTLPixelFormat m = ToMTL(f);
        if (m == MTLPixelFormatInvalid) return nullptr;
        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:m
                                                width:w height:h mipmapped:NO];
        d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
        d.storageMode = MTLStorageModePrivate; // depth không readback trực tiếp
        id<MTLTexture> t = [dev_ newTextureWithDescriptor:d];
        if (!t) return nullptr;
        NoteBigAlloc("tex", (uint64_t)w * h * PixelFormatBytes(f),
                     (uint64_t)w * h * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f);
        tex->trackDepthInit(depthInit_);
        return tex;
    }
    std::shared_ptr<IRenderTarget> makeRenderTargetWithDepth(uint32_t w, uint32_t h,
            PixelFormat colorFmt) override {
        auto c = std::dynamic_pointer_cast<AppleTexture>(newTexture(w, h, colorFmt));
        auto dep = std::dynamic_pointer_cast<AppleTexture>(
            newDepthTexture(w, h, PixelFormat::Depth32Float));
        if (!c || !dep) return nullptr;
        return std::make_shared<AppleTarget>(c->get(), colorFmt, nil, dep->get(), w, h, false,
                                             true /* fresh depth */);
    }
    std::shared_ptr<IRenderTarget> makeMSAATarget(uint32_t w, uint32_t h, uint32_t samples,
                                                  PixelFormat fmt) override {
        if (samples < 2) return makeRenderTarget(w, h, fmt);
        MTLPixelFormat mfmt = ToMTL(fmt);
        if (mfmt == MTLPixelFormatInvalid) return nullptr;
        MTLTextureDescriptor* md = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:mfmt
                                    width:w height:h mipmapped:NO];
        md.textureType = MTLTextureType2DMultisample;
        md.sampleCount = samples;
        md.usage = MTLTextureUsageRenderTarget;
        md.storageMode = MTLStorageModePrivate;
        id<MTLTexture> msaa = [dev_ newTextureWithDescriptor:md];
        auto res = std::dynamic_pointer_cast<AppleTexture>(newTexture(w, h, fmt));
        if (!msaa || !res) return nullptr;
        // MSAA depth: FBO có depth dùng depth đa mẫu riêng (không sample depth
        // đơn mẫu của FBO). Metal render pass bắt buộc depth attachment cùng
        // sampleCount với color.
        MTLTextureDescriptor* dd = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:
                                    MTLPixelFormatDepth32Float width:w height:h mipmapped:NO];
        dd.textureType = MTLTextureType2DMultisample;
        dd.sampleCount = samples;
        dd.usage = MTLTextureUsageRenderTarget;
        dd.storageMode = MTLStorageModePrivate;
        id<MTLTexture> msaaDepth = [dev_ newTextureWithDescriptor:dd];
        return std::make_shared<AppleTarget>(msaa, fmt, res->get(),
                                             msaaDepth, w, h, true,
                                             true /* depth MSAA fresh → clear lần đầu */,
                                             samples);
    }
    std::shared_ptr<IRenderTarget> makeMSAATargetLayered(uint32_t w, uint32_t h,
            uint32_t layers, uint32_t samples, PixelFormat fmt) override {
        if (samples < 1 || !layers) return nullptr;
        MTLPixelFormat mfmt = ToMTL(fmt);
        if (mfmt == MTLPixelFormatInvalid) return nullptr;
        if (samples < 2) {
            auto res = std::dynamic_pointer_cast<AppleTexture>(newTexture2DArray(w, h, layers, fmt));
            if (!res) return nullptr;
            return std::make_shared<AppleTarget>(res->get(), fmt, res->get(), nil, w, h,
                                                 false, false, 1);
        }
        // MTLTextureType2DMultisampleArray cần GPU family Apple7 (A17/M3+);
        // A11 là Apple4 → tạo texture sẽ abort validation. GL layer xử lý nullptr.
        if (![dev_ supportsFamily:MTLGPUFamilyApple7]) {
            if (log_)
                log_("TGLMT: makeMSAATargetLayered khong ho tro MTLTextureType2DMultisampleArray "
                     "(can Apple7+, A11=Apple4) -> nullptr");
            return nullptr;
        }
        MTLTextureDescriptor* md = [[MTLTextureDescriptor alloc] init];
        md.textureType = MTLTextureType2DMultisampleArray;
        md.pixelFormat = mfmt;
        md.width = w; md.height = h; md.arrayLength = layers;
        md.sampleCount = samples;
        md.usage = MTLTextureUsageRenderTarget;
        md.storageMode = MTLStorageModePrivate;
        id<MTLTexture> msaa = [dev_ newTextureWithDescriptor:md];
        auto res = std::dynamic_pointer_cast<AppleTexture>(newTexture2DArray(w, h, layers, fmt));
        if (!msaa || !res) return nullptr;
        MTLTextureDescriptor* dd = [[MTLTextureDescriptor alloc] init];
        dd.textureType = MTLTextureType2DMultisampleArray;
        dd.pixelFormat = MTLPixelFormatDepth32Float;
        dd.width = w; dd.height = h; dd.arrayLength = layers;
        dd.sampleCount = samples;
        dd.usage = MTLTextureUsageRenderTarget;
        dd.storageMode = MTLStorageModePrivate;
        id<MTLTexture> msaaDepth = [dev_ newTextureWithDescriptor:dd];
        return std::make_shared<AppleTarget>(msaa, fmt, res->get(), msaaDepth, w, h, true,
                                             true, samples);
    }
    std::shared_ptr<IRenderPipeline> makeMSAAPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt, uint32_t samples) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !vsFn || !fsFn || samples < 2) return nullptr;
        std::string key = "msaa|" + std::to_string(samples) + "|" +
                          std::to_string(alVs->identity()) + "|" + vsFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt);
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end()) return std::make_shared<ApplePipeline>(it->second);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:vsFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        MTLRenderPipelineDescriptor* d = basePipelineDesc(vs, fs, fmt, false);
        d.rasterSampleCount = samples;
        NSError* e = nil;
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        if (!pso) {
            if (log_ && e) log_("msaa pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso);
    }
    bool supportsMesh() override {
        // supportsFamily: có từ macOS 10.15; family lạ với OS cũ trả NO an toàn.
        // A11 (Apple4) → false đúng (mesh cần Apple7+ = A17/M3). Vanilla không cần mesh.
        return [dev_ supportsFamily:MTLGPUFamilyApple7];
    }
    bool blitCopy(ITexture* src, ITexture* dst,
            uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
            uint32_t dx, uint32_t dy) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(src);
        AppleTexture* b = dynamic_cast<AppleTexture*>(dst);
        if (!a || !b || !w || !h) return false;
        if (a->pixelFormat() != b->pixelFormat()) return false; // khác format → caller fallback CPU
        if (!blitTex(a->get(), b->get(), sx, sy, w, h, dx, dy, b)) return false;
        // Depth dst: blit ghi nội dung vào dst → first-attach kế tiếp phải LOAD
        // (nếu không takeDepthInit clear trắng — depth copy thành vô nghĩa).
        if (b->pixelFormat() == PixelFormat::Depth32Float ||
            b->pixelFormat() == PixelFormat::Depth24Stencil8)
            b->markDepthInited();
        return true;
    }
    bool blitCopySlices(ITexture* src, ITexture* dst,
            uint32_t sx, uint32_t sy, uint32_t sz,
            uint32_t dx, uint32_t dy, uint32_t dz,
            uint32_t w, uint32_t h, uint32_t d) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(src);
        AppleTexture* b = dynamic_cast<AppleTexture*>(dst);
        if (!a || !b || !w || !h || !d) return false;
        if (a->pixelFormat() != b->pixelFormat()) return false;
        if (!queue_) return false;
        @try {
            flushClearBatch();
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
            if (!blit) return false;
            MTLSize ss = {(NSUInteger)w, (NSUInteger)h, 1};
            const bool src3D = ([a->get() textureType] == MTLTextureType3D);
            const bool dst3D = ([b->get() textureType] == MTLTextureType3D);
            for (uint32_t k = 0; k < d; ++k) {
                // 3D: z nằm trong origin; array: z là slice.
                MTLOrigin so = {(NSUInteger)sx, (NSUInteger)sy,
                                src3D ? (NSUInteger)(sz + k) : 0};
                MTLOrigin dd = {(NSUInteger)dx, (NSUInteger)dy,
                                dst3D ? (NSUInteger)(dz + k) : 0};
                [blit copyFromTexture:a->get()
                          sourceSlice:src3D ? 0 : (NSUInteger)(sz + k)
                          sourceLevel:0 sourceOrigin:so sourceSize:ss
                            toTexture:b->get()
                     destinationSlice:dst3D ? 0 : (NSUInteger)(dz + k)
                     destinationLevel:0 destinationOrigin:dd];
            }
            [blit endEncoding];
            if (cbCompleted_) {
                auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
                [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                    done->fetch_add(1, std::memory_order_relaxed);
                }];
            }
            NoteCommit(cb);
            [cb commit];
            NoteInflightCB(cb);
            b->noteGpuWrite(cb);
            if (b->pixelFormat() == PixelFormat::Depth32Float ||
                b->pixelFormat() == PixelFormat::Depth24Stencil8)
                b->markDepthInited();
            return true;
        } @catch (NSException*) { return false; }
    }
    // Helper dùng chung cho blitCopy + blitTo/FromTarget (target cũng là texture).
    bool blitTex(id<MTLTexture> s, id<MTLTexture> d, uint32_t sx, uint32_t sy, uint32_t w,
                 uint32_t h, uint32_t dx, uint32_t dy, AppleTexture* dstOwner = nullptr) {
        if (!s || !d || !queue_ || !w || !h) return false;
        if (s.pixelFormat != d.pixelFormat) return false;
        @try {
            flushClearBatch(); // p7: clear đang dồn đi trước blit (cùng serial queue)
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
            if (!blit) return false;
            MTLOrigin so = {(NSUInteger)sx, (NSUInteger)sy, 0};
            MTLSize ss = {(NSUInteger)w, (NSUInteger)h, 1};
            MTLOrigin dd = {(NSUInteger)dx, (NSUInteger)dy, 0};
            [blit copyFromTexture:s sourceSlice:0 sourceLevel:0 sourceOrigin:so sourceSize:ss
                        toTexture:d destinationSlice:0 destinationLevel:0 destinationOrigin:dd];
            [blit endEncoding];
            if (cbCompleted_) {
                auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
                [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                    done->fetch_add(1, std::memory_order_relaxed);
                }];
            }
            NoteCommit(cb);
            [cb commit];
            NoteInflightCB(cb); // p6
            if (dstOwner) dstOwner->noteGpuWrite(cb);
            // p5: KHÔNG waitUntilCompleted. Trước đây mỗi frame blit cuối
            // (glBlitFramebuffer → blitToTarget) đều drain toàn bộ pipeline
            // (CB này xếp sau batch vừa commit) → đo gltop#1 = 10.4–22ms/call
            // = CPU/GPU nối tiếp, ~½ frame time. blit là NoWait: thứ tự vẫn đúng
            // vì cùng serial queue (presentTarget/next batch commit sau blit).
            // Mọi đọc CPU sau blit đã có barrier CommitAndWait riêng
            // (gl_framebuffer.cpp / Context::ReadTextureGPU).
            return true;
        } @catch (NSException*) { return false; }
    }
    bool blitToTarget(ITexture* src, IRenderTarget* dst, uint32_t sx, uint32_t sy, uint32_t w,
                      uint32_t h, uint32_t dx, uint32_t dy) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(src);
        AppleTarget* t = dynamic_cast<AppleTarget*>(dst);
        if (!a || !t || !w || !h) return false;
        if (a->pixelFormat() != t->pixelFormat()) return false;
        return blitTex(a->get(), t->color(), sx, sy, w, h, dx, dy);
    }
    bool blitFromTarget(IRenderTarget* src, ITexture* dst, uint32_t sx, uint32_t sy, uint32_t w,
                        uint32_t h, uint32_t dx, uint32_t dy) override {
        AppleTarget* t = dynamic_cast<AppleTarget*>(src);
        AppleTexture* b = dynamic_cast<AppleTexture*>(dst);
        if (!t || !b || !w || !h) return false;
        if (t->pixelFormat() != b->pixelFormat()) return false;
        return blitTex(t->resolve(), b->get(), sx, sy, w, h, dx, dy, b);
    }
    bool generateMipmaps(ITexture* tex) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !queue_) return false;
        @try {
            // Chỉ texture mipmapped mới sinh được; non-mipmapped → false để GL fallback base-level.
            if ([a->get() mipmapLevelCount] <= 1) return false;
            flushClearBatch(); // p7: clear đang dồn đi trước mipgen CB
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
            if (!blit) return false;
            [blit generateMipmapsForTexture:a->get()];
            [blit endEncoding];
            [cb commit];
            [cb waitUntilCompleted];
            return [cb status] == MTLCommandBufferStatusCompleted;
        } @catch (NSException*) { return false; }
    }
    bool updateTexture(ITexture* tex, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || !w || !h) return false;
        // uploadTexBytes() ĐÃ tự thực hiện replaceRegion (shared storage) hoặc
        // staging+blit (managed storage). Trước đây các hàm update* gọi
        // replaceRegion TRƯỚC rồi mới gọi uploadTexBytes ⇒ MỖI lần upload
        // ghi vào texture HAI LẦN ⇒ 2× băng thông upload (đo được:
        // glTexSubImage2D 64×64: 7.55 µs → ~3.9 µs) và trên macOS (Managed
        // storage) lần ghi thứ hai có thể đè mất dữ liệu.
        @try {
            return uploadTexBytes(a->get(), 0, 0, x, y, 0, w, h, data, bytesPerRow, a);
        } @catch (NSException*) { return false; }
    }
    bool updateTextureLevel(ITexture* tex, uint32_t level, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, const void* data,
                            size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || !w || !h || level >= (uint32_t)[a->get() mipmapLevelCount]) return false;
        @try {
            return uploadTexBytes(a->get(), level, 0, x, y, 0, w, h, data, bytesPerRow, a);
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<ITexture> newTextureLevels(uint32_t w, uint32_t h, PixelFormat f,
                                               uint32_t levels) override {
        // App định nghĩa level thừa qua TexImage2D (VD MC 16x16 tới level 5):
        // GL hợp lệ nhưng Metal abort validation cả process. Clamp xuống
        // chain tối đa mà dims hỗ trợ (floor(log2(max(w,h)))+1).
        { uint32_t mx = w > h ? w : h, ml = 1; while (mx > 1) { mx >>= 1; ++ml; }
          if (levels > ml) levels = ml; }
        const NSUInteger maxD = 16384;
        if (w == 0 || h == 0 || w > maxD || h > maxD || levels == 0) return nullptr;
        MTLTextureDescriptor* d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:ToMTL(f)
                                            width:w height:h mipmapped:(levels > 1 ? YES : NO)];
        d.mipmapLevelCount = levels;
        if (f == PixelFormat::R32Sint || f == PixelFormat::R32Uint || f == PixelFormat::R32Float)
            d.usage = MTLTextureUsageShaderRead | MTLTextureUsageShaderWrite;
        else
            d.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead |
                      MTLTextureUsageShaderWrite;
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            d.storageMode = MTLStorageModePrivate;
        else
            d.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = [dev_ newTextureWithDescriptor:d];
        if (!t) return nullptr;
        NoteBigAlloc("tex", (uint64_t)w * h * PixelFormatBytes(f),
                     (uint64_t)w * h * PixelFormatBytes(f));
        auto tex = std::make_shared<AppleTexture>(t, w, h, f);
        if (f == PixelFormat::Depth32Float || f == PixelFormat::Depth24Stencil8)
            tex->trackDepthInit(depthInit_);
        return tex;
    }
    std::shared_ptr<ITexture> newCubeTextureLevels(uint32_t size, uint32_t levels,
                                                    PixelFormat f) override {
        { uint32_t mx = size, ml = 1; while (mx > 1) { mx >>= 1; ++ml; }
          if (levels > ml) levels = ml; } // clamp như newTextureLevels
        if (!size || !levels) return nullptr;
        MTLPixelFormat m = ToMTL(f);
        if (m == MTLPixelFormatInvalid) return nullptr;
        if (m != MTLPixelFormatRGBA8Unorm && m != MTLPixelFormatRGBA8Unorm_sRGB &&
            m != MTLPixelFormatR8Unorm)
            return nullptr;
        MTLTextureDescriptor* d = [MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:m
                                                 size:size mipmapped:(levels > 1 ? YES : NO)];
        d.mipmapLevelCount = levels;
        d.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget |
                  MTLTextureUsageShaderWrite;
        d.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:d]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        return std::make_shared<AppleTexture>(t, size, size, f);
    }
    bool updateCubeFaceLevel(ITexture* tex, uint32_t level, uint32_t face,
            const void* data, size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || face >= 6 || level >= (uint32_t)[a->get() mipmapLevelCount])
            return false;
        @try {
            if ([a->get() textureType] != MTLTextureTypeCube) return false;
            uint32_t s = a->width() >> level;
            if (!s) s = 1;
            return uploadTexBytes(a->get(), level, face, 0, 0, 0, s, s, data, bytesPerRow, a);
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<ITexture> newCubeTexture(uint32_t size, PixelFormat f) override {
        if (!size) return nullptr;
        MTLPixelFormat m = ToMTL(f);
        if (m == MTLPixelFormatInvalid) return nullptr;
        // Chỉ RGBA8/R8 cubemap (panorama vanilla); depth/cube không hỗ trợ.
        if (m != MTLPixelFormatRGBA8Unorm && m != MTLPixelFormatRGBA8Unorm_sRGB &&
            m != MTLPixelFormatR8Unorm)
            return nullptr;
        MTLTextureDescriptor* d = [MTLTextureDescriptor textureCubeDescriptorWithPixelFormat:m
                                                 size:size mipmapped:NO];
        d.usage = MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget |
                  MTLTextureUsageShaderWrite;
        d.storageMode = DefaultTextureStorage();
        id<MTLTexture> t = nil;
        @try { t = [dev_ newTextureWithDescriptor:d]; } @catch (NSException*) { return nullptr; }
        if (!t) return nullptr;
        return std::make_shared<AppleTexture>(t, size, size, f);
    }
    bool updateCubeFace(ITexture* tex, uint32_t face, const void* data,
            size_t bytesPerRow) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(tex);
        if (!a || !data || face >= 6) return false;
        @try {
            if ([a->get() textureType] != MTLTextureTypeCube) return false;
            uint32_t s = a->width();
            return uploadTexBytes(a->get(), 0, face, 0, 0, 0, s, s, data, bytesPerRow, a);
        } @catch (NSException*) { return false; }
    }
    std::shared_ptr<IRenderPipeline> makeMeshPipeline(ILibrary* meshLib, const char* meshFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt) override {
        AppleLibrary* alMesh = dynamic_cast<AppleLibrary*>(meshLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alMesh || !alFs || !meshFn || !fsFn) return nullptr;
        // Gate runtime: OS cũ không có class/API mesh (trả nil → test SKIP, không crash).
        Class cls = NSClassFromString(@"MTLMeshRenderPipelineDescriptor");
        if (!cls) return nullptr;
        SEL sel = @selector(newRenderPipelineStateWithMeshDescriptor:options:reflection:error:);
        if (![dev_ respondsToSelector:sel]) return nullptr;
        std::string key = "mesh|" + std::to_string(alMesh->identity()) + "|" + meshFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt);
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end()) return std::make_shared<ApplePipeline>(it->second);
        }
        id<MTLFunction> mf = [alMesh->get() newFunctionWithName:[NSString stringWithUTF8String:meshFn]];
        id<MTLFunction> ff = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!mf || !ff) return nullptr;
        MTLMeshRenderPipelineDescriptor* desc = [[cls alloc] init];
        desc.meshFunction = mf;
        desc.fragmentFunction = ff;
        desc.colorAttachments[0].pixelFormat = ToMTL(fmt);
        NSError* e = nil;
        id<MTLRenderPipelineState> pso =
            [dev_ newRenderPipelineStateWithMeshDescriptor:desc
                                                  options:MTLPipelineOptionNone
                                               reflection:nil
                                                    error:&e];
        if (!pso) {
            if (log_ && e) log_("mesh pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso);
    }
    std::shared_ptr<IComputePipeline> makeComputePipeline(ILibrary* lib, const char* fn) override {
        AppleLibrary* al = dynamic_cast<AppleLibrary*>(lib);
        if (!al || !fn) return nullptr;
        id<MTLFunction> f = [al->get() newFunctionWithName:[NSString stringWithUTF8String:fn]];
        if (!f) return nullptr;
        NSError* e = nil;
        id<MTLComputePipelineState> pso = [dev_ newComputePipelineStateWithFunction:f error:&e];
        if (!pso) {
            if (log_ && e) log_("compute pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        return std::make_shared<AppleComputePipeline>(pso);
    }
    // (size,type,norm) GL → MTLVertexFormat. Combo ngoài bảng → Invalid (báo nil).
    // A11: bao phủ mọi combo vanilla/Sodium hay dùng (UBYTE/USHORT/SHORT/HALF/UINT/INT).
    MTLVertexFormat ToMTLVertexFormat(uint32_t size, uint32_t type, bool norm) {
        if (type == 0x1406) { // FLOAT
            switch (size) {
                case 1: return MTLVertexFormatFloat;
                case 2: return MTLVertexFormatFloat2;
                case 3: return MTLVertexFormatFloat3;
                case 4: return MTLVertexFormatFloat4;
                default: break;
            }
        } else if (type == 0x1401) { // UNSIGNED_BYTE
            switch (size) {
                case 2: return norm ? MTLVertexFormatUChar2Normalized : MTLVertexFormatUChar2;
                case 3: return norm ? MTLVertexFormatUChar3Normalized : MTLVertexFormatUChar3;
                case 4: return norm ? MTLVertexFormatUChar4Normalized : MTLVertexFormatUChar4;
                default: break;
            }
        } else if (type == 0x1400) { // BYTE
            switch (size) {
                case 2: return norm ? MTLVertexFormatChar2Normalized : MTLVertexFormatChar2;
                case 3: return norm ? MTLVertexFormatChar3Normalized : MTLVertexFormatChar3;
                case 4: return norm ? MTLVertexFormatChar4Normalized : MTLVertexFormatChar4;
                default: break;
            }
        } else if (type == 0x1403) { // UNSIGNED_SHORT
            switch (size) {
                case 2: return norm ? MTLVertexFormatUShort2Normalized : MTLVertexFormatUShort2;
                case 3: return norm ? MTLVertexFormatUShort3Normalized : MTLVertexFormatUShort3;
                case 4: return norm ? MTLVertexFormatUShort4Normalized : MTLVertexFormatUShort4;
                default: break;
            }
        } else if (type == 0x1402) { // SHORT
            switch (size) {
                case 2: return norm ? MTLVertexFormatShort2Normalized : MTLVertexFormatShort2;
                case 3: return norm ? MTLVertexFormatShort3Normalized : MTLVertexFormatShort3;
                case 4: return norm ? MTLVertexFormatShort4Normalized : MTLVertexFormatShort4;
                default: break;
            }
        } else if (type == 0x140B) { // HALF_FLOAT
            switch (size) {
                case 2: return MTLVertexFormatHalf2;
                case 3: return MTLVertexFormatHalf3;
                case 4: return MTLVertexFormatHalf4;
                default: break;
            }
        } else if (type == 0x8368 && size == 4) { // GL_INT_2_10_10_10_REV
            // Packed 4×10-bit signed trong 1 uint32. Metal chỉ có bản Normalized
            // (không có non-normalized) → combo norm trả format, else Invalid.
            if (norm) return MTLVertexFormatInt1010102Normalized;
        } else if (type == 0x8367 && size == 4) { // GL_UNSIGNED_INT_2_10_10_10_REV
            if (norm) return MTLVertexFormatUInt1010102Normalized;
        } else if (type == 0x80E1 && size == 4) { // GL_BGRA (vertex_array_bgra)
            // glVertexAttribPointer type=GL_BGRA → 4×ubyte theo thứ tự BGRA.
            if (norm) return MTLVertexFormatUChar4Normalized_BGRA;
        } else if (type == 0x1405) { // UNSIGNED_INT
            switch (size) {
                case 1: return MTLVertexFormatUInt;
                case 2: return MTLVertexFormatUInt2;
                case 3: return MTLVertexFormatUInt3;
                case 4: return MTLVertexFormatUInt4;
                default: break;
            }
        } else if (type == 0x1404) { // INT
            switch (size) {
                case 1: return MTLVertexFormatInt;
                case 2: return MTLVertexFormatInt2;
                case 3: return MTLVertexFormatInt3;
                case 4: return MTLVertexFormatInt4;
                default: break;
            }
        }
        return MTLVertexFormatInvalid;
    }
    std::shared_ptr<IRenderPipeline> makeCustomPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt,
            const CustomAttrib* attribs, uint32_t nAttribs, uint32_t stride,
            const PipelineOpts* opts = nullptr) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !vsFn || !fsFn) return nullptr;
        // nAttribs==0: draw suy đỉnh từ vertex_id (screenquad), descriptor rỗng hợp lệ.
        if (nAttribs > 0 && !attribs) return nullptr;
        MTLVertexDescriptor* vd = [MTLVertexDescriptor vertexDescriptor];
        bool layoutSeen[31] = {false};
        uint32_t layoutDivisor[31] = {0};
        for (uint32_t i = 0; i < nAttribs && i < 16; ++i) {
            MTLVertexFormat f = ToMTLVertexFormat(attribs[i].size, attribs[i].type,
                                                 attribs[i].normalized);
            if (f == MTLVertexFormatInvalid) return nullptr;
            if (attribs[i].loc >= 31 || attribs[i].bufferIndex >= 31) return nullptr;
            vd.attributes[attribs[i].loc].format = f;
            vd.attributes[attribs[i].loc].offset = attribs[i].offset;
            vd.attributes[attribs[i].loc].bufferIndex = attribs[i].bufferIndex;
            if (!layoutSeen[attribs[i].bufferIndex]) {
                layoutSeen[attribs[i].bufferIndex] = true;
                vd.layouts[attribs[i].bufferIndex].stride =
                    attribs[i].stride ? attribs[i].stride : stride;
                layoutDivisor[attribs[i].bufferIndex] = attribs[i].divisor;
            } else {
                // cùng binding khác divisor → Metal không hỗ trợ (1 stepFunction/layout).
                // Giữ divisor đầu, log để chẩn đoán (vanilla không gặp).
                if (layoutDivisor[attribs[i].bufferIndex] != attribs[i].divisor && log_)
                    log_("makeCustomPipeline: binding divisor mismatch, giữ cái đầu");
            }
        }
        // Áp stepFunction PerInstance cho binding có divisor>0 (instancing chunk/entity).
        for (int b = 0; b < 31; ++b) if (layoutSeen[b]) {
            if (layoutDivisor[b] > 0) {
                vd.layouts[b].stepFunction = MTLVertexStepFunctionPerInstance;
                vd.layouts[b].stepRate = layoutDivisor[b];
            } else {
                vd.layouts[b].stepFunction = MTLVertexStepFunctionPerVertex;
                vd.layouts[b].stepRate = 1;
            }
        }
        // identity() = serial duy nhất theo vòng đời library (KHÔNG phải con
        // trỏ — xem ILibrary::identity()).
        std::string key = "custom|" + std::to_string(alVs ? alVs->identity() : 0ull) + "|" +
                          vsFn + "|" +
                          std::to_string(alFs ? alFs->identity() : 0ull) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt) + "|" + std::to_string(stride) + "|";
        for (uint32_t i = 0; i < nAttribs; ++i)
            key += std::to_string(attribs[i].loc) + "," + std::to_string(attribs[i].size) +
                   "," + std::to_string(attribs[i].type) + "," +
                   std::to_string(attribs[i].normalized ? 1 : 0) + "," +
                   std::to_string(attribs[i].offset) + "," +
                   std::to_string(attribs[i].bufferIndex) + "," +
                   std::to_string(attribs[i].divisor) + "," +
                   std::to_string(attribs[i].stride) + ";";
        bool useDepth = opts && opts->depth;
        bool useStencil = opts && opts->stencil;
        // Metal: format depth/stencil khai báo trong pipeline phải TRÙNG format
        // attachment thật của render pass. Target depth combined (D24S8 →
        // Depth32Float_Stencil8) thì CẢ depth lẫn stencil đều là D32S8; target
        // depth-only thì depth=D32F và stencil=Invalid. Trước đây hardcode
        // (D32F + D32S8) khiến Metal abort "must match" ngay lần draw đầu vào
        // FBO có depth-stencil (crash thật trên iPhone A11).
        PixelFormat dFmt = opts ? opts->depthFmt : PixelFormat::Invalid;
        if (dFmt == PixelFormat::Invalid && useDepth) dFmt = PixelFormat::Depth32Float;
        if (useStencil) dFmt = PixelFormat::Depth24Stencil8;
        bool hasDepthAttach = dFmt != PixelFormat::Invalid;
        uint32_t samples = opts ? opts->samples : 1;
        if (samples < 1) samples = 1;
        if (samples > 4) samples = 4;
        // colorCount explicit từ caller (0 = depth-only FBO, không color).
        // Trước đây 0 bị coi là "chưa set" → fallback 1, rồi lấy fmt depth
        // (Depth32Float/Stencil8) làm colorAttachments[0] → Metal abort.
        uint32_t colorCount = opts ? opts->colorCount : 1;
        if (colorCount > 8) colorCount = 8;
        if (colorCount == 1 && (!opts || opts->colorFmts[0] == PixelFormat::Invalid) &&
            (fmt == PixelFormat::Depth32Float || fmt == PixelFormat::Depth24Stencil8)) {
            colorCount = 0;
        }
        // colorFmts authoritative khi MRT (colorCount>1): 0 = slot rỗng → Invalid
        // (KHÔNG fallback về fmt — PSO khai báo format cho slot không có texture
        // sẽ fail validation của Metal ở render pass). colorCount==1: 0 → fmt.
        auto slotFmt = [&](uint32_t i) -> PixelFormat {
            PixelFormat sf = opts ? opts->colorFmts[i] : PixelFormat::Invalid;
            if (sf != PixelFormat::Invalid) return sf;
            return colorCount > 1 ? PixelFormat::Invalid : fmt;
        };
        static const AttachmentBlend kDefaultBlend{};
        auto slotBlend = [&](uint32_t i) -> const AttachmentBlend& {
            return opts ? opts->blends[i] : kDefaultBlend;
        };
        key += hasDepthAttach ? "D" : "-";
        key += std::to_string((uint32_t)dFmt) + "|";
        key += "S" + std::to_string(samples);
        key += "|AC" + std::to_string((opts && opts->alphaToCoverageEnabled) ? 1 : 0);
        const StencilDesc& sd = opts ? opts->stencilDesc : StencilDesc{};
        if (useStencil) {
            key += "T";
            if (sd.enabled) {
                key += "E";
                auto addFace = [&](const StencilFaceDesc& f) {
                    key += std::to_string(f.func) + "," + std::to_string(f.ref) + "," +
                           std::to_string(f.readMask) + "," + std::to_string(f.writeMask) + "," +
                           std::to_string(f.sfail) + "," + std::to_string(f.dpfail) + "," +
                           std::to_string(f.dppass) + ";";
                };
                addFace(sd.front); addFace(sd.back);
            } else {
                key += "-";
            }
        } else {
            key += "-";
        }
        for (uint32_t i = 0; i < colorCount; ++i) {
            const AttachmentBlend& b = slotBlend(i);
            key += "A" + std::to_string(i) + ":" +
                   std::to_string((uint32_t)slotFmt(i)) +
                   ",W" + std::to_string(b.writeMask) +
                   (b.enabled ? ",B" + std::to_string(b.srcRGB) + "," + std::to_string(b.dstRGB) +
                                    "," + std::to_string(b.srcAlpha) + "," + std::to_string(b.dstAlpha) +
                                    "," + std::to_string(b.rgbOp) + "," + std::to_string(b.alphaOp)
                              : ",b-") + ";";
        }
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end())
                return std::make_shared<ApplePipeline>(it->second, hasDepthAttach, useStencil);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:vsFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        MTLRenderPipelineDescriptor* d = [[MTLRenderPipelineDescriptor alloc] init];
        d.vertexFunction = vs; d.fragmentFunction = fs;
        d.vertexDescriptor = vd;
        // MRT: format + writeMask + blend per-attachment. Slot format Invalid →
        // không gắn (fragment output tương ứng bị bỏ, khớp GL_NONE).
        for (uint32_t i = 0; i < colorCount; ++i) {
            PixelFormat pf = slotFmt(i);
            d.colorAttachments[i].pixelFormat = ToMTL(pf);
            const AttachmentBlend& b = slotBlend(i);
            // GL colorMask bits R=1 G=2 B=4 A=8; MTLColorWriteMask ĐẢO nibble
            // (Red=1<<3, Green=1<<2, Blue=1<<1, Alpha=1<<0 — MTLRenderPipeline.h).
            // Cast thẳng như bản cũ ⇒ mask RGB(7) thành Alpha+Blue+Green: kênh
            // R không bao giờ được ghi (tint đỏ menu + nước chớp trên máy thật;
            // đo được trên Mac Intel: FBO đích giữ màu clear ở kênh R).
            {
                uint32_t g = b.writeMask & 0xFu;
                d.colorAttachments[i].writeMask = (MTLColorWriteMask)(
                    ((g & 1u) ? MTLColorWriteMaskRed : 0) |
                    ((g & 2u) ? MTLColorWriteMaskGreen : 0) |
                    ((g & 4u) ? MTLColorWriteMaskBlue : 0) |
                    ((g & 8u) ? MTLColorWriteMaskAlpha : 0));
            }
            if (b.enabled) {
                d.colorAttachments[i].blendingEnabled = YES;
                d.colorAttachments[i].sourceRGBBlendFactor = ToMTLBlend(b.srcRGB);
                d.colorAttachments[i].destinationRGBBlendFactor = ToMTLBlend(b.dstRGB);
                d.colorAttachments[i].sourceAlphaBlendFactor = ToMTLBlend(b.srcAlpha);
                d.colorAttachments[i].destinationAlphaBlendFactor = ToMTLBlend(b.dstAlpha);
                d.colorAttachments[i].rgbBlendOperation = ToMTLBlendOp(b.rgbOp);
                d.colorAttachments[i].alphaBlendOperation = ToMTLBlendOp(b.alphaOp);
            }
        }
        if (dFmt == PixelFormat::Depth24Stencil8) {
            // Combined: depth và stencil dùng CHUNG texture D32S8, pipeline phải
            // khai báo cả hai cùng format (Metal validation "must match").
            d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
            d.stencilAttachmentPixelFormat = MTLPixelFormatDepth32Float_Stencil8;
        } else if (hasDepthAttach) {
            d.depthAttachmentPixelFormat = ToMTL(dFmt);
        }
        d.rasterSampleCount = samples;
        d.alphaToCoverageEnabled = (opts && opts->alphaToCoverageEnabled) ? YES : NO;
        NSError* e = nil;
        // Chẩn đoán đen màn hình: PSO compile đồng bộ trên render thread, A11 có
        // thể mất hàng giây/shader đầu. Log mỗi lần miss để latestlog thấy được
        // game có đang kẹt ở compile hay không.
        auto t0 = std::chrono::steady_clock::now();
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        long ms =
            (long)std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - t0).count();
        static int nCustomPSO = 0;
        if (log_ && (++nCustomPSO <= 60 || ms > 200))
            log_("[TGLMT] customPSO #" + std::to_string(nCustomPSO) + " " + vsFn + "+" +
                 fsFn + " attrs=" + std::to_string(nAttribs) + " " + std::to_string(ms) +
                 "ms" + (pso ? "" : " NIL"));

        if (!pso) {
            if (log_ && e) log_("custom pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso, hasDepthAttach, useStencil);
    }
    std::shared_ptr<IComputeEncoder> makeComputeEncoder() override {
        if (!queue_) return nullptr;
        flushClearBatch(); // p7: clear đang dồn đi trước compute CB
        id<MTLCommandBuffer> cb = [queue_ commandBuffer];
        if (!cb) return nullptr;
        [cb setLabel:@"compute"];
        auto enc = std::make_shared<AppleComputeEncoder>(cb, log_, diag_);
        // P1 deferred: CB compute phải tính vào in-flight (cbCommitted/cbCompleted)
        // để staging flush biết GPU còn đọc shared memory + ThrottleGpu trừ đúng.
        enc->setCounters(cbCommitted_, cbCompleted_);
        enc->setCommitObserver([this](void* p) {
            RegisterCB((__bridge id<MTLCommandBuffer>)p);
        });
        return enc;
    }
    std::shared_ptr<IDepthStencilState> makeDepthStencilState(uint32_t func, bool write) override {
        // IR cache: chỉ 8 compare func × 2 writeMask = 16 trạng thái. Trước đây mỗi draw
        // tạo mới 1 MTLDepthStencilState (1 GL → 1 Metal alloc). Giờ cache vĩnh viễn.
        uint64_t key = ((uint64_t)func << 1) | (write ? 1u : 0u);
        {
            std::lock_guard<std::mutex> l(dmu_);
            auto it = dcache_.find(key);
            if (it != dcache_.end()) return std::make_shared<AppleDepthStencil>(it->second);
        }
        MTLDepthStencilDescriptor* d = [[MTLDepthStencilDescriptor alloc] init];
        d.depthCompareFunction = ToMTLCompare(func);
        d.depthWriteEnabled = write ? YES : NO;
        id<MTLDepthStencilState> s = [dev_ newDepthStencilStateWithDescriptor:d];
        if (!s) return nullptr;
        { std::lock_guard<std::mutex> l(dmu_); dcache_[key] = s; }
        return std::make_shared<AppleDepthStencil>(s);
    }
    std::shared_ptr<IDepthStencilState> makeDepthStencilStateEx(
            uint32_t func, bool write, bool depthTest, const StencilDesc& stencil) override {
        uint64_t key = ((uint64_t)func << 2) | (write ? 2u : 0u) | (depthTest ? 1u : 0u);
        auto mix = [&](uint64_t& k, uint32_t v) {
            k = k * 1099511628211ull ^ (uint64_t)v;
        };
        mix(key, stencil.enabled ? 1u : 0u);
        if (stencil.enabled) {
            for (const auto* f : {&stencil.front, &stencil.back}) {
                mix(key, f->func); mix(key, (uint32_t)f->ref); mix(key, f->readMask);
                mix(key, f->writeMask); mix(key, f->sfail); mix(key, f->dpfail);
                mix(key, f->dppass);
            }
        }
        {
            std::lock_guard<std::mutex> l(dmu_);
            auto it = dcache_.find(key);
            if (it != dcache_.end()) return std::make_shared<AppleDepthStencil>(it->second);
        }
        MTLDepthStencilDescriptor* d = [[MTLDepthStencilDescriptor alloc] init];
        d.depthCompareFunction = depthTest ? ToMTLCompare(func) : MTLCompareFunctionAlways;
        d.depthWriteEnabled = (depthTest && write) ? YES : NO;
        if (stencil.enabled) {
            auto fill = [](MTLStencilDescriptor* sd, const StencilFaceDesc& f) {
                sd.stencilCompareFunction = ToMTLCompare(f.func);
                sd.stencilFailureOperation = ToMTLStencilOp(f.sfail);
                sd.depthFailureOperation = ToMTLStencilOp(f.dpfail);
                sd.depthStencilPassOperation = ToMTLStencilOp(f.dppass);
                sd.readMask = f.readMask & 0xFFu;
                sd.writeMask = f.writeMask & 0xFFu;
            };
            MTLStencilDescriptor* fd = [[MTLStencilDescriptor alloc] init];
            MTLStencilDescriptor* bd = [[MTLStencilDescriptor alloc] init];
            fill(fd, stencil.front);
            fill(bd, stencil.back);
            d.frontFaceStencil = fd;
            d.backFaceStencil = bd;
        }
        id<MTLDepthStencilState> s = [dev_ newDepthStencilStateWithDescriptor:d];
        if (!s) return nullptr;
        { std::lock_guard<std::mutex> l(dmu_); dcache_[key] = s; }
        return std::make_shared<AppleDepthStencil>(s);
    }
    std::shared_ptr<ISamplerState> makeSampler(const SamplerDesc& sd) override {
        MTLSamplerDescriptor* d = [[MTLSamplerDescriptor alloc] init];
        d.minFilter = ToMTLFilter(sd.minFilter);
        d.magFilter = ToMTLFilter(sd.magFilter);
        d.sAddressMode = ToMTLWrap(sd.sWrap);
        d.tAddressMode = ToMTLWrap(sd.tWrap);
        if (sd.rWrap != 0) d.rAddressMode = ToMTLWrap(sd.rWrap);
        // Mipmap linear khi đủ levels; texture 1 level thì tắt lọc mip để
        // A11 không fetch LOD>0 (fault/đen với minfilter mipmap).
        // Compare sampler (sampler2DShadow): Metal bắt buộc mipFilter=
        // NotMipmapped + min/mag phải nearest/linear; PCF nằm trong hardware.
        if (sd.compareFunc) {
            d.compareFunction = ToMTLCompare(sd.compareFunc);
            d.mipFilter = MTLSamplerMipFilterNotMipmapped;
        } else {
            d.mipFilter = sd.noMip ? MTLSamplerMipFilterNotMipmapped : MTLSamplerMipFilterLinear;
        }
        d.maxAnisotropy = (NSUInteger)(sd.maxAniso >= 1.0f ? sd.maxAniso : 1);
        // LOD clamp theo GL_TEXTURE_MIN_LOD/MAX_LOD (sampler) + BASE/MAX_LEVEL
        // (texture). Minecraft set MAX_LOD=0 cho sampler không mipmap và
        // BASE/MAX_LEVEL=0 cho texture mỗi draw; bỏ qua thì Metal clamp 0..1000.
        d.lodMinClamp = sd.lodMin < 0.0f ? 0.0f : sd.lodMin;
        d.lodMaxClamp = sd.lodMax < d.lodMinClamp ? d.lodMinClamp : sd.lodMax;
        if (sd.noMip) { d.lodMinClamp = 0.0f; d.lodMaxClamp = 0.0f; }
        // GL_ARB_texture_border_clamp: GL_CLAMP_TO_BORDER → Metal clamp-to-border
        // dùng borderColor của sampler. Không set thì Metal lấy mặc định
        // (0,0,0,0) → viền trong suốt, khác màu app đặt trong GL.
        d.borderColor = ToMTLSamplerBorderColor(sd.borderColor);
        id<MTLSamplerState> s = [dev_ newSamplerStateWithDescriptor:d];
        return s ? std::make_shared<AppleSampler>(s) : nullptr;
    }
    std::shared_ptr<IRenderPipeline> makeBlendPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat fmt,
            const AttachmentBlend* blends, uint32_t blendCount) override {
        AppleLibrary* alVs = dynamic_cast<AppleLibrary*>(vsLib);
        AppleLibrary* alFs = dynamic_cast<AppleLibrary*>(fsLib);
        if (!alVs || !alFs || !vsFn || !fsFn) return nullptr;
        std::string key = "blend|" + std::to_string(alVs->identity()) + "|" + vsFn + "|" +
                          std::to_string(alFs->identity()) + "|" + fsFn + "|" +
                          std::to_string((uint32_t)fmt) + "|";
        for (uint32_t i = 0; i < blendCount && i < 8; ++i) {
            const AttachmentBlend& b = blends[i];
            key += b.enabled ? "1" : "0";
            key += "," + std::to_string(b.srcRGB) + "," + std::to_string(b.dstRGB) + "," +
                   std::to_string(b.srcAlpha) + "," + std::to_string(b.dstAlpha) + "," +
                   std::to_string(b.rgbOp) + "," + std::to_string(b.alphaOp) + ";";
        }
        {
            std::lock_guard<std::mutex> l(pmu_);
            auto it = pcache_.find(key);
            if (it != pcache_.end()) return std::make_shared<ApplePipeline>(it->second);
        }
        id<MTLFunction> vs = [alVs->get() newFunctionWithName:[NSString stringWithUTF8String:vsFn]];
        id<MTLFunction> fs = [alFs->get() newFunctionWithName:[NSString stringWithUTF8String:fsFn]];
        if (!vs || !fs) return nullptr;
        MTLRenderPipelineDescriptor* d = basePipelineDesc(vs, fs, fmt, false);
        for (uint32_t i = 0; i < blendCount && i < 8; ++i) {
            const AttachmentBlend& b = blends[i];
            d.colorAttachments[i].blendingEnabled = b.enabled ? YES : NO;
            d.colorAttachments[i].sourceRGBBlendFactor = ToMTLBlend(b.srcRGB);
            d.colorAttachments[i].destinationRGBBlendFactor = ToMTLBlend(b.dstRGB);
            d.colorAttachments[i].sourceAlphaBlendFactor = ToMTLBlend(b.srcAlpha);
            d.colorAttachments[i].destinationAlphaBlendFactor = ToMTLBlend(b.dstAlpha);
            d.colorAttachments[i].rgbBlendOperation = ToMTLBlendOp(b.rgbOp);
            d.colorAttachments[i].alphaBlendOperation = ToMTLBlendOp(b.alphaOp);
            // writeMask: đảo nibble GL→Metal như site chính (trước đây site này
            // không set → default All, sai với draw có glColorMask hạn chế).
            {
                uint32_t g = b.writeMask & 0xFu;
                d.colorAttachments[i].writeMask = (MTLColorWriteMask)(
                    ((g & 1u) ? MTLColorWriteMaskRed : 0) |
                    ((g & 2u) ? MTLColorWriteMaskGreen : 0) |
                    ((g & 4u) ? MTLColorWriteMaskBlue : 0) |
                    ((g & 8u) ? MTLColorWriteMaskAlpha : 0));
            }
        }
        NSError* e = nil;
        id<MTLRenderPipelineState> pso = [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
        if (!pso) {
            if (log_ && e) log_("blend pipeline error: " + std::string([[e localizedDescription] UTF8String]));
            return nullptr;
        }
        { std::lock_guard<std::mutex> l(pmu_); pcache_[key] = pso; }
        return std::make_shared<ApplePipeline>(pso);
    }
    std::shared_ptr<IRenderEncoder> makeRenderEncoder(IRenderTarget* target,
            IRenderPipeline* pipeline, const ClearColor& clear) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        ApplePipeline* ap = dynamic_cast<ApplePipeline*>(pipeline);
        if (!at || !ap || !queue_) return nullptr;
        // Same-CB batching: nối vào batch CB đang dồn thay vì flush + CB riêng.
        // Còn encoder mở trên batch (chồng lấn) → AcquireBatchCB trả nil, rơi
        // về CB riêng ownCB=true như cũ (đường GL không gặp nhánh này).
        bool sharedBatch = false;
        id<MTLCommandBuffer> cb = AcquireBatchCB(&sharedBatch);
        if (!sharedBatch) {
            cb = [queue_ commandBuffer];
            if (!cb) return nullptr;
        }
        [cb setLabel:@"render"];
        MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
        rp.colorAttachments[0].texture = at->color();
        rp.colorAttachments[0].loadAction = MTLLoadActionClear;
        if (at->isMSAA()) {
            // MSAA: render vào multisample texture, resolve về Shared texture để readback.
            rp.colorAttachments[0].resolveTexture = at->resolve();
            rp.colorAttachments[0].storeAction = MTLStoreActionMultisampleResolve;
        } else {
            rp.colorAttachments[0].storeAction = MTLStoreActionStore;
        }
        rp.colorAttachments[0].clearColor = MTLClearColorMake(clear.r, clear.g, clear.b, clear.a);
        // Depth chỉ attach khi pipeline có depth format (TBDR strict sẽ fail nếu lệch).
        // Store (không DontCare) để pass sau Load được trên TBDR.
        if (at->depth() && ap->hasDepth()) {
            rp.depthAttachment.texture = at->depth();
            rp.depthAttachment.loadAction = MTLLoadActionClear;
            rp.depthAttachment.storeAction = MTLStoreActionStore;
            rp.depthAttachment.clearDepth = 1.0;
        }
        if (at->stencil() && ap->hasStencil()) {
            rp.stencilAttachment.texture = at->stencil();
            rp.stencilAttachment.loadAction = MTLLoadActionLoad;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
        }
        ApplyAttachmentPlanes(rp, at);
        ApplySamplePositions(rp, at);
        attachVis(rp);
        id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
        if (!enc) return nullptr;
        [enc setRenderPipelineState:ap->get()];
        if (sharedBatch) ++batchEncCount_;
        return NewRenderEncoder(cb, enc, at->resolve(), /*ownCB=*/!sharedBatch);
    }
    static MTLLoadAction ToMTLLoad(LoadOp o) {
        switch (o) {
            case LoadOp::Load: return MTLLoadActionLoad;
            case LoadOp::DontCare: return MTLLoadActionDontCare;
            default: return MTLLoadActionClear;
        }
    }
    std::shared_ptr<IRenderEncoder> makeRenderEncoderActions(IRenderTarget* target,
            IRenderPipeline* pipeline, const ClearColor& clear, double clearDepth,
            LoadOp colorLoad, LoadOp depthLoad, const LoadOp* slotLoads,
            const ClearColor* slotColors) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        ApplePipeline* ap = dynamic_cast<ApplePipeline*>(pipeline);
        if (!at || !ap || !queue_) return nullptr;
        // Same-CB batching: xem makeRenderEncoder (nối batch, không flush).
        bool sharedBatch = false;
        id<MTLCommandBuffer> cb = AcquireBatchCB(&sharedBatch);
        if (!sharedBatch) {
            cb = [queue_ commandBuffer];
            if (!cb) return nullptr;
        }
        [cb setLabel:@"render"];
        MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
        // MRT: attach theo slot glDrawBuffers; per-slot loadAction/clearColor.
        uint32_t nCols = at->colorCount();
        for (uint32_t i = 0; i < nCols; ++i) {
            id<MTLTexture> ct = at->color(i);
            if (!ct) continue; // slot GL_NONE / texture chưa realize
            rp.colorAttachments[i].texture = ct;
            rp.colorAttachments[i].loadAction =
                slotLoads ? ToMTLLoad(slotLoads[i]) : ToMTLLoad(colorLoad);
            if (at->isMSAA() && i == 0) {
                rp.colorAttachments[i].resolveTexture = at->resolve();
                rp.colorAttachments[i].storeAction = MTLStoreActionMultisampleResolve;
            } else {
                rp.colorAttachments[i].storeAction = MTLStoreActionStore;
            }
            ClearColor cc = slotColors ? slotColors[i] : clear;
            rp.colorAttachments[i].clearColor = MTLClearColorMake(cc.r, cc.g, cc.b, cc.a);
        }
        if (at->depth() && ap->hasDepth()) {
            MTLLoadAction dl = ToMTLLoad(depthLoad);
            if (at->takeDepthFirstClear()) dl = MTLLoadActionClear; // depth Private khởi đầu rác
            rp.depthAttachment.texture = at->depth();
            rp.depthAttachment.loadAction = dl;
            rp.depthAttachment.storeAction = MTLStoreActionStore; // TBDR: Load pass sau cần Store
            rp.depthAttachment.clearDepth = clearDepth;
        }
        if (at->stencil() && ap->hasStencil()) {
            rp.stencilAttachment.texture = at->stencil();
            rp.stencilAttachment.loadAction = MTLLoadActionLoad;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
        }
        ApplyAttachmentPlanes(rp, at);
        ApplySamplePositions(rp, at);
        attachVis(rp);
        id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
        if (!enc) return nullptr;
        [enc setRenderPipelineState:ap->get()];
        if (sharedBatch) ++batchEncCount_;
        return NewRenderEncoder(cb, enc, at->resolve(), /*ownCB=*/!sharedBatch);
    }
    std::shared_ptr<IRenderEncoder> makeRenderEncoderLoad(IRenderTarget* target,
            IRenderPipeline* pipeline) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        ApplePipeline* ap = dynamic_cast<ApplePipeline*>(pipeline);
        if (!at || !ap || !queue_) return nullptr;
        // Same-CB batching: xem makeRenderEncoder (nối batch, không flush).
        bool sharedBatch = false;
        id<MTLCommandBuffer> cb = AcquireBatchCB(&sharedBatch);
        if (!sharedBatch) {
            cb = [queue_ commandBuffer];
            if (!cb) return nullptr;
        }
        [cb setLabel:@"render"];
        MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
        uint32_t nCols = at->colorCount();
        for (uint32_t i = 0; i < nCols; ++i) {
            id<MTLTexture> ct = at->color(i);
            if (!ct) continue;
            rp.colorAttachments[i].texture = ct;
            rp.colorAttachments[i].loadAction = MTLLoadActionLoad;
            if (at->isMSAA() && i == 0) {
                rp.colorAttachments[i].resolveTexture = at->resolve();
                rp.colorAttachments[i].storeAction = MTLStoreActionMultisampleResolve;
            } else {
                rp.colorAttachments[i].storeAction = MTLStoreActionStore;
            }
        }
        if (at->depth() && ap->hasDepth()) {
            MTLLoadAction dl = MTLLoadActionLoad;
            if (at->takeDepthFirstClear()) dl = MTLLoadActionClear;
            rp.depthAttachment.texture = at->depth();
            rp.depthAttachment.loadAction = dl;
            rp.depthAttachment.storeAction = MTLStoreActionStore;
        }
        if (at->stencil() && ap->hasStencil()) {
            rp.stencilAttachment.texture = at->stencil();
            rp.stencilAttachment.loadAction = MTLLoadActionLoad;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
        }
        ApplyAttachmentPlanes(rp, at);
        ApplySamplePositions(rp, at);
        attachVis(rp);
        id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
        if (!enc) return nullptr;
        [enc setRenderPipelineState:ap->get()];
        if (sharedBatch) ++batchEncCount_;
        return NewRenderEncoder(cb, enc, at->resolve(), /*ownCB=*/!sharedBatch);
    }
    // glClear immediate: clear-ONLY pass (không pipeline, không draw). Tôn trọng
    // FBO đang bind; scissor truyền vào để test xác nhận loadAction có clip theo
    // scissor_rect hay không (Metal spec mơ hồ — integration test tự kiểm).
    std::shared_ptr<IRenderEncoder> makeClearEncoder(IRenderTarget* target,
            const ClearColor& clear, double clearDepth, LoadOp colorLoad, LoadOp depthLoad,
            const ScissorRect* scissor, double clearStencil = 0.0,
            LoadOp stencilLoad = LoadOp::DontCare) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        if (!at || !queue_) return nullptr;
        bool anyColor = false;
        for (uint32_t i = 0; i < at->colorCount(); ++i)
            if (at->color(i)) { anyColor = true; break; }
        bool doColor = (colorLoad == LoadOp::Clear) && anyColor;
        bool doDepth = (depthLoad == LoadOp::Clear) && at->depth();
        bool doStencil = (stencilLoad == LoadOp::Clear) && at->stencil();
        if (!doColor && !doDepth && !doStencil) return nullptr;
        // p7 + same-CB batching: clear-ONLY pass nối tiếp vào batch CB đang
        // dồn (chung với render encoder). Metal cho nhiều render encoder
        // trên 1 CB (endEncoding rồi renderCommandEncoderWithDescriptor lần
        // nữa). Đủ batch clear (16) hoặc đủ batch tổng (64) → commit rồi mở
        // CB mới. ownCB=false → encoder chỉ endEncoding, KHÔNG commit (commit
        // do flushClearBatch). Còn encoder batch đang MỞ → CB riêng ownCB=true
        // (Metal cấm encoder chồng lấn trên cùng CB; đường GL luôn end
        // encoder trước khi clear qua EndPendingEncoderOnly).
        const bool useBatch = (batchOpenEnc_ == 0);
        id<MTLCommandBuffer> cb = nil;
        if (useBatch) {
            if (!clrCB_ || clrEncN_ >= kClearBatchMax ||
                batchEncCount_ >= kBatchMaxEncoders) {
                if (clrCB_) flushClearBatch();
                clrCB_ = [queue_ commandBuffer];
                if (!clrCB_) return nullptr;
                clrEncN_ = 0;
                batchEncCount_ = 0; // flush đã reset khi có CB cũ; giữ đúng khi mở mới
            }
            cb = clrCB_;
            ++clrEncN_;
            ++batchEncCount_;
        } else {
            cb = [queue_ commandBuffer];
            if (!cb) return nullptr;
        }
        MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
        // MRT: clear mọi slot có texture (glClear trên FBO ghi đúng các draw
        // buffer đang bật — slots không attach nằm ngoài pass, giữ nguyên).
        uint32_t nCols = at->colorCount();
        for (uint32_t i = 0; i < nCols; ++i) {
            id<MTLTexture> ct = at->color(i);
            if (!ct) continue;
            rp.colorAttachments[i].texture = ct;
            rp.colorAttachments[i].loadAction =
                doColor ? MTLLoadActionClear : MTLLoadActionLoad; // depth-only: giữ color
            if (at->isMSAA() && i == 0) {
                rp.colorAttachments[i].resolveTexture = at->resolve();
                rp.colorAttachments[i].storeAction = MTLStoreActionMultisampleResolve;
            } else {
                rp.colorAttachments[i].storeAction = MTLStoreActionStore;
            }
            rp.colorAttachments[i].clearColor =
                MTLClearColorMake(clear.r, clear.g, clear.b, clear.a);
        }
        if (doDepth) {
            rp.depthAttachment.texture = at->depth();
            rp.depthAttachment.loadAction = MTLLoadActionClear;
            rp.depthAttachment.storeAction = MTLStoreActionStore;
            rp.depthAttachment.clearDepth = clearDepth;
        }
        if (doStencil) {
            rp.stencilAttachment.texture = at->stencil();
            rp.stencilAttachment.loadAction = MTLLoadActionClear;
            rp.stencilAttachment.storeAction = MTLStoreActionStore;
            rp.stencilAttachment.clearStencil = (uint32_t)clearStencil;
        }
        ApplyAttachmentPlanes(rp, at);
        attachVis(rp);
        id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
        if (!enc) return nullptr;
        if (scissor && scissor->w > 0 && scissor->h > 0) {
            MTLScissorRect s = {(NSUInteger)scissor->x, (NSUInteger)scissor->y,
                                (NSUInteger)scissor->w, (NSUInteger)scissor->h};
            [enc setScissorRect:s];
        }
        return NewRenderEncoder(cb, enc, at->resolve(), /*ownCB=*/!useBatch);
    }
    // Fallback chụy: blit từng hàng (đồi để lẟt dắng độ để, đảm hình nhắng).
    bool flipCopy(ITexture* src, ITexture* dst) override {
        AppleTexture* a = dynamic_cast<AppleTexture*>(src);
        AppleTexture* b = dynamic_cast<AppleTexture*>(dst);
        if (!a || !b || !queue_) return false;
        if (a->pixelFormat() != b->pixelFormat()) return false;
        if (!EnsureFlipPipeline(a->pixelFormat())) return false;
        @try {
            flushClearBatch(); // p7: clear đang dồn đi trước flip CB
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
            rp.colorAttachments[0].texture = b->get();
            rp.colorAttachments[0].loadAction = MTLLoadActionDontCare;
            rp.colorAttachments[0].storeAction = MTLStoreActionStore;
            attachVis(rp);
            id<MTLRenderCommandEncoder> enc = [cb renderCommandEncoderWithDescriptor:rp];
            if (!enc) return false;
            [enc setRenderPipelineState:flipPipe_];
            MTLViewport vp = {0.0, 0.0, (double)b->width(), (double)b->height(), 0.0, 1.0};
            [enc setViewport:vp];
            [enc setFragmentTexture:a->get() atIndex:0];
            if (flipSampler_) [enc setFragmentSamplerState:flipSampler_ atIndex:0];
            [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [enc endEncoding];
            if (cbCompleted_) {
                auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
                [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                    done->fetch_add(1, std::memory_order_relaxed);
                }];
            }
            NoteCommit(cb);
            [cb commit];
            [cb waitUntilCompleted];
            return [cb status] == MTLCommandBufferStatusCompleted;
        } @catch (NSException*) { return false; }
    }
    bool PresentRowBlit(id<MTLCommandBuffer> cb, AppleTarget* at, id<CAMetalDrawable> drawable,
                       NSUInteger cw, NSUInteger ch) {
        id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
        if (!blit) return false;
        for (NSUInteger i = 0; i < ch; ++i) {
            MTLOrigin so = {0, ch - 1 - i, 0};
            MTLOrigin dob = {0, i, 0};
            MTLSize sz = {cw, 1, 1};
            [blit copyFromTexture:at->resolve() sourceSlice:0 sourceLevel:0 sourceOrigin:so
                      sourceSize:sz toTexture:drawable.texture destinationSlice:0
                 destinationLevel:0 destinationOrigin:dob];
        }
        [blit endEncoding];
        [cb presentDrawable:drawable];
        if (cbCompleted_) {
            auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        NoteCommit(cb);
        [cb commit];
        return true;
    }
    // ---- Present flip: 1 render pass thay v~1242 blit/h\u00e0ng ----------------
    // MSL: fullscreen triangle, uv.y đảo để đổi GL-order (row 0 = đáy) sang
    // drawable-order (row 0 = trên).
    static const char* kFlipMSL() {
        return
            "#include <metal_stdlib>\n"
            "using namespace metal;\n"
            // Sampler hằng số: dạng sampler(tex, filter::…, address::…) bị MSL
            // từ chối ("no matching constructor") vì đối số lọc/địa chỉ mơ hồ.
            "constexpr sampler kFlipSampler(filter::nearest, address::clamp_to_edge);\n"
            "struct VOut { float4 pos [[position]]; float2 uv; };\n"
            "vertex VOut tglmt_flip_vs(uint vid [[vertex_id]]) {\n"
            "  float2 p = float2(float((vid << 1) & 2), float(vid & 2));\n"
            "  VOut o;\n"
            "  o.pos = float4(p * 2.0 - 1.0, 0.0, 1.0);\n"
            // Metal: đỉnh đáy màn hình (p.y=0) phải lấy hàng ĐÁY của texture
            // (uv.y=1). Texture lưu theo thứ tự ảnh (hàng 0 = trên) nên cần
            // uv.y = p.y. Dùng 1.0-p.y sẽ úp ngược toàn bộ hình.
            "  o.uv = float2(p.x, p.y);\n"
            "  return o;\n"
            "}\n"
            "fragment float4 tglmt_flip_fs(VOut in [[stage_in]],\n"
            "                             texture2d<float> src [[texture(0)]]) {\n"
            "  return src.sample(kFlipSampler, in.uv);\n"
            "}\n";
    }
    bool EnsureFlipPipeline(PixelFormat fmt) {
        if (flipPipe_ && flipFmt_ == (uint32_t)fmt) return true;
        @try {
            NSError* e = nil;
            NSString* src = [NSString stringWithUTF8String:kFlipMSL()];
            id<MTLLibrary> lib = [dev_ newLibraryWithSource:src options:nil error:&e];
            if (!lib) {
                if (log_) log_("flipLib: " + std::string(e ? [[e localizedDescription] UTF8String]
                                                            : "nil"));
                return false;
            }
            id<MTLFunction> vs = [lib newFunctionWithName:@"tglmt_flip_vs"];
            id<MTLFunction> fs = [lib newFunctionWithName:@"tglmt_flip_fs"];
            if (!vs || !fs) {
                if (log_) log_("flipFn: vs/fs nil");
                return false;
            }
            MTLRenderPipelineDescriptor* d = [[MTLRenderPipelineDescriptor alloc] init];
            d.vertexFunction = vs; d.fragmentFunction = fs;
            d.colorAttachments[0].pixelFormat = ToMTL(fmt);
            // Present là copy thuần: tắt blend + ghi đủ 4 kênh tường minh,
            // không trông cậy default của descriptor (tránh PSO kế thừa
            // state lạ sau này nếu descriptor được tái dùng).
            d.colorAttachments[0].blendingEnabled = NO;
            d.colorAttachments[0].writeMask = MTLColorWriteMaskAll;
            id<MTLRenderPipelineState> pso =
                [dev_ newRenderPipelineStateWithDescriptor:d error:&e];
            if (!pso) {
                if (log_) log_("flipPSO: " + std::string(e ? [[e localizedDescription] UTF8String]
                                                            : "nil"));
                return false;
            }
            if (!flipSampler_) {
                MTLSamplerDescriptor* sd = [[MTLSamplerDescriptor alloc] init];
                sd.minFilter = MTLSamplerMinMagFilterNearest;
                sd.magFilter = MTLSamplerMinMagFilterNearest;
                sd.mipFilter = MTLSamplerMipFilterNotMipmapped;
                sd.sAddressMode = MTLSamplerAddressModeClampToEdge;
                sd.tAddressMode = MTLSamplerAddressModeClampToEdge;
                flipSampler_ = [dev_ newSamplerStateWithDescriptor:sd];
            }
            flipPipe_ = pso;
            flipFmt_ = (uint32_t)fmt;
            return true;
        } @catch (NSException* ex) {
            if (log_) log_(std::string("flipEXC: ") + (ex ? [[ex reason] UTF8String] : "?"));
            return false;
        }
    }
    void NoteCommit(id<MTLCommandBuffer> cb) {
        if (cbCommitted_) cbCommitted_->fetch_add(1, std::memory_order_relaxed);
        RegisterCB(cb); // mốc thời gian GPU cho GL_TIME_ELAPSED
    }
    // p7 + same-CB batching: 1 commit cho cả batch (handler + đếm + inflight
    // tracking + observer đóng dấu gen thật cho Context). NoteCommit tăng
    // cbCommitted TRƯỚC observer nên gen Context đọc được là đúng generation
    // của CB batch này; observer chỉ thao tác map nội bộ của Context (không
    // gọi lại device) nên an toàn khi bắn trước [cb commit].
    void FinishCB(id<MTLCommandBuffer> cb) {
        if (!cb) return;
        if (cbCompleted_) {
            auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
            [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                done->fetch_add(1, std::memory_order_relaxed);
            }];
        }
        NoteCommit(cb);
        if (batchCommitObserver_) batchCommitObserver_();
        [cb commit];
        NoteInflightCB(cb);
    }

    // Scissor-region clear (GL parity): blit buffer→texture ghi ĐÚNG vùng —
    // loadAction clear không clip theo scissor (kiểm chứng test_clear_targets).
    // CB retain buffer đã encode → không cần giữ sau commit.
    bool fillRegionColor(IRenderTarget* target, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                         const ClearColor& c) override {
        return fillRegionColorAndDepth(target, x, y, w, h, c, 2.0 /*no depth clear*/);
    }
    bool fillRegionColorAndDepth(IRenderTarget* target, uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                                 const ClearColor& c, double clearDepth) override {
        AppleTarget* at = dynamic_cast<AppleTarget*>(target);
        if (!at || !queue_ || !w || !h) return false;
        if (at->isMSAA()) return false; // blit buffer→texture không ghi được MSAA
        PixelFormat f = at->pixelFormat();
        bool bgra = (f == PixelFormat::BGRA8Unorm);
        if (!bgra && f != PixelFormat::RGBA8Unorm) return false; // sRGB/float/int → fallback
        id<MTLTexture> t = at->resolve();
        if (!t) return false;
        const bool wantDepth = (clearDepth <= 1.0) && (at->depth() != nil);
        // Kẹp vùng vào kích thước texture.
        uint32_t tw = (uint32_t)t.width, th = (uint32_t)t.height;
        if (x >= tw || y >= th) return false;
        if (x + w > tw) w = tw - x;
        if (y + h > th) h = th - y;
        auto to8 = [](double v) -> uint8_t {
            double s = v < 0 ? 0 : (v > 1 ? 1 : v);
            return (uint8_t)(s * 255.0 + 0.5);
        };
        uint8_t px[4] = {to8(c.r), to8(c.g), to8(c.b), to8(c.a)};
        if (bgra) std::swap(px[0], px[2]);
        // stride 256 (rule blit buffer copy); row thật w*4 byte đầu.
        size_t stride = (((size_t)w * 4) + 255) & ~(size_t)255;
        size_t need = stride * h;
        // Pool buffer clear thay vì 1 buffer dùng chung: 1 buffer bị ghi đè
        // trong khi CB blit trước chưa execute → GPU đọc dữ liệu lần ghi sau.
        // Entry chỉ tái dùng khi CB của lần dùng trước đã hoàn tất
        // (commitGen <= completed hiện tại qua shared counters). Pool tối đa
        // kClearBufPoolMax, quá thì cấp buffer tạm không giữ lại; chưa gắn
        // counters thì không biết GPU xong chưa → cấp mới mỗi lần.
        const bool haveCounters = cbCommitted_ && cbCompleted_;
        id<MTLBuffer> clearBuf = nil;
        int clearEntry = -1;
        if (haveCounters) {
            const uint64_t doneNow = cbCompleted_->load(std::memory_order_relaxed);
            const size_t nPool = clearBufPool_.size();
            for (size_t k = 0; k < nPool; ++k) {
                const size_t idx = (clearBufNext_ + k) % nPool;
                const ClearBufEntry& e = clearBufPool_[idx];
                if (e.buf && (size_t)[e.buf length] >= need && e.commitGen <= doneNow) {
                    clearBuf = e.buf;
                    clearEntry = (int)idx;
                    clearBufNext_ = idx + 1;
                    break;
                }
            }
        }
        if (!clearBuf) {
            clearBuf = [dev_ newBufferWithLength:(NSUInteger)need
                                         options:MTLResourceStorageModeShared];
            if (!clearBuf) return false;
            if (haveCounters && clearBufPool_.size() < kClearBufPoolMax) {
                clearBufPool_.push_back(ClearBufEntry{clearBuf, 0});
                clearEntry = (int)clearBufPool_.size() - 1;
                clearBufNext_ = clearBufPool_.size();
            }
        }
        uint8_t* dst = (uint8_t*)[clearBuf contents];
        if (!dst) return false;
        for (uint32_t r = 0; r < h; ++r)
            for (uint32_t x2 = 0; x2 < w; ++x2)
                memcpy(dst + (size_t)r * stride + (size_t)x2 * 4, px, 4);
        @try {
            flushClearBatch(); // p7: clear đang dồn đi trước blit CB (thứ tự queue)
            id<MTLCommandBuffer> cb = [queue_ commandBuffer];
            if (!cb) return false;
            id<MTLBlitCommandEncoder> blit = [cb blitCommandEncoder];
            if (!blit) return false;
            [blit copyFromBuffer:clearBuf sourceOffset:0 sourceBytesPerRow:stride
                 sourceBytesPerImage:stride * h
                       sourceSize:MTLSizeMake(w, h, 1)
                       toTexture:t destinationSlice:0 destinationLevel:0
               destinationOrigin:MTLOriginMake(x, y, 0)];
            [blit endEncoding];
            // Depth clear (nếu có) trong CÙNG command buffer.
            if (wantDepth) {
                MTLRenderPassDescriptor* rp = [MTLRenderPassDescriptor renderPassDescriptor];
                rp.colorAttachments[0].loadAction = MTLLoadActionDontCare;
                rp.colorAttachments[0].storeAction = MTLStoreActionDontCare;
                rp.depthAttachment.texture = at->depth();
                rp.depthAttachment.loadAction = MTLLoadActionClear;
                rp.depthAttachment.storeAction = MTLStoreActionStore;
                rp.depthAttachment.clearDepth = clearDepth;
                attachVis(rp);
                id<MTLRenderCommandEncoder> de = [cb renderCommandEncoderWithDescriptor:rp];
                if (de) [de endEncoding];
            }
            // Handler + đếm: command buffer này cũng phải được tính vào
            // in-flight tracking, nếu không CPU tưởng GPU rảnh và ghi đè
            // shared memory đang bay.
            if (cbCompleted_) {
                auto done = cbCompleted_; // shared_ptr: block giữ bản sao theo giá trị
                [cb addCompletedHandler:^(id<MTLCommandBuffer>) {
                    done->fetch_add(1, std::memory_order_relaxed);
                }];
            }
            NoteCommit(cb);
            // Ghi mốc lần dùng này: committed đã tăng ở NoteCommit nên giá trị
            // hiện tại = generation của CB này; tái dùng khi completed >= mốc.
            if (clearEntry >= 0 && cbCommitted_)
                clearBufPool_[clearEntry].commitGen =
                    cbCommitted_->load(std::memory_order_relaxed);
            [cb commit]; // không wait: thứ tự đảm bảo cùng queue
            return true;
        } @catch (NSException*) {
            return false;
        }
    }
private:
    id<MTLDevice> dev_;
    id<MTLCommandQueue> queue_;
    LogFn log_;
    std::shared_ptr<std::atomic<uint64_t>> cbCommitted_, cbCompleted_;
    uint64_t serial_ = gDeviceSerial.fetch_add(1, std::memory_order_relaxed);
    id<MTLRenderPipelineState> flipPipe_ = nil; // present flip (1 draw thay vì ~1242 blit)
    id<MTLSamplerState> flipSampler_ = nil;
    uint32_t flipFmt_ = 0;
    int presentProbe_ = 0;
    // Pool buffer cho fillRegionColorAndDepth (xem ghi chú ở hàm): xoay vòng,
    // entry chỉ tái dùng khi CB lần dùng trước đã completed.
    struct ClearBufEntry { id<MTLBuffer> buf; uint64_t commitGen = 0; };
    static constexpr size_t kClearBufPoolMax = 16;
    std::vector<ClearBufEntry> clearBufPool_;
    size_t clearBufNext_ = 0;
    std::shared_ptr<AppleBuffer> visWrap_;     // occlusion ANY_SAMPLES (256 slot × 8B)
    // Occlusion query: bộ đếm slot (mỗi draw 1 slot) + tổng số sample.
    static constexpr uint64_t kVisNumSlots = 256;
    bool visCounting_ = false;                     // Metal Counting mode khả dụng
    uint64_t visNextSlot_ = 0;                     // slot kế tiếp (vòng 256)
    uint32_t visQueryId_ = 0;                      // query đang đếm
    std::map<uint32_t, std::vector<uint64_t>> visQuerySlots_; // slot đã dùng / query
    // Sổ command buffer cho mốc thời gian GPU (GL_TIME_ELAPSED).
    static constexpr size_t kGpuCbKeep = 64;        // giữ N CB gần nhất
    std::vector<id<MTLCommandBuffer>> gpuCbs_;      // CB đã commit (theo thứ tự)
    uint64_t gpuCbCount_ = 0;                      // số CB đã commit
    uint64_t gpuCbBase_ = 1;                       // index của gpuCbs_[0]
    std::map<uint32_t, uint64_t> timerStart_;      // mốc A của query TIME_ELAPSED
    std::map<uint32_t, uint64_t> timerEnd_;        // mốc B của query TIME_ELAPSED
    // p7 + same-CB batching: batch CB dùng chung cho clear-ONLY và render
    // encoder. clrCB_ != nil ⟹ chưa commit; mọi method tạo CB riêng phải
    // flushClearBatch() trước (bị chặn êm khi còn encoder mở — xem
    // FlushClearBatchCB). kClearBatchMax chặn riêng chuỗi clear liên tiếp;
    // kBatchMaxEncoders chặn tổng encoder/batch ở 64.
    static constexpr int kClearBatchMax = 16;
    static constexpr int kBatchMaxEncoders = 64;
    id<MTLCommandBuffer> clrCB_ = nil;
    int clrEncN_ = 0;
    int batchEncCount_ = 0;  // tổng encoder (clear + render) trong batch hiện tại
    int batchOpenEnc_ = 0;   // encoder trên batch CB chưa endEncoding (đếm qua end-observer)
    std::function<void()> batchCommitObserver_; // Context: đóng dấu stamps khi batch commit
    uint64_t clrCBCommits_ = 0; // p7: đếm CB clear đã commit (log tỉ lệ dồn)
    std::vector<DrawTrace> trace_;
    std::map<std::string, id<MTLRenderPipelineState>> pcache_;
    std::map<uint64_t, id<MTLDepthStencilState>> dcache_; // IR: 16 depth states cache
    std::mutex dmu_;
    std::shared_ptr<IRenderTarget> defaultTarget_;
    std::shared_ptr<SharedDiag> diag_;
    std::mutex pmu_;
    // Depth textures đã qua first-clear (per-texture). Xem takeDepthInit.
    std::shared_ptr<DepthInitSet> depthInit_ = std::make_shared<DepthInitSet>();
};

std::shared_ptr<IDevice> CreateAppleDevice(LogFn log) {
    id<MTLDevice> d = MTLCreateSystemDefaultDevice();
    if (!d) {
        // Trên máy thật default device không bao giờ nil — nếu nil (thiết bị
        // jailbreak lạ / race khởi tạo), thử toàn bộ danh sách trước khi bỏ.
        // Log rõ để latestlog phân biệt với dylib build thiếu Apple backend.
        if (log) log("TGLMT: MTLCreateSystemDefaultDevice nil, thu MTLCopyAllDevices");
        NSArray<id<MTLDevice>>* all = MTLCopyAllDevices();
        if (log) log("TGLMT: MTLCopyAllDevices count=" + std::to_string(all.count));
        if (all.count > 0) {
            d = all[0];
            if (log) log(std::string("TGLMT: dung fallback device=") + ([d.name UTF8String] ? [d.name UTF8String] : "?"));
        }
    }
    if (!d) {
        if (log) log("TGLMT: khong co MTLDevice (Null fallback)");
        return nullptr; // headless/CI không GPU → caller fallback Null (trung thực)
    }
    return std::make_shared<AppleDevice>(d, log);
}

} // namespace tglmt::metal
#endif
