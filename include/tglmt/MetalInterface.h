#pragma once
// IMetal abstraction — C++ thuần, 2 backend: Apple (ObjC++) và Null (CPU/CI).
// Tương đương 1-1 với metal-cpp (MTL::Device, MTL::Buffer, ...). Khi vendor
// third_party/metal-cpp, các struct này map trực tiếp sang MTL::* mà không đổi API.
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <atomic>

namespace tglmt::metal {

enum class PixelFormat : uint32_t {
    Invalid = 0, RGBA8Unorm = 70, RGBA8Unorm_sRGB = 71, RGBA8Uint = 73,
    BGRA8Unorm = 80, BGRA8Unorm_sRGB = 81,
    Depth32Float = 252, Depth24Stencil8 = 255, Stencil8 = 53,
    R8Unorm = 10, R8Snorm = 12, RG8Unorm = 30, RG8Snorm = 32,
    RGBA8Snorm = 72, RG11B10Float = 92,
    RGBA16Float = 115, RGBA32Float = 125,
    // Số = MTLPixelFormat thật (MTLPixelFormat.h). Trước đây R32Sint/Uint ghi
    // 56/57 (sai; thật 54/53) — vô hại vì ToMTL map theo switch, đã sửa đúng.
    R32Float = 55, R32Sint = 54, R32Uint = 53, // buffer textures (CloudFaces)
    // Buffer textures MC 26.1: samplerBuffer R8I/R8UI/R16I/R16UI/R16F (bug A).
    R8Sint = 14, R8Uint = 13,
    R16Sint = 24, R16Uint = 23, R16Float = 25,
    // --- Format NÉN (số = MTLPixelFormat thật, MTLPixelFormat.h) ---
    // Metal cho phép pixel format nén cho texture 2D/2DArray/Cube; texture nén
    // KHÔNG làm được render target → usage chỉ ShaderRead.
    // BC1/2/3, BC4/5, BC6H/7: iOS 16.4+ (device.supportsBCTextureCompression).
    // ETC2/EAC/ASTC LDR: iOS 8.0+ (mọi GPU Apple).
    BC1_RGBA = 130, BC1_RGBA_sRGB = 131,
    BC2_RGBA = 132, BC2_RGBA_sRGB = 133,
    BC3_RGBA = 134, BC3_RGBA_sRGB = 135,
    BC4_RUnorm = 140, BC4_RSnorm = 141,
    BC5_RGUnorm = 142, BC5_RGSnorm = 143,
    BC6H_RGBFloat = 150, BC6H_RGBUfloat = 151,
    BC7_RGBAUnorm = 152, BC7_RGBAUnorm_sRGB = 153,
    EAC_R11Unorm = 170, EAC_R11Snorm = 172,
    EAC_RG11Unorm = 174, EAC_RG11Snorm = 176,
    EAC_RGBA8 = 178, EAC_RGBA8_sRGB = 179,
    ETC2_RGB8 = 180, ETC2_RGB8_sRGB = 181,
    ETC2_RGB8A1 = 182, ETC2_RGB8A1_sRGB = 183,
    ASTC_4x4_LDR = 204, ASTC_5x4_LDR = 205, ASTC_5x5_LDR = 206,
    ASTC_6x5_LDR = 207, ASTC_6x6_LDR = 208, ASTC_8x5_LDR = 210,
    ASTC_8x6_LDR = 211, ASTC_8x8_LDR = 212, ASTC_10x5_LDR = 213,
    ASTC_10x6_LDR = 214, ASTC_10x8_LDR = 215, ASTC_10x10_LDR = 216,
    ASTC_12x10_LDR = 217, ASTC_12x12_LDR = 218,
};

// Kích thước block của 1 format nén. bytes = byte mỗi block, width/height =
// số texel của block theo trục (ETC2/EAC/DXT/RGTC/BPTC = 4x4; ASTC = 4x4..12x12).
// bytes==0 ⇒ format KHÔNG nén (PixelFormatBytes trả 0 cho các case này).
struct CompressedBlockInfo {
    uint32_t bytes = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};
inline CompressedBlockInfo CompressedBlock(PixelFormat f) {
    switch (f) {
        // 4x4, 8 byte/block: BC1, BC4, ETC2 RGB8/RGB8A1, EAC R11.
        case PixelFormat::BC1_RGBA: case PixelFormat::BC1_RGBA_sRGB:
        case PixelFormat::BC4_RUnorm: case PixelFormat::BC4_RSnorm:
        case PixelFormat::ETC2_RGB8: case PixelFormat::ETC2_RGB8_sRGB:
        case PixelFormat::ETC2_RGB8A1: case PixelFormat::ETC2_RGB8A1_sRGB:
        case PixelFormat::EAC_R11Unorm: case PixelFormat::EAC_R11Snorm:
            return {8, 4, 4};
        // 4x4, 16 byte/block: BC2/BC3, BC5, BC6H, BC7, EAC RG11, EAC RGBA8, ASTC.
        case PixelFormat::BC2_RGBA: case PixelFormat::BC2_RGBA_sRGB:
        case PixelFormat::BC3_RGBA: case PixelFormat::BC3_RGBA_sRGB:
        case PixelFormat::BC5_RGUnorm: case PixelFormat::BC5_RGSnorm:
        case PixelFormat::BC6H_RGBFloat: case PixelFormat::BC6H_RGBUfloat:
        case PixelFormat::BC7_RGBAUnorm: case PixelFormat::BC7_RGBAUnorm_sRGB:
        case PixelFormat::EAC_RG11Unorm: case PixelFormat::EAC_RG11Snorm:
        case PixelFormat::EAC_RGBA8: case PixelFormat::EAC_RGBA8_sRGB:
            return {16, 4, 4};
        // ASTC: block luôn 16 byte, kích thước block thay đổi theo họ.
        case PixelFormat::ASTC_4x4_LDR: return {16, 4, 4};
        case PixelFormat::ASTC_5x4_LDR: return {16, 5, 4};
        case PixelFormat::ASTC_5x5_LDR: return {16, 5, 5};
        case PixelFormat::ASTC_6x5_LDR: return {16, 6, 5};
        case PixelFormat::ASTC_6x6_LDR: return {16, 6, 6};
        case PixelFormat::ASTC_8x5_LDR: return {16, 8, 5};
        case PixelFormat::ASTC_8x6_LDR: return {16, 8, 6};
        case PixelFormat::ASTC_8x8_LDR: return {16, 8, 8};
        case PixelFormat::ASTC_10x5_LDR: return {16, 10, 5};
        case PixelFormat::ASTC_10x6_LDR: return {16, 10, 6};
        case PixelFormat::ASTC_10x8_LDR: return {16, 10, 8};
        case PixelFormat::ASTC_10x10_LDR: return {16, 10, 10};
        case PixelFormat::ASTC_12x10_LDR: return {16, 12, 10};
        case PixelFormat::ASTC_12x12_LDR: return {16, 12, 12};
        default: return {};
    }
}
inline bool PixelFormatIsCompressed(PixelFormat f) { return CompressedBlock(f).bytes != 0; }

// Bytes/texel (level 0) — nguồn sự thật cho bpr readback/guard. Stencil8 trùng
// giá trị R32Uint (53) nên không tách case được → quy ước 4B (xem TexelBytes).
inline size_t PixelFormatBytes(PixelFormat f) {
    switch (f) {
        case PixelFormat::RGBA16Float:
        case PixelFormat::RG8Unorm:
        case PixelFormat::RG8Snorm:
        case PixelFormat::R16Sint:
        case PixelFormat::R16Uint:
        case PixelFormat::R16Float: return 2;
        case PixelFormat::RGBA32Float: return 16;
        case PixelFormat::R8Unorm:
        case PixelFormat::R8Snorm:
        case PixelFormat::R8Sint:
        case PixelFormat::R8Uint: return 1;
        case PixelFormat::Depth32Float:
        case PixelFormat::Depth24Stencil8:
        case PixelFormat::RGBA8Unorm:
        case PixelFormat::RGBA8Unorm_sRGB:
        case PixelFormat::RGBA8Uint:
        case PixelFormat::RGBA8Snorm:
        case PixelFormat::BGRA8Unorm:
        case PixelFormat::BGRA8Unorm_sRGB:
        case PixelFormat::RG11B10Float:
        case PixelFormat::R32Float:
        case PixelFormat::R32Sint:
        case PixelFormat::R32Uint: return 4;
        default: return 0;
    }
}
// GL enum thô (giá trị từ gl.xml) cho blend/sampler — bridge ánh xạ sang MTL*.
// Không include GL header ở đây để giữ IMetal độc lập platform.
struct AttachmentBlend {
    bool enabled = false;
    uint32_t srcRGB = 1;    // GL_ONE
    uint32_t dstRGB = 0;    // GL_ZERO
    uint32_t srcAlpha = 1;
    uint32_t dstAlpha = 0;
    uint32_t rgbOp = 0x8006;   // GL_FUNC_ADD
    uint32_t alphaOp = 0x8006; // GL_FUNC_ADD
    uint32_t writeMask = 0xF;  // glColorMask bits R=1 G=2 B=4 A=8 (= MTLColorWriteMask)
};
struct SamplerDesc {
    uint32_t minFilter = 0x2601; // GL_LINEAR
    uint32_t magFilter = 0x2601; // GL_LINEAR
    uint32_t sWrap = 0x2901;     // GL_REPEAT
    uint32_t tWrap = 0x2901;     // GL_REPEAT
    uint32_t rWrap = 0x2901;     // GL_TEXTURE_WRAP_R
    float maxAniso = 1.0f;
    // noMip=true: texture chỉ có 1 level → tắt lọc mip (NotMipmapped) để
    // A11 không fetch LOD>0 (fault/đen). Đúng cho mọi texture UI 1-level.
    bool noMip = false;
    // LOD clamp từ GL_TEXTURE_MIN_LOD/MAX_LOD (sampler object) và
    // GL_TEXTURE_BASE_LEVEL/MAX_LEVEL (texture object). Minecraft set MAX_LOD=0
    // cho MỌI sampler không mipmap và set BASE/MAX_LEVEL=0 cho mọi texture —
    // bỏ qua thì Metal tự clamp 0..1000 (đọc ngoài atlas, mip sai).
    float lodMin = 0.0f;
    float lodMax = 1000.0f;
    // GL_TEXTURE_COMPARE_MODE = COMPARE_REF_TO_TEXTURE (0x884E) → set
    // MTL sampler compareFunction. Cần cho sampler2DShadow (shadowtex*): thiếu
    // compare thì sample_compare sai/validation fail → mất bóng. 0 = tắt.
    uint32_t compareFunc = 0;
    // GL_ARB_texture_border_clamp: GL_TEXTURE_BORDER_COLOR (0x1004) → Metal
    // MTLSamplerDescriptor.borderColor (float4). Metal CHỈ dùng giá trị này khi
    // address mode = clamp-to-border; không set thì viền lấy màu mặc định
    // (0,0,0,0) ≠ màu app đặt.
    float borderColor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
};
struct ScissorRect {
    uint32_t x = 0;
    uint32_t y = 0;
    uint32_t w = 0;
    uint32_t h = 0;
}; // hệ Metal (origin top-left)
// Attribute cho vertex descriptor tùy biến (M5b VAO→descriptor dùng chính struct này).
// size/type/normalized theo GL enum (size 1..4, type 0x1400..0x1406...), offset byte.
// divisor: 0 = per-vertex, >0 = per-instance (glVertexBindingDivisor/AttribDivisor).
// A11: mọi divisor đều hỗ trợ qua MTLVertexStepFunctionPerInstance + stepRate.
struct CustomAttrib {
    uint32_t loc = 0;
    uint32_t size = 4;
    uint32_t type = 0x1406; // GL_FLOAT
    bool normalized = false;
    uint32_t offset = 0;
    uint32_t bufferIndex = 0; // VAO binding index
    uint32_t stride = 0;      // stride của buffer này (lấy từ attrib đầu tiên dùng nó)
    uint32_t divisor = 0;     // 0 = PerVertex, >0 = PerInstance stepRate
};
// Tùy chọn pipeline cho M5b GL-driven render (depth/blend bake cùng descriptor).
struct StencilFaceDesc {
    uint32_t func = 0x0207;   // GL_ALWAYS
    int32_t ref = 0;
    uint32_t readMask = 0xFF;
    uint32_t writeMask = 0xFF;
    uint32_t sfail = 0x1E00;  // GL_KEEP
    uint32_t dpfail = 0x1E00;
    uint32_t dppass = 0x1E00;
};
struct StencilDesc {
    bool enabled = false;
    StencilFaceDesc front, back;
};
struct PipelineOpts {
    bool depth = false;              // depth test bật (DSS: compare/write)
    // Format depth attachment THẬT của target (Depth32Float hoặc Depth24Stencil8).
    // Metal validation bắt pipeline/pass khớp CHÍNH XÁC format attachment; Invalid
    // = pass không attach depth. Khi stencil bật (target D24S8) cả depth lẫn
    // stencil đều phải là Depth32Float_Stencil8.
    PixelFormat depthFmt = PixelFormat::Invalid;
    uint32_t samples = 1;            // rasterSampleCount (MSAA target)
    bool alphaToCoverageEnabled = false; // GL_SAMPLE_ALPHA_TO_COVERAGE
    // MRT: số color attachment (draw slot) pipeline ghi. Slot không ghi
    // (GL_NONE / không có texture) → colorFmts[i] = Invalid (Metal cho phép slot
    // rỗng giữa các attachment có format).
    uint32_t colorCount = 1;
    PixelFormat colorFmts[8] = {};   // format từng slot; giá trị 0 → dùng `fmt` truyền vào
    // Stencil attachment có trong render pass (Depth24Stencil8). Stencil test
    // bật/tắt nằm trong `stencilDesc`; tách để pipeline/pass luôn khớp format.
    bool stencil = false;
    StencilDesc stencilDesc;
    // Per-attachment: blending (glEnablei/glBlendFunci) + writeMask (glColorMaski).
    // writeMask áp dụng cả khi enabled=false (glColorMask độc lập với blend).
    AttachmentBlend blends[8];
};

class ISamplerState {
public:
    virtual ~ISamplerState() = default;
};
class IDepthStencilState {
public:
    virtual ~IDepthStencilState() = default;
};
enum class PrimitiveType : uint8_t {
    Point=0, Line=1, LineStrip=2, Triangle=3, TriangleStrip=4,
    Fan=5,    // GL_TRIANGLE_FAN — Metal không có fan; trace giữ đúng, GPU expand ở EmitDraw (M5b)
    Patches=6 // GL_PATCHES — đường tessellation drawPatches (xem gl_tess_xfb)
};
enum class IndexType : uint8_t { UInt16=0, UInt32=1 };
enum class StorageMode : uint8_t { Shared=0, Managed=1, Private=2, Memoryless=3 };
enum class LoadAction : uint8_t { DontCare=0, Load=1, Clear=2 };
enum class StoreAction : uint8_t { DontCare=0, Store=1, MultisampleResolve=2 };

struct Viewport { double x,y,w,h,n,f; };
struct ClearColor { double r,g,b,a; };
// DrawTrace: first = vertexStart (non-indexed) hoặc 0 (indexed).
// A11/vanilla: chunk mesh dùng glDrawArrays(first!=0) nhiều → phải trace đúng.
struct DrawTrace { PrimitiveType prim; uint32_t count; uint32_t instanceCount; bool indexed; uint32_t first = 0;};
enum class LoadOp : uint8_t { Load = 0, Clear = 1, DontCare = 2 };

class IBuffer {
public:
    virtual ~IBuffer() = default;
    virtual void* contents() = 0;
    virtual const void* contents() const = 0;
    virtual size_t length() const = 0;
    virtual void didModifyRange(size_t off, size_t len) = 0;
};

class ITexture {
public:
    virtual ~ITexture() = default;
    virtual uint32_t width() const = 0;
    virtual uint32_t height() const = 0;
    // P3: depth của texture 3D (GL_TEXTURE_3D / sampler3D). 2D/cube → 1.
    virtual uint32_t depth() const { return 1; }
    virtual PixelFormat pixelFormat() const = 0;
    // Texture nén (BC/ETC2/EAC/ASTC): nội dung là block nén, không phải texel.
    // Backend khác (Null) trả false → GL layer biết phải giữ shadow CPU.
    virtual bool isCompressed() const { return false; }
    // Số mip level trên GPU (quyết định lọc mip an toàn; default 1).
    virtual uint32_t levelCount() const { return 1; }
    // FBO attachment của texture 3D: render pass dùng chính MTLTextureType3D +
    // depthPlane/level (Metal không cho tạo view 2D từ 3D).
    virtual uint32_t attachmentSlice() const { return 0; }
    virtual uint32_t attachmentLevel() const { return 0; }
    // GL_EXT_texture_swizzle: trả view texture áp MTLTextureSwizzle (0=Zero,
    // 1=One, 2=Red, 3=Green, 4=Blue, 5=Alpha), cache theo combo.
    // r==2,g==3,b==4,a==5 (identity) hoặc backend không hỗ trợ → nullptr
    // (caller dùng texture gốc).
    virtual std::shared_ptr<ITexture> swizzledView(uint8_t, uint8_t, uint8_t, uint8_t) {
        return nullptr;
    }
    // P10 ARB_texture_view: tạo texture view chia sẻ storage (mip/slice subset,
    // format reinterpret). Trả nullptr nếu không hỗ trợ (caller fallback share base).
    // baseLevel/baseSlice + counts theo Metal newTextureViewWithPixelFormat.
    virtual std::shared_ptr<ITexture> textureView(PixelFormat fmt, uint32_t baseLevel,
                                                 uint32_t levelCount, uint32_t baseSlice,
                                                 uint32_t sliceCount) {
        (void)fmt; (void)baseLevel; (void)levelCount; (void)baseSlice; (void)sliceCount;
        return nullptr;
    }
    // View 2D của một layer/face/slice (FBO glFramebufferTextureLayer).
    virtual std::shared_ptr<ITexture> textureLayerView(uint32_t level, uint32_t layer) {
        (void)level; (void)layer; return nullptr;
    }
    // Đánh dấu depth texture đã có nội dung hợp lệ (GPU blit/full-define vào).
    // Backend có cơ chế "first-attach clear" cho depth Private (Apple: takeDepthInit)
    // phải gọi khi texture được ghi nội dung trước lần dùng làm depth attachment
    // — không thì lần attach đầu clear trắng nội dung vừa copy (Iris depth copy).
    virtual void markDepthInited() {}
};

using LogFn = std::function<void(const std::string&)>;

class IEncoder {
public:
    virtual ~IEncoder() = default;
    virtual void setViewport(const Viewport& vp) = 0;
    virtual void drawPrimitives(PrimitiveType t, uint32_t start, uint32_t count, uint32_t instances=1) = 0;
    virtual void drawIndexed(PrimitiveType t, uint32_t count, IndexType it, IBuffer* ib, size_t off, uint32_t instances=1) = 0;
    virtual void setVertexBuffer(IBuffer* b, size_t off, uint32_t idx) = 0;
    virtual void endEncoding() = 0;
};

// --- M5: render pipeline API (offscreen render + readback cho pixel-compare) ---
// Thêm không phá vỡ: Null backend dùng default (trả nullptr), Apple backend cài thật.
class ILibrary {
public:
    virtual ~ILibrary() = default;
    // Định danh ỔN ĐỊNH của library, dùng làm khoá cache pipeline.
    //
    // KHÔNG được dùng con trỏ làm identity: `glLinkProgram` giải phóng
    // ILibrary cũ rồi tạo mới, và allocator thường TRẢ LẠI ĐÚNG ĐỊA CHỈ CŨ
    // cho object mới ⇒ cache key trùng ⇒ tái dùng pipeline compile từ shader
    // CŨ (shader mới không bao giờ có hiệu lực, không có lỗi nào báo).
    // Backend thật phải trả về một số thứ tự duy nhất cho mỗi lần tạo.
    virtual uint64_t identity() const { return (uint64_t)(uintptr_t)this; }
};

class IRenderPipeline {
public:
    virtual ~IRenderPipeline() = default;
    // IR lowering: handle native (id<MTLRenderPipelineState> *) để so sánh pipeline
    // giống nhau mà không cần rebuild key. Apple trả (uint64_t)pso, Null trả 0.
    virtual uint64_t nativeHandle() const { return 0; }
};

class IRenderTarget {
public:
    virtual ~IRenderTarget() = default;
    virtual uint32_t width() const = 0;
    virtual uint32_t height() const = 0;
    // Đọc pixel RGBA8. Trả false khi backend không hỗ trợ.
    virtual bool readback(void* dst, size_t bytesPerRow) = 0;
    // Format color thật của target (cho pipeline khớp + present kiểm tra).
    virtual PixelFormat pixelFormat() const { return PixelFormat::RGBA8Unorm; }
    // Target có depth attachment không (để gộp clear màu+depth 1 command buffer).
    virtual bool hasDepth() const { return false; }
    // Target có stencil attachment không (combined Depth24Stencil8).
    virtual bool hasStencil() const { return false; }
    // Format CHÍNH XÁC của depth attachment (Metal bắt pipeline khớp tuyệt đối).
    // Mặc định suy ra từ hasDepth()/hasStencil(); backend override nếu cần.
    virtual PixelFormat depthFormat() const {
        if (hasStencil()) return PixelFormat::Depth24Stencil8;
        return hasDepth() ? PixelFormat::Depth32Float : PixelFormat::Invalid;
    }
    // MSAA: số sample của attachment (1 = non-MSAA).
    virtual uint32_t sampleCount() const { return 1; }
    // ARB_sample_locations: vị trí sample tuỳ biến theo pixel (x,y trong [0,1]).
    // count=0 → dùng default của Metal. Backend không hỗ trợ: no-op.
    virtual void setSamplePositions(const float* xy, uint32_t count) {
        (void)xy; (void)count;
    }
    // MSAA 2D array: chọn layer cho attachment/resolve (array texture).
    virtual void setColorAttachmentLayer(uint32_t slot, uint32_t layer) { (void)slot; (void)layer; }
    virtual void setDepthAttachmentLayer(uint32_t layer) { (void)layer; }
    // Texture color đang render (MSAA: texture multisample, không phải resolve).
    virtual ITexture* colorTexture(uint32_t slot = 0) { (void)slot; return nullptr; }
    // Texture resolve của target MSAA (nullptr = không có/không hỗ trợ).
    virtual std::shared_ptr<ITexture> resolvedTexture() { return nullptr; }
    // MRT: số slot color đang attach theo glDrawBuffers (>=1).
    virtual uint32_t colorCount() const { return 1; }
};

class IRenderEncoder {
public:
    virtual ~IRenderEncoder() = default;
    virtual void setViewport(const Viewport& vp) = 0;
    virtual void setVertexBuffer(IBuffer* b, size_t off, uint32_t idx) = 0;
    // IR lowering: đổi pipeline GIỮA các draw trong cùng encoder (batching).
    // Encoder mới đã có pipeline từ makeRenderEncoder*; hàm này chỉ dùng khi
    // reuse encoder và pipeline thực sự đổi (dirty). Null backend: no-op.
    virtual void setPipeline(IRenderPipeline* p) { (void)p; }
    // Stencil ref front/back — GL cho phép ref khác nhau giữa 2 mặt.
    virtual void setStencilReference(int front, int back) { (void)front; (void)back; }
    virtual void drawPrimitives(PrimitiveType t, uint32_t start, uint32_t count, uint32_t instances = 1) = 0;
    virtual void drawIndexed(PrimitiveType t, uint32_t count, IndexType it, IBuffer* ib, size_t off, uint32_t instances = 1) = 0;
    // gl_BaseInstance: Metal base_instance áp cho instance_id. Default bỏ qua
    // (backend cũ/null), Apple backend override để Voxy MDIC dùng drawId.
    virtual void drawPrimitivesBaseInstance(PrimitiveType t, uint32_t start, uint32_t count,
                                            uint32_t instances, uint32_t baseInstance) {
        (void)baseInstance;
        drawPrimitives(t, start, count, instances);
    }
    virtual void drawIndexedBaseInstance(PrimitiveType t, uint32_t count, IndexType it, IBuffer* ib,
                                         size_t off, uint32_t instances, uint32_t baseInstance) {
        (void)baseInstance;
        drawIndexed(t, count, it, ib, off, instances);
    }
    // Kết thúc encode + commit + chờ GPU xong (kèm blit-synchronize để readback an toàn).
    virtual bool endAndCommit() = 0;
    // Kết thúc + commit KHÔNG đợi (cho nhiều draw/frame; thứ tự đảm bảo bởi cùng
    // queue; readback/present ở cuối frame vẫn đúng). Default = endAndCommit.
    virtual bool endAndCommitNoWait() { return endAndCommit(); }
    // Tessellation: factor buffer (setTessellationFactorBuffer) + drawPatches
    // (patchIndexBuffer nil, instanceCount 1). Default no-op (Null backend).
    virtual void setTessellationFactorBuffer(IBuffer* b, size_t off, size_t stride) {
        (void)b; (void)off; (void)stride;
    }
    virtual void drawPatches(uint32_t controlPoints, uint32_t patchStart, uint32_t patchCount) {}
    // Raster thay thế đúng hành vi (Metal có sẵn, GL chỉ cần bake khác cách):
    virtual void setTriangleFillModeLines(bool lines) { (void)lines; } // glPolygonMode LINE
    virtual void setScissorRect(const ScissorRect& r) { (void)r; }     // glScissor
    virtual void setDepthStencilState(IDepthStencilState* s) { (void)s; } // glDepthFunc/Mask
    // glPolygonOffset / glPolygonOffsetClamp (ARB_polygon_offset_clamp):
    // Metal setDepthBias:slopeScale:clamp: — bias là hằng số, slopeScale nhân
    // với derivative. Null backend: no-op.
    // max-depth-slope, clamp là giá trị lớn nhất bias được phép (0 = không clamp).
    virtual void setDepthBias(float bias, float slopeScale, float clamp) {
        (void)bias; (void)slopeScale; (void)clamp;
    }
    virtual void setFragmentTexture(ITexture* t, uint32_t idx) { (void)t; (void)idx; }
    virtual void setFragmentSamplerState(ISamplerState* s, uint32_t idx) { (void)s; (void)idx; }
    virtual void setVertexTexture(ITexture* t, uint32_t idx) { (void)t; (void)idx; }
    virtual void setVertexSamplerState(ISamplerState* s, uint32_t idx) { (void)s; (void)idx; }
    virtual void setFragmentBuffer(IBuffer* b, size_t off, uint32_t idx) {
        (void)b; (void)off; (void)idx;
    }
    // Inline ≤4KB (Metal setFragmentBytes) — dùng cho fixed-function sample mask.
    virtual void setFragmentBytes(const void* p, size_t n, uint32_t idx) {
        (void)p; (void)n; (void)idx;
    }
    // Cull (glCullFace/glFrontFace): enabled=false → MTLCullModeNone.
    // cullModeGL: GL_BACK/GL_FRONT; frontFaceGL: GL_CCW/GL_CW.
    virtual void setCullMode(bool enabled, uint32_t cullModeGL, uint32_t frontFaceGL) {
        (void)enabled; (void)cullModeGL; (void)frontFaceGL;
    }
    // GL_DEPTH_CLAMP (ARB_depth_clamp): clamp=true → MTLDepthClipModeClamp
    // (depth vượt near/far KHÔNG bị clip); false → clip (mặc định GL).
    virtual void setDepthClipMode(bool clamp) { (void)clamp; }
    // Occlusion ANY_SAMPLES (EXT_occlusion_query_boolean): Metal
    // setVisibilityResultMode:Boolean + setVisibilityResultBuffer. Buffer shared
    // (unified memory A11) → CPU đọc được sau khi GPU xong. enable=false → ModeDisabled.
    // Backend có đếm được SỐ sample (Metal Counting mode) thì ghi số sample;
    // không thì ghi boolean. enable=false → ModeDisabled.
    virtual void setVisibilityResult(IBuffer* b, uint64_t off, bool enable) {
        (void)b; (void)off; (void)enable;
    }
    // Cấp offset slot visibility cho draw kế tiếp (Metal: mỗi draw ghi 1 slot
    // RIÊNG để cộng dồn ra tổng số sample của cả query — Metal ghi đè nếu
    // nhiều draw dùng chung offset). Không có provider → dùng offset truyền vào.
    virtual void setVisibilitySlotProvider(std::function<uint64_t()>) {}
    // Báo device "CB này vừa commit" (void* = id<MTLCommandBuffer> ở backend Metal)
    // — device dùng để lấy mốc thời gian GPU cho GL_TIME_ELAPSED.
    virtual void setCommitObserver(std::function<void(void*)>) {}
    // Blend color (glBlendColor) cho factors CONSTANT_*.
    virtual void setBlendColor(float r, float g, float b, float a) {
        (void)r; (void)g; (void)b; (void)a;
    }
    // Mesh draw: 1D grid `groups` threadgroup (mỗi group 1×1×1 thread cho gsMesh).
    // Chỉ gọi khi pipeline là mesh; API yếu (respondsToSelector) trên OS cũ.
    virtual void drawMesh(uint32_t groups) { (void)groups; }
};

// Compute (cho composite emulation như LogicOp-ROP, XFB-capture M5b).
class IComputePipeline {
public:
    virtual ~IComputePipeline() = default;
};
class IComputeEncoder {
public:
    virtual ~IComputeEncoder() = default;
    virtual void setPipeline(IComputePipeline* p) { (void)p; }
    virtual void setTexture(ITexture* t, uint32_t idx) { (void)t; (void)idx; }
    virtual void setSamplerState(ISamplerState* s, uint32_t idx) { (void)s; (void)idx; }
    virtual void setBuffer(IBuffer* b, uint32_t idx) { (void)b; (void)idx; }
    // P9: bind với byte offset (atomic counter layout(offset) trong buffer).
    // Default bỏ qua offset (backend cũ); Apple override dùng offset thật.
    virtual void setBuffer(IBuffer* b, uint32_t idx, size_t offset) { (void)offset; setBuffer(b, idx); }
    virtual void dispatch2D(uint32_t w, uint32_t h) { (void)w; (void)h; }
    // P6f: dispatch 3D với threadsPerThreadgroup từ layout(local_size) của compute shader.
    // Default → dispatch2D (tg 8x8x1) cho backend không override.
    virtual void dispatch3D(uint32_t gx, uint32_t gy, uint32_t gz,
                            uint32_t tx, uint32_t ty, uint32_t tz) {
        (void)gz; (void)tx; (void)ty; (void)tz;
        dispatch2D(gx, gy);
    }
    // P-Tess T4: dispatch theo THREADGROUP (không phải thread) — TCS cần
    // đúng 1 threadgroup/patch để barrier() đồng bộ N invocation.
    virtual void dispatchGroups3D(uint32_t gx, uint32_t gy, uint32_t gz,
                                  uint32_t tx, uint32_t ty, uint32_t tz) {
        (void)gz; (void)tx; (void)ty; (void)tz;
        dispatch2D(gx, gy);
    }
    // P1 glDispatchComputeIndirect: dispatch với num_workgroups (3×uint32, GL ≡
    // MTLDispatchThreadgroupsIndirectArguments) đọc từ GPU buffer tại byte offset.
    // threadsPerThreadgroup từ layout(local_size) của shader. Default: no-op.
    virtual void dispatchThreadgroupsIndirect(IBuffer* b, size_t offset,
                                              uint32_t tx, uint32_t ty, uint32_t tz) {
        (void)b; (void)offset; (void)tx; (void)ty; (void)tz;
    }
    // P1 deferred compute: end encoder nhưng GIỮ command buffer mở (chưa commit)
    // để dồn nhiều dispatch / hoặc commit sau tại điểm cần thứ tự. Default →
    // endAndCommit (backend cũ giữ nguyên hành vi sync, vẫn đúng).
    virtual void endEncodingNoCommit() { endAndCommit(); }
    // P1: commit CB đang giữ (sau endEncodingNoCommit), không waitUntilCompleted.
    virtual void commitNoWait() {}
    virtual bool endAndCommit() { return false; }
    // Báo device "CB này vừa commit" (void* = id<MTLCommandBuffer> ở backend Metal)
    // — device dùng để lấy mốc thời gian GPU cho GL_TIME_ELAPSED.
    virtual void setCommitObserver(std::function<void(void*)>) {}
};

class IDevice {
public:
    virtual ~IDevice() = default;
    virtual std::string name() const = 0;
    // Thông tin hiển thị F3 (GL_RENDERER): tên model thô từ MTLDevice
    // ("Apple A11 GPU" / "Intel UHD Graphics 630"); "" = backend không biết.
    virtual std::string gpuModelName() const { return ""; }
    // Tầng GPU family cao nhất device hỗ trợ (Apple1.. / Mac1..) cho nhãn
    // "Metal N" trên F3; 0 = không xác định được.
    virtual int metalFamilyTier() const { return 0; }
    // Phiên bản OS chủ ("iOS 16.7.16" / "macOS 15.7.7") cho F3; "" nếu lạ.
    virtual std::string osVersionString() const { return ""; }
    virtual bool isNull() const = 0;
    // Serial ổn định theo từng device object (phân biệt device trong cache
    // key phía GL). Apple: bộ đếm toàn cục tăng mỗi lần tạo device; Null: 1.
    virtual uint64_t deviceSerial() const { return 0; }
    // Bộ nhớ process còn dùng được (iOS: os_proc_available_memory). (size_t)-1 =
    // backend không biết. Context dùng để trim shadow CPU trước alloc lớn thay vì
    // để Jetsam giết app (iPhone 8 Plus, limit ~2.1GB).
    virtual size_t availableMemoryBytes() const { return (size_t)-1; }
    // Metal getDefaultSamplePositions (macOS 10.13/iOS 11): trả 2*count float
    // (x,y) trong [0,1]. Null backend giữ nguyên out (caller default 0.5).
    virtual void getDefaultSamplePositions(uint32_t count, float* outXY) {
        (void)count; (void)outXY;
    }
    virtual bool supportsProgrammableSamplePositions() const { return false; }
    // GL_MAX_TESS_GEN_LEVEL thật của backend: Apple3/4 (A9-A11) = 16,
    // Apple5+/Mac = 64. Không clamp lên 64 vì PSO sẽ abort khi factor >16.
    virtual uint32_t maxTessellationFactor() const { return 64; }
    virtual std::shared_ptr<IBuffer> newBuffer(size_t len, StorageMode m) = 0;
    virtual std::shared_ptr<IBuffer> newBufferWithBytes(const void* p, size_t len, StorageMode m) = 0;
    // Occlusion ANY_SAMPLES: buffer visibility dùng chung cho mọi render pass.
    // Đính trên MTLRenderPassDescriptor (không set được sau khi tạo encoder);
    // encoder chỉ đổi setVisibilityResultMode:offset:. Null backend → nullptr.
    virtual IBuffer* visibilityBuffer() { return nullptr; }
    // ---- Occlusion query: số sample thật (GL_SAMPLES_PASSED) ----
    // Metal visibility buffer ghi kết quả theo offset 8 byte: mode Counting =
    // SỐ sample pass depth+stencil, mode Boolean = 0/1. Mỗi draw ghi đè offset
    // của nó → muốn có TỔNG của cả query thì mỗi draw phải ghi 1 slot riêng.
    // beginVisibilityQuery(id): bắt đầu query mới (mở bộ đếm slot).
    // visibilitySampleTotal(id): tổng số sample của query (đọc sau khi GPU
    // xong). 0 = query chưa có draw / backend không đếm được số.
    virtual void beginVisibilityQuery(uint32_t queryId) { (void)queryId; }
    virtual uint64_t visibilitySampleTotal(uint32_t queryId) { (void)queryId; return 0; }
    // Backend có hỗ trợ đếm số sample không (Metal Counting mode chỉ có trên
    // GPU family Apple3+; GPU cũ chỉ có Boolean). Không có → GL_SAMPLES_PASSED
    // không có số để trả (trả 0, không giả số).
    virtual bool visibilityCountingSupported() const { return false; }
    // ---- Đo thời gian GPU cho GL_TIME_ELAPSED ----
    // Metal chỉ có timestamp ở ranh giới command buffer (MTLCommandBuffer.
    // GPUStartTime/GPUEndTime — macOS 10.15+/iOS 10.3+), không có mốc ở giữa
    // buffer. TGLMT tách lệnh của query vào CB riêng (flush ở glBegin/
    // glEndQuery) rồi đo chênh lệch giữa hai mốc trên đồng hồ GPU.
    // beginTimerQuery(id): mốc A = CB chứa lệnh TRƯỚC query (đã flush).
    // endTimerQuery(id): mốc B = CB chứa lệnh TRONG query (đã flush).
    // timerQueryElapsedNs(id): ns đo được (đọc sau khi GPU xong hết).
    virtual void beginTimerQuery(uint32_t queryId) { (void)queryId; }
    virtual void endTimerQuery(uint32_t queryId) { (void)queryId; }
    virtual uint64_t timerQueryElapsedNs(uint32_t queryId) { (void)queryId; return 0; }
    // GL_GPU_DISJOINT_EXT (0x8FBB): TRUE nếu số đo TIME_ELAPSED không đáng tin
    // (thiết bị không có timestamp GPU) → app phải bỏ qua kết quả đo.
    virtual bool timerQueryDisjoint(uint32_t queryId) { (void)queryId; return true; }
    // Query đã xong chưa — đọc KHÔNG chặn (không đợi GPU). Cần cho
    // GL_QUERY_RESULT_AVAILABLE: MC poll mỗi frame; nếu ta chờ GPU mỗi lần
    // thì mất frame rate (stall toàn bộ pipeline).
    virtual bool timerQueryReady(uint32_t queryId) { (void)queryId; return false; }
    virtual std::shared_ptr<ITexture> newTexture(uint32_t w, uint32_t h, PixelFormat f) = 0;
    // Texture NÉN: pixel format phải là format nén (CompressedBlock().bytes>0).
    // data = block nén của level 0, bytesPerRow = số byte MỘT HÀNG block
    // (ceil(w/blockW) * bytesPerBlock), levels = số mip level cấp phát.
    // Default nullptr → backend không tạo texture nén được; GL layer giữ
    // shadow CPU và texture không có GPU (sample ra đen, không crash).
    virtual std::shared_ptr<ITexture> newCompressedTexture(uint32_t w, uint32_t h, PixelFormat f,
            uint32_t levels, const void* data, size_t bytesPerRow) {
        (void)w; (void)h; (void)f; (void)levels; (void)data; (void)bytesPerRow;
        return nullptr;
    }
    // Ghi vùng block nén vào texture nén (CompressedTexSubImage*). Vùng phải
    // canh theo block. bytesPerRow = byte/hàng block của vùng đó.
    virtual bool updateCompressedTexture(ITexture* tex, uint32_t level, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) {
        (void)tex; (void)level; (void)x; (void)y; (void)w; (void)h;
        (void)data; (void)bytesPerRow;
        return false;
    }
    virtual std::shared_ptr<ITexture> newTextureLevels(uint32_t w, uint32_t h, PixelFormat f,
                                                       uint32_t levels) {
        (void)levels; return newTexture(w, h, f);
    }
    virtual std::shared_ptr<IEncoder> makeEncoder() = 0;
    virtual void commitAndWait() = 0;
    // Apple: 2 bộ đếm command buffer đã commit / đã execute xong
    // (addCompletedHandler), giữ bằng shared_ptr để handler capture theo
    // giá trị và sống lâu hơn cả device lẫn Context tạm. Context dùng để
    // biết còn bao nhiêu frame đang bay mà KHÔNG cần commitAndWait mỗi
    // frame (giữ pipelining + giảm latency).
    virtual void setCommandBufferCounters(
            std::shared_ptr<std::atomic<uint64_t>> committed,
            std::shared_ptr<std::atomic<uint64_t>> completed) {
        (void)committed; (void)completed;
    }
    // p6: CB đã commit nhưng chưa chắc GPU xong. Context dùng để chờ ĐÚNG CB CŨ
    // NHẤT (waitOldestInflight) thay vì commitAndWait — commitAndWait tạo CB mới
    // rồi đợi nó ⇒ phải đợi cả (gap+1) frame GPU, đo được stall 23.1ms/frame
    // = 45% dt ở p5. Default no-op (Null backend).
    virtual size_t inflightCount() const { return 0; }
    virtual bool waitOldestInflight() { return false; }
    virtual void clearInflight() {}
    // p7: clear-ONLY pass đang dồn trong 1 command buffer chưa commit. Backend
    // nào không dồn (Null) → no-op. Backend dồn PHẢI gọi trước mỗi lần tạo CB
    // mới để commit order = thứ tự gọi GL (queue Metal tuần tự theo commit).
    virtual void flushClearBatch() {}
    // Same-CB batching: device gọi observer này MỖI lần commit command buffer
    // batch dùng chung (render + clear encoders, Apple backend). Context dùng
    // để đóng dấu lại pool/texture stamps bằng generation THẬT của batch CB
    // tại thời điểm commit (thay cho đóng dấu lúc FlushPendingEncoder khi
    // mỗi encoder còn CB riêng). Default no-op: Null backend không bao giờ
    // commit batch → observer không bao giờ bắn, Context fallback (đóng dấu
    // + xoá list ở full flush) chịu trách nhiệm.
    virtual void setBatchCommitObserver(std::function<void()>) {}
    // p7: số command buffer clear-ONLY đã commit (đo tỉ lệ dồn: clears/clearCBs).
    virtual uint64_t clearBatchCommits() const { return 0; }
    virtual const std::vector<DrawTrace>& drawTrace() const = 0;
    virtual void clearTrace() = 0;
    // M5 render API — default nullptr (Null backend không GPU).
    virtual std::shared_ptr<ILibrary> compileLibrary(const std::string& msl, std::string& errLog) {
        (void)msl; errLog = "render pipeline unsupported on this backend"; return nullptr;
    }
    // 6-arg: vs và fs từ 2 library riêng (chuẩn spirv-cross: mỗi stage 1 file MSL).
    virtual std::shared_ptr<IRenderPipeline> makeRenderPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt, bool usesStageIn = true) {
        (void)vsLib; (void)vsFn; (void)fsLib; (void)fsFn; (void)colorFmt; (void)usesStageIn;
        return nullptr;
    }
    // 4-arg: cùng 1 library cho cả 2 stage (vd triangle.metal) — delegate, giữ tương thích.
    virtual std::shared_ptr<IRenderPipeline> makeRenderPipeline(ILibrary* lib, const char* vsFn,
            const char* fsFn, PixelFormat colorFmt) {
        return makeRenderPipeline(lib, vsFn, lib, fsFn, colorFmt);
    }
    virtual std::shared_ptr<IRenderTarget> makeRenderTarget(uint32_t w, uint32_t h, PixelFormat f) {
        (void)w; (void)h; (void)f; return nullptr;
    }
    // viewport của IRenderEncoder theo hệ Metal (origin top-left, depth 0..1).
    // Caller (sau này là StateTracker M5b) chịu trách nhiệm flip-y/convert từ GL.
    virtual std::shared_ptr<IRenderEncoder> makeRenderEncoder(IRenderTarget* target,
            IRenderPipeline* pipeline, const ClearColor& clear) {
        (void)target; (void)pipeline; (void)clear; return nullptr;
    }
    // Tessellation (MSL spec §5.1.1.1 post-tess vertex fn + §5.2.3.2 patch inputs,
    // MTLTriangleTessellationFactorsHalf; API có từ iOS 10/macOS 10.12):
    // pipeline triangle-domain, partition Integer, factor Half, step PerPatch.
    // factors 1.0 = passthrough đúng hành vi GL tess level 1; TCS tính factors
    // động cần M5b thực thi program (ghi rõ, không giả).
    virtual std::shared_ptr<IRenderPipeline> makeTessPipeline(ILibrary* vsLib, const char* postTessFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt, uint32_t controlPoints,
            uint32_t samples = 1, const PixelFormat* colorFmts = nullptr,
            uint32_t colorCount = 1, uint32_t partitionMode = 0, bool depth = false,
            bool usesStageIn = true) {
        (void)vsLib; (void)postTessFn; (void)fsLib; (void)fsFn; (void)colorFmt;
        (void)controlPoints; (void)samples; (void)colorFmts; (void)colorCount;
        (void)partitionMode; (void)depth; (void)usesStageIn;
        return nullptr;
    }
    // Depth/stencil state (glDepthFunc/glDepthMask → MTLCompareFunction + writeMask).
    virtual std::shared_ptr<IDepthStencilState> makeDepthStencilState(uint32_t func, bool writeMask) {
        (void)func; (void)writeMask; return nullptr;
    }
    // Mở rộng: depth test/write + stencil front/back. Default giữ hành vi cũ.
    virtual std::shared_ptr<IDepthStencilState> makeDepthStencilStateEx(
            uint32_t func, bool write, bool depthTest, const StencilDesc& stencil) {
        (void)depthTest; (void)stencil;
        return makeDepthStencilState(func, write);
    }
    // Pipeline cho target có depth (depthAttachmentPixelFormat=Depth32Float khớp pass).
    virtual std::shared_ptr<IRenderPipeline> makeDepthPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt, bool usesStageIn = true) {
        (void)vsLib; (void)vsFn; (void)fsLib; (void)fsFn; (void)colorFmt; (void)usesStageIn;
        return nullptr;
    }
    // Render target kèm depth (color Shared + depth Private, store DontCare).
    virtual std::shared_ptr<IRenderTarget> makeRenderTargetWithDepth(uint32_t w, uint32_t h,
            PixelFormat colorFmt) {
        (void)w; (void)h; (void)colorFmt; return nullptr;
    }
    // Pipeline có blending (glBlendFunc/Equation per-attachment → MTLBlendFactor/Operation).
    virtual std::shared_ptr<IRenderPipeline> makeBlendPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt,
            const AttachmentBlend* blends, uint32_t blendCount) {
        (void)vsLib; (void)vsFn; (void)fsLib; (void)fsFn; (void)colorFmt;
        (void)blends; (void)blendCount; return nullptr;
    }
    // Sampler (glSamplerParameter* + ARB_anisotropy → MTLSamplerDescriptor).
    virtual std::shared_ptr<ISamplerState> makeSampler(const SamplerDesc& d) {
        (void)d; return nullptr;
    }
    // Depth texture riêng (Private) cho mục đích khác readback trực tiếp.
    virtual std::shared_ptr<ITexture> newDepthTexture(uint32_t w, uint32_t h, PixelFormat f) {
        return newTexture(w, h, f);
    }
    // Texture kèm dữ liệu (replaceRegion sau tạo) — cho texturing E2E.
    virtual std::shared_ptr<ITexture> newTextureWithBytes(uint32_t w, uint32_t h, PixelFormat f,
            const void* data, size_t bytesPerRow) {
        (void)data; (void)bytesPerRow;
        return newTexture(w, h, f);
    }
    // MSAA target (multisample Private + resolve Shared, storeActionMultisampleResolve).
    virtual std::shared_ptr<IRenderTarget> makeMSAATarget(uint32_t w, uint32_t h,
            uint32_t samples, PixelFormat fmt = PixelFormat::RGBA8Unorm) {
        (void)w; (void)h; (void)samples; (void)fmt; return nullptr;
    }
    // MSAA 2D array: color/depth 2DMultisampleArray + resolve 2DArray.
    virtual std::shared_ptr<IRenderTarget> makeMSAATargetLayered(uint32_t w, uint32_t h,
            uint32_t layers, uint32_t samples, PixelFormat fmt = PixelFormat::RGBA8Unorm) {
        (void)w; (void)h; (void)layers; (void)samples; (void)fmt; return nullptr;
    }
    // Mesh pipeline thay thế GS (Metal 3+, MTLMeshRenderPipelineDescriptor).
    // Trả nullptr khi thiết bị/OS không hỗ trợ (test SKIP, không crash).
    virtual std::shared_ptr<IRenderPipeline> makeMeshPipeline(ILibrary* meshLib, const char* meshFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt) {
        (void)meshLib; (void)meshFn; (void)fsLib; (void)fsFn; (void)colorFmt; return nullptr;
    }
    // Khả năng THỰC THI mesh (khác với tạo pipeline thành công!): Intel tạo được
    // pipeline nhưng vẽ ra đen (đã quan sát). Gate đúng: Apple7+ (thực nghiệm:
    // Intel KBL Apple7=0/Metal3=1; Metal3 family KHÔNG đủ).
    virtual bool supportsMesh() { return false; }
    // Compute pipeline/encoder (composite emulation: LogicOp-ROP, XFB-capture M5b).
    virtual std::shared_ptr<IComputePipeline> makeComputePipeline(ILibrary* lib, const char* fn) {
        (void)lib; (void)fn; return nullptr;
    }
    virtual std::shared_ptr<IComputeEncoder> makeComputeEncoder() { return nullptr; }
    // Pipeline với vertex descriptor tùy biến (VAO M5b; test proof dùng trước).
    // opts=nullptr → pipeline thường (tương thích cũ).
    virtual std::shared_ptr<IRenderPipeline> makeCustomPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt,
            const CustomAttrib* attribs, uint32_t nAttribs, uint32_t stride,
            const PipelineOpts* opts = nullptr) {
        (void)vsLib; (void)vsFn; (void)fsLib; (void)fsFn; (void)colorFmt;
        (void)attribs; (void)nAttribs; (void)stride; (void)opts; return nullptr;
    }
    // Bọc texture sẵn có thành render target (FBO attach / ReadPixels GPU).
    // depth=nullptr khi không có depth.
    virtual std::shared_ptr<IRenderTarget> wrapAsTarget(ITexture* color, ITexture* depth) {
        (void)color; (void)depth; return nullptr;
    }
    // MRT: nColors slot theo đúng thứ tự glDrawBuffers; slot null (GL_NONE /
    // texture chưa realize) được phép xen kẽ. Default build: chỉ hỗ trợ 1 slot.
    virtual std::shared_ptr<IRenderTarget> wrapAsTarget(const ITexture* const* colors,
            uint32_t nColors, ITexture* depth) {
        return wrapAsTarget(nColors ? const_cast<ITexture*>(colors[0]) : nullptr, depth);
    }
    // Encoder giữ nội dung cũ (LoadActionLoad) — cho draw thứ 2+ trong frame.
    // Default: encoder clear đen (fallback vô hại).
    virtual std::shared_ptr<IRenderEncoder> makeRenderEncoderLoad(IRenderTarget* target,
            IRenderPipeline* pipeline) {
        return makeRenderEncoder(target, pipeline, ClearColor{0, 0, 0, 1});
    }
    // Encoder với load action riêng color/depth (glClear mask). Default: clear cả hai.
    // MRT: slotLoads/slotColors (n phần tử theo slot glDrawBuffers) override
    // per-attachment — nullptr → dùng colorLoad/clear cho mọi slot.
    virtual std::shared_ptr<IRenderEncoder> makeRenderEncoderActions(IRenderTarget* target,
            IRenderPipeline* pipeline, const ClearColor& clear, double clearDepth,
            LoadOp colorLoad, LoadOp depthLoad, const LoadOp* slotLoads = nullptr,
            const ClearColor* slotColors = nullptr) {
        (void)clearDepth; (void)depthLoad; (void)slotLoads; (void)slotColors;
        if (colorLoad == LoadOp::Load) return makeRenderEncoderLoad(target, pipeline);
        return makeRenderEncoder(target, pipeline, clear);
    }
    // Encoder clear-ONLY (không draw → không pipeline): glClear tôn trọng FBO
    // đang bind NGAY tại chỗ, thay vì "clear cho draw tiêu thụ" (deferred) —
    // deferred làm clear mất khi 2 glClear liên tiếp và áp sai target khi draw
    // kế tiếp ở FBO khác (sky đen, sprite atlas bị wipe). scissor=nullptr →
    // clear toàn attachment; scissor≠nullptr → thử tôn trọng vùng (GL scissor).
    // Trả nullptr → caller fallback deferred (Null backend).
    virtual std::shared_ptr<IRenderEncoder> makeClearEncoder(IRenderTarget* target,
            const ClearColor& clear, double clearDepth, LoadOp colorLoad, LoadOp depthLoad,
            const ScissorRect* scissor, double clearStencil = 0.0,
            LoadOp stencilLoad = LoadOp::DontCare) {
        (void)target; (void)clear; (void)clearDepth;
        (void)colorLoad; (void)depthLoad; (void)scissor;
        (void)clearStencil; (void)stencilLoad;
        return nullptr;
    }
    // Clear màu theo TỌA ĐỘ TARGET (hệ Metal, top-left). Nguyên nhân: Metal
    // loadAction=Clear KHÔNG clip theo setScissorRect (đã kiểm chứng integration
    // test) → scissor-clear của GL (GuiItemAtlas region) cần ghi đúng vùng.
    // Chỉ format unorm 4-byte (RGBA8/BGRA8, không sRGB) + non-MSAA; ngược lại
    // → false (caller fallback clear toàn attachment, có diag).
    virtual bool fillRegionColor(IRenderTarget* target, uint32_t x, uint32_t y, uint32_t w,
                                 uint32_t h, const ClearColor& c) {
        (void)target; (void)x; (void)y; (void)w; (void)h; (void)c;
        return false;
    }
    // Vùng màu + clear depth trong MỘT command buffer. GuiItemAtlas clear 1 ô
    // / item / frame (~300 lần) — tách 2 command buffer + 1 MTLBuffer mỗi ô vừa
    // nặng vừa dễ chạm giới hạn submissions của iOS (CB bị bỏ ⇒ atlas đổ trống).
    virtual bool fillRegionColorAndDepth(IRenderTarget* target, uint32_t x, uint32_t y, uint32_t w,
                                         uint32_t h, const ClearColor& c, double clearDepth) {
        (void)target; (void)x; (void)y; (void)w; (void)h; (void)c; (void)clearDepth;
        return false;
    }
    // Default target cho FBO 0 (app/shell đặt; GL render vào đây).
    virtual void setDefaultRenderTarget(std::shared_ptr<IRenderTarget> t) { (void)t; }
    virtual std::shared_ptr<IRenderTarget> defaultRenderTarget() { return nullptr; }
    // Ghi nhận draw gần nhất (prog/vao/fbo) để handler lỗi GPU bất đồng bộ có
    // ngữ cảnh prog đầu tiên fault (A11 ban submissions sau fault hàng loạt).
    virtual void noteDrawContext(const std::string& s) { (void)s; }
    // Lật dọc 1 texture (memory GL-order: hàng 0 = đáy) sang texture đích
    // (drawable-order: hàng 0 = trên) bằng 1 render pass. Cùng shader/pipeline
    // với presentTarget — tách riêng để test được hướng lật trên GPU thật.
    virtual bool flipCopy(ITexture* src, ITexture* dst) { (void)src; (void)dst; return false; }
    // Present target lên màn hình qua CAMetalLayer* (void* để giữ header thuần C++).
    // Trả false khi layer/target không hợp lệ.
    virtual bool presentTarget(IRenderTarget* target, void* metalLayer) {
        (void)target; (void)metalLayer; return false;
    }
    // Pipeline cho MSAA: rasterSampleCount phải khớp attachment (validation Metal),
    // ngược lại resolve cho ra pixel tối/sai (đã quan sát thực tế).
    virtual std::shared_ptr<IRenderPipeline> makeMSAAPipeline(ILibrary* vsLib, const char* vsFn,
            ILibrary* fsLib, const char* fsFn, PixelFormat colorFmt, uint32_t samples) {
        (void)vsLib; (void)vsFn; (void)fsLib; (void)fsFn; (void)colorFmt;
        (void)samples; return nullptr;
    }
    // Blit copy rect (glBlitFramebuffer): copy vùng (sx,sy,w,h) sang (dx,dy).
    // A11 TBDR: dùng blitCommandEncoder copyFromTexture (không scale).
    // Scale (srcSize != dstSize) trả false để caller fallback CPU.
    virtual bool blitCopy(ITexture* src, ITexture* dst,
            uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
            uint32_t dx, uint32_t dy) {
        (void)src; (void)dst; (void)sx; (void)sy; (void)w; (void)h; (void)dx; (void)dy;
        return false;
    }
    // Copy nhiều slice/depth plane (3D hoặc 2D array): mỗi lớp gọi Metal blit
    // copy một slice. Mặc định false để backend Null/khác fallback CPU.
    virtual bool blitCopySlices(ITexture* src, ITexture* dst,
            uint32_t sx, uint32_t sy, uint32_t sz,
            uint32_t dx, uint32_t dy, uint32_t dz,
            uint32_t w, uint32_t h, uint32_t d) {
        (void)src; (void)dst; (void)sx; (void)sy; (void)sz;
        (void)dx; (void)dy; (void)dz; (void)w; (void)h; (void)d;
        return false;
    }
    // Blit với default framebuffer tham gia (composite cuối menu ra màn hình):
    // FBO→màn hình và màn hình→FBO. Cùng size + COLOR → GPU copy thật;
    // còn lại false để caller giữ hành vi cũ + log rõ.
    virtual bool blitToTarget(ITexture* src, IRenderTarget* dst,
            uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
            uint32_t dx, uint32_t dy) {
        (void)src; (void)dst; (void)sx; (void)sy; (void)w; (void)h; (void)dx; (void)dy;
        return false;
    }
    virtual bool blitFromTarget(IRenderTarget* src, ITexture* dst,
            uint32_t sx, uint32_t sy, uint32_t w, uint32_t h,
            uint32_t dx, uint32_t dy) {
        (void)src; (void)dst; (void)sx; (void)sy; (void)w; (void)h; (void)dx; (void)dy;
        return false;
    }
    // Sinh mipmap GPU (glGenerateMipmap → generateMipmapsForTexture).
    // Texture phải được tạo với mipmapped=YES + đủ levels, không thì trả false.
    virtual bool generateMipmaps(ITexture* tex) {
        (void)tex; return false;
    }
    // Cập nhật vùng texture GPU từ CPU (glTexSubImage* → replaceRegion).
    // Trả false khi backend không hỗ trợ / vùng sai.
    virtual bool updateTexture(ITexture* tex, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) {
        (void)tex; (void)x; (void)y; (void)w; (void)h; (void)data; (void)bytesPerRow;
        return false;
    }
    virtual bool updateTextureLevel(ITexture* tex, uint32_t level, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) {
        if (level == 0) return updateTexture(tex, x, y, w, h, data, bytesPerRow);
        (void)tex; (void)x; (void)y; (void)w; (void)h; (void)data; (void)bytesPerRow;
        return false;
    }
    // P3: texture 3D (GL_TEXTURE_3D — Iris custom texture + sampler3D). Default
    // fallback 2D (Null backend test vẫn chạy); Apple tạo MTLTextureType3D.
    virtual std::shared_ptr<ITexture> newTexture3D(uint32_t w, uint32_t h, uint32_t d, PixelFormat f) {
        (void)d; return newTexture(w, h, f);
    }
    // Texture 2D array (GL_TEXTURE_2D_ARRAY): default fallback 2D cho Null.
    virtual std::shared_ptr<ITexture> newTexture2DArray(uint32_t w, uint32_t h,
                                                        uint32_t layers, PixelFormat f) {
        return newTexture3D(w, h, layers, f);
    }
    // Immutable/legacy mip chain cho array/3D. Default giữ hành vi cũ (1 level)
    // để Null backend không cần cấp phát mip; Apple override tạo đủ level.
    virtual std::shared_ptr<ITexture> newTexture2DArrayLevels(uint32_t w, uint32_t h,
                                                              uint32_t layers,
                                                              uint32_t levels, PixelFormat f) {
        (void)levels;
        return newTexture2DArray(w, h, layers, f);
    }
    virtual std::shared_ptr<ITexture> newTexture3DLevels(uint32_t w, uint32_t h,
                                                         uint32_t d, uint32_t levels,
                                                         PixelFormat f) {
        (void)levels;
        return newTexture3D(w, h, d, f);
    }
    // Upload MỘT slice z của texture 3D (glTexSubImage3D lặp per-slice).
    virtual bool updateTexture3D(ITexture* tex, uint32_t z, uint32_t x, uint32_t y,
            uint32_t w, uint32_t h, const void* data, size_t bytesPerRow) {
        (void)tex; (void)z; (void)x; (void)y; (void)w; (void)h; (void)data; (void)bytesPerRow;
        return false;
    }
    // Upload slice z ở mip level >0 (array: slice = layer; 3D: z trong origin).
    virtual bool updateTexture3DLevel(ITexture* tex, uint32_t level, uint32_t z,
            uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void* data,
            size_t bytesPerRow) {
        (void)level;
        return updateTexture3D(tex, z, x, y, w, h, data, bytesPerRow);
    }
    // Cubemap cho panorama vanilla (samplerCube + texturecube<float> MSL):
    // 6 faces RGBA8/R8, upload từng face. Không hỗ trợ → nullptr/false để
    // caller giữ hành vi cũ + log rõ (trước đây placeholder 2D + skip bind =
    // panorama đen + có thể GPU fault trên A11).
    virtual std::shared_ptr<ITexture> newCubeTexture(uint32_t size, PixelFormat f) {
        (void)size; (void)f; return nullptr;
    }
    virtual std::shared_ptr<ITexture> newCubeTextureLevels(uint32_t size, uint32_t levels,
                                                            PixelFormat f) {
        (void)levels;
        return newCubeTexture(size, f);
    }
    virtual bool updateCubeFace(ITexture* tex, uint32_t face, const void* data,
            size_t bytesPerRow) {
        (void)tex; (void)face; (void)data; (void)bytesPerRow;
        return false;
    }
    virtual bool updateCubeFaceLevel(ITexture* tex, uint32_t level, uint32_t face,
            const void* data, size_t bytesPerRow) {
        (void)level;
        return updateCubeFace(tex, face, data, bytesPerRow);
    }
};

// Factory: backend="null" luôn có; backend="apple" chỉ khả dụng trên macOS/iOS (USE_APPLE_METAL=1).
std::shared_ptr<IDevice> CreateDevice(const std::string& backend, LogFn log = nullptr);

} // namespace tglmt::metal
