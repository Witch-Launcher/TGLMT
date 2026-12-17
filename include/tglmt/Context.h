#pragma once
// GL Context — một context / thread (như GLX/WGL context). Giữ ErrorTracker,
// StateTracker, ObjectRegistry, Metal device, và mọi object store (buffer data,
// texture desc, shader source, program linkage, VAO layout, FBO attachments...).
// File này là trái tim TGLMT; mọi gl* đều đi qua Context::Current().
#include "tglmt/gl46_types.h"
#include "tglmt/ErrorTracker.h"
#include "tglmt/ObjectRegistry.h"
#include "tglmt/StateTracker.h"
#include "tglmt/MetalInterface.h"
#include "tglmt/GLSLConverter.h"
#include "tglmt/VersionGate.h"
#include "tglmt/LegacyState.h"
#include <array>
#include <deque>
#include <map>
#include <utility>
#include <memory>
#include <unordered_map>
#include <vector>
#include <string>
#include <mutex>
#include <atomic>
#include <chrono>

namespace tglmt {

struct BufferObject {
    GLuint id = 0;
    GLenum target = 0;
    // Shadow CPU. Apple backend: chỉ giữ khi device Null / BufferData chưa upload
    // / buffer dùng làm PBO — mọi thứ khác đọc thẳng GPU memory chung (Shared).
    // Null backend: shadow LÀ tài nguyên duy nhất (giữ nguyên như cũ).
    std::vector<uint8_t> data;
    size_t size = 0;                // kích thước logích — đúng cả khi data rỗng
    GLenum usage = 0x88E4;          // STATIC_DRAW
    GLbitfield storageFlags = 0;
    bool immutable = false;       // true sau glBufferStorage (BufferData realloc → INVALID_OPERATION)
    bool mapped = false;
    size_t mapOffset = 0, mapLength = 0;
    GLbitfield mapAccess = 0;
    // Số lần nội dung THẬT SỰ đổi (gl*BufferData/Storage hoặc flush staging).
    // Id gán lúc tạo là duy nhất trong context (Context::bufGenNext) nên id buffer
    // tái dùng không bao giờ trùng gen → cache glTexBuffer không bao giờ stale.
    uint64_t contentGen = 0;
    std::shared_ptr<metal::IBuffer> gpu; // Apple backend
    // Pool buffer phụ cho in-flight write: khi GPU còn đang đọc `gpu` (đã commit,
    // chưa execute) mà app ghi lại buffer này, ta xoay sang 1 slot pool khác thay
    // vì newBuffer mỗi lần (Minecraft tái dùng 1 vertex buffer/VertexFormat cho
    // MỌI batch trong frame → không pool thì alloc + full-copy mỗi draw).
    // Slot đã dùng ở "đợi" nào được đánh dấu; slot an toàn khi GPU đã execute
    // xong tới đợi đó (xem Context::cbCommitted/cbCompleted).
    struct GpuSlot {
        std::shared_ptr<metal::IBuffer> buf;
        uint64_t usedGen = 0;
    };
    std::vector<GpuSlot> pool;
    size_t poolNext = 0;
    uint64_t lastReadGen = 0; // giữ cho log/diag
    // Cache bản giãn stride (stride GL không phải bội 4 → Metal iOS từ chối
    // PSO; xem khối giãn trong gl_apple_draw.cpp). expandedGpu==nullptr với
    // gen/src/stride khớp = đã thử giãn và thất bại ở gen này.
    std::shared_ptr<metal::IBuffer> expandedGpu;
    const metal::IBuffer* expandedSrc = nullptr;
    uint64_t expandedGen = 0;
    uint32_t expandedStride = 0;
    size_t expandedBase = 0; // binding offset lúc giãn (nội dung baked từ src+base)
};

// ---- Truy xuất buffer (P1: bỏ nhân bản CPU) ----
// Mọi gl* đọc buffer PHẢI qua 2 helper này. Đọc `.data` trực tiếp sẽ vỡ khi
// shadow rỗng (Apple backend đã bỏ bản sao CPU vì GPU buffer là Shared memory).
inline size_t BufferLen(const BufferObject& b) {
    size_t n = b.size;
    if (b.data.size() > n) n = b.data.size();     // PBO pack có thể grow data
    if (!n && b.gpu) n = b.gpu->length();
    return n;
}
inline const uint8_t* BufferBytes(const BufferObject& b) {
    if (!b.data.empty()) return b.data.data();           // shadow còn → nguồn chuẩn
    if (b.gpu && b.gpu->contents()) return (const uint8_t*)b.gpu->contents();
    return nullptr;
}

struct VertexAttrib {
    bool enabled = false;
    GLuint buffer = 0;              // buffer của BINDING chứa attrib này
    GLint size = 4;
    GLenum type = 0x1406;           // FLOAT
    GLboolean normalized = 0;
    GLsizei stride = 0;             // stride của BINDING (đồng bộ để draw/getter đọc)
    size_t offset = 0;              // EFFECTIVE = bindings[binding].offset + relativeOffset
    size_t relativeOffset = 0;      // VERTEX_ATTRIB_RELATIVE_OFFSET (Format/con trỏ)
    GLuint binding = 0, divisor = 0;
    bool isInt = false, isLong = false;
};

// Vertex buffer binding point (GL §10.3.1, ARB_vertex_attrib_binding — game 26.x
// dùng Separate path: Format/Binding trước, BindVertexBuffer sau).
struct VertexBindingPoint {
    GLuint buffer = 0;
    GLintptr offset = 0;
    GLsizei stride = 0;
    GLuint divisor = 0;
};

struct VertexArrayObject {
    GLuint id = 0;
    std::array<VertexAttrib, 16> attribs;
    std::array<VertexBindingPoint, 16> bindings;
    GLuint elementBuffer = 0;
};

// Đồng bộ offset effective của 1 attrib sau khi đổi binding/relative/binding-offset.
// Tách đúng spec: glBindVertexBuffer KHÔNG được ghi đè relativeOffset.
inline void VAOSyncAttribOffset(VertexArrayObject& v, GLuint ai) {
    if (ai >= v.attribs.size()) return;
    VertexAttrib& a = v.attribs[ai];
    GLintptr base = (a.binding < v.bindings.size()) ? v.bindings[a.binding].offset : 0;
    if (base < 0) base = 0;
    a.offset = (size_t)base + a.relativeOffset;
}

struct TextureObject {
    GLuint id = 0;
    GLenum target = 0;              // TEXTURE_2D/CUBE/2D_ARRAY/...
    GLsizei levels = 1;
    GLenum internalFormat = 0x8058; // RGBA8
    uint32_t w = 0, h = 0, d = 0;
    std::vector<uint8_t> pixels;    // base level shadow (đủ cho unit test readback)
    // Mip levels >0 (vanilla 26.x alloc + upload MỌI level qua TexImage/SubImage
    // per-level). glTexStorage2D luôn cấp đủ chain; legacy TexImage/SubImage
    // level>0 nâng GPU lên mip chain khi level có data thật. Shadow per-level
    // phục vụ GetTexImage(level>0)/CPU fallback.
    struct MipLevel {
        GLsizei w = 0, h = 0;
        GLsizei d = 0; // P3: depth cho mip 3D (0 = mip 2D)
        std::vector<uint8_t> pixels; // tight RGBA8 4B (w*h*4), rỗng = chưa upload
    };
    std::map<GLint, MipLevel> mipData; // level (>=1) -> shadow
    // Cubemap (panorama menu): 6 faces shadow riêng. GPU hiện dùng face 0 làm
    // placeholder 2D (cube Metal + sample vec3 là P1, xem limits.md).
    bool isCube = false;
    std::vector<uint8_t> faces[6];
    // Cubemap mip levels >0: dữ liệu RIÊNG từng face (mipData ở trên là shadow
    // level dùng cho 2D; cube cần face để upload/readback đúng mặt).
    std::map<GLint, MipLevel> faceMips[6];
    // Diag: TỪNG LÀ color attachment của FBO (GuiItemAtlas bake etc) — nội dung
    // đến từ render, CPU shadow luôn rỗng → probe iconatlas# đọc GPU trực tiếp.
    bool wasRT = false;
    std::unordered_map<GLenum, GLint> params; // MIN_FILTER/WRAP_S/...
    // Float-valued texture params (GL_ARB_texture_filter_anisotropic:
    // TEXTURE_MAX_ANISOTROPY là float; TEXTURE_LOD_BIAS, TEXTURE_MAX_ANISOTROPY_EXT).
    // Trước đây chỉ có map int → glTexParameterf ép về int → mất phần thập phân
    // và draw path không đọc → texture-level anisotropy KHÔNG bao giờ áp dụng.
    std::unordered_map<GLenum, GLfloat> fparams;
    // EXT_texture_swizzle: GL_TEXTURE_SWIZZLE_RGBA decode tại glTexParm.
    // Code = MTLTextureSwizzle (0=Zero,1=One,2=R,3=G,4=B,5=A); mặc định
    // identity {R,G,B,A}. Bind lúc draw → ITexture::swizzledView (gl_apple_draw).
    uint8_t swz[4] = {2, 3, 4, 5};
    std::shared_ptr<metal::ITexture> gpu;
    // FBO attach mip level>0: view Metal (baseLevel=level, count=1) cache theo level.
    std::unordered_map<GLint, std::shared_ptr<metal::ITexture>> levelViews;
    // FBO attach layer/face/slice: view 2D của (level, layer) cache theo cặp.
    std::map<std::pair<GLint, GLint>, std::shared_ptr<metal::ITexture>> layerViews;
    // MSAA texture: target gồm multisample + resolve; gpu trỏ resolve texture.
    GLsizei samples = 1;
    std::shared_ptr<metal::IRenderTarget> msaaTarget;
    // glTexStorage*Multisample immutable: TexImage/Storage lặp → INVALID_OPERATION.
    bool immutableFormat = false;
    // CB generation của CB gần nhất ĐỌC texture này (đóng dấu dự đoán lúc
    // bind, đóng lại đúng gen thật ở FlushPendingEncoder). Ghi replaceRegion
    // phải chờ khi lastReadGen > cbCompleted (GPU chưa execute xong CB đọc).
    // (Semantics cũ dùng waitGen chỉ tăng ở CommitAndWait — bị các drain
    // không liên quan đánh lừa thành "đã xong" → xé texture đang bay.)
    uint64_t lastReadGen = 0;
    // glTexBuffer: cache (buffer, contentGen) đã upload. Trước đây MC gọi
    // glTexBuffer MỖI FRAME → alloc tmp 2.8MB + newTextureWithBytes lại mỗi frame
    // (~2–6ms + churn RAM). Bỏ qua khi buffer + ifmt + contentGen không đổi.
    GLuint buftexBuf = 0;
    uint64_t buftexGen = 0;
    // glInvalidateFramebuffer/TexImage (spec §18.4): nội dung trở nên KHÔNG
    // XÁC ĐỊNH. TBDR (A11) chỉ được trả DONT_CARE khi load ở pass kế tiếp —
    // đó là thắng lợi băng thông thật, không phải no-op. Mặt nạ THEO LEVEL
    // (bit L = level L undefined; 0xFFFFFFFF = mọi level): invalidate level 1
    // không được biến cả level 0 thành DontCare (R4). Bit được TIÊU THỤ khi
    // encoder dùng đúng level đó được tạo.
    uint32_t contentUndefinedMask = 0;
    // P10 ARB_texture_view: view chia sẻ storage với texture gốc.
    // viewOf=0 → texture thường; viewOf!=0 → view của texture viewOf.
    // baseLevel/numLevels/baseLayer/numLayers: subset; viewFormat: format reinterpret.
    // GPU: ITexture view (textureView()) hoặc share base nếu view fail.
    // CPU (Null): đọc/ghi qua original's mipData[pixels] + baseLevel offset.
    GLuint viewOf = 0;
    GLint viewBaseLevel = 0, viewNumLevels = 0, viewBaseLayer = 0, viewNumLayers = 0;
    GLenum viewFormat = 0; // 0 = cùng format gốc
};

// P1: pixel có đọc lại được từ GPU (buffer Shared) không? Nếu KHÔNG → shadow CPU
// LÀ nguồn duy nhất và phải giữ. Nếu CÓ → shadow là bản sao vô ích (nguyên nhân
// jetsam 2043MB) nên TGLMT bỏ và đọc GPU theo yêu cầu (Context::ReadTextureGPU).
// Điều kiện phải khớp với danh sách refresh của GetTexSubImpl.
inline bool TexReadableFromGPU(const TextureObject& t) {
    return t.internalFormat == 0x8058 || t.internalFormat == 0x8C43 ||
           t.internalFormat == 0x1908 || t.internalFormat == 0;
}

struct SamplerObject {
    GLuint id = 0;
    std::unordered_map<GLenum, GLint> iparams;
    std::unordered_map<GLenum, GLfloat> fparams;
};
// Kết quả probe PROXY texture (spec §8.1: query WIDTH/HEIGHT phải trả lời,
// quá giới hạn → 0, KHÔNG lỗi). Game probe max size lúc boot.
struct ProxyTex {
    GLsizei w = 0, h = 0;
    GLenum ifmt = 0;
};

struct ShaderObject {
    GLuint id = 0;
    GLenum type = 0;                // VERTEX/FRAGMENT/COMPUTE/...
    std::string source;             // GLSL gốc
    std::string msl;                // MSL đã dịch (GLSL→MSL converter)
    bool compiled = false;
    std::string infoLog;
    GLSLConvertResult conv;         // kết quả converter (varyings/uniforms/layout)
};

struct ProgramObject {
    GLuint id = 0;
    // Số lần link. Tăng mỗi lần glLinkProgram thành công. Dùng làm một
    // phần của khoá cache pipeline: nếu chỉ dựa vào identity của ILibrary
    // thì vẫn có thể trùng nếu allocator trả lại cùng địa chỉ. Với link
    // generation, cache KHÔNG BAO GIỜ trả nhầm pipeline của shader cũ.
    uint64_t linkGen = 0;
    std::vector<GLuint> shaders;
    bool linked = false;
    bool validateStatus = false;
    // true khi mọi list reflection (uniformLayout/vsSamplers/fsSamplers/
    // computeSamplers/images/atomics) đã điền đầy đủ bởi link — điều kiện để
    // glGetUniformLocation trả -1 trung thực cho tên không có trong program.
    bool reflectionComplete = false;
    std::string infoLog;
    std::string vertexMSL, fragmentMSL, computeMSL;
    std::unordered_map<std::string, GLint> uniformLoc;   // name -> loc
    // loc -> (spec + bytes) — GỘP 2 map vào 1 để mỗi lệnh uniform chỉ cần
    // MỘT phép tra hash thay vì hai (spec + bytes). Đây là đường nóng: app
    // gọi glUniform* hàng trăm lần mỗi frame.
    struct UniformSlot {
        std::vector<uint8_t> bytes;
        // Thông tin uniform theo location (GL 4.6 §7.6.1) — dùng để kiểm tra
        // lệnh uniform theo đúng lỗi mà spec yêu cầu.
        // type == 0 ⇒ không xác định được kiểu (converter đã prune) ⇒ permissive.
        struct Spec {
            uint32_t type = 0;   // GL_FLOAT_VEC4, GL_SAMPLER_2D, GL_FLOAT_MAT3, ...
            GLint arraySize = 1; // số phần tử mảng (1 = không phải mảng)
            bool isSampler = false;
            bool isImage = false;
            // Kiểu byte đang lưu (GL_FLOAT/GL_INT/GL_UNSIGNED_INT/GL_DOUBLE)
            // — cập nhật mỗi lần nạp, để glGetUniform* chuyển đổi về kiểu
            // yêu cầu (spec: "Type conversion is done by the GL").
            uint32_t storeType = 0;
        } spec;
    };
    std::unordered_map<GLint, UniformSlot> uniforms; // loc -> slot
    // Tăng MỖI lần bytes uniform đổi (SetU/UniformSlotOk-thành-công/legacy
    // install/relink clear): draw bỏ qua dựng staging khi gen không đổi.
    uint64_t uniformGen = 1;
    // (Spec của uniform đã gộp vào UniformSlot trong `uniforms` — tra uniform
    // theo location chỉ cần MỘT phép tra hash, thay vì hai.)
    bool separable = false;
    // ARB_get_program_binary: app báo "binary này sẽ được lấy sau".
    // Mặc định TRUE (khác spec ghi FALSE) vì TGLMT luôn giữ GLSL gốc — binary
    // (source) luôn sẵn có, nên chặn mặc định sẽ phá app đã gọi
    // GetProgramBinary mà không set hint. Set FALSE → GetProgramBinary báo
    // INVALID_OPERATION (spec §7.5 / ARB_get_program_binary).
    bool binaryRetrievable = true;
    // Transform feedback varyings (glTransformFeedbackVaryings, gọi trước link)
    std::vector<std::string> xfbVaryings;
    GLenum xfbBufferMode = 0x8C8C; // INTERLEAVED_ATTRIBS mặc định
    bool hasTessStages = false;    // true nếu có TCS/TES (cho đường tessellation Metal)
    bool hasGeometryStage = false; // true nếu có GS (Metal không native → emulate, xem gl_tess_xfb)
    // P-Tess T3/T4: tess triangle pipeline. TCS = compute kernel (factor + control
    // point outputs); TES = post-tessellation vertex (đọc buffer TCS ghi).
    std::shared_ptr<metal::ILibrary> appleTCS, appleTES;
    std::shared_ptr<metal::IComputePipeline> appleTCSPipeline;
    // T4b: VS prepass compute (gl_in/VS attributes cho TCS).
    std::shared_ptr<metal::ILibrary> appleVSCapture;
    std::shared_ptr<metal::IComputePipeline> appleVSCapturePipeline;
    int tessControlPoints = 0;
    int tessPatchType = 0; // 3=triangles, 4=quads (TES layout domain)
    int tessSpacing = 0;   // 0=equal, 1=fractional_even, 2=fractional_odd
    int tessVertexOrder = 0; // 0=ccw, 1=cw
    int tessFactorSlot = -1;
    int tesFactorSlot = -1;
    int vsCaptureIndexSlot = -1, vsCaptureDrawSlot = -1, vsCaptureDescSlot = -1;
    std::string tessControlMSL, tessEvalMSL, vertexCaptureMSL;
    struct VsCaptureSlot {
        std::string name;
        int slot = -1;
        std::string type;
        bool isGlIn = false;
        int arraySize = 0;  // >0: varying mảng (XFB capture từng element)
    };
    std::vector<VsCaptureSlot> vsCaptureSlots;
    // Slot buffer TCS/TES. physical slot đã bake trong MSL từng stage; T4 bind
    // CÙNG buffer ở slot của TCS và slot của TES (không cần trùng số).
    struct TessSlot {
        std::string name;
        int slot = -1;
        bool isInput = false, isPatch = false, isGlIn = false;
        std::string type;
        int count = 0;
        bool isControl = false; // true = slot của TCS, false = TES
    };
    std::vector<TessSlot> tessSlots;
    // D-014 Phase 3: TCS/TES do SPIRV-Cross sinh, giao tiếp qua buffer thay
    // cho tessSlots. Slot cố định theo SPIRV-Cross: per-vertex out/in 28/22,
    // patch out/in 27/20, factors 26, indirect 29.
    bool rawTess = false;
    size_t rawTessOutStride = 0;      // TCS spvOut (28) / TES spvIn (22)
    size_t rawTessPatchOutStride = 0; // TCS spvPatchOut (27)
    size_t rawTessPatchInStride = 0;  // TES spvPatchIn (20)
    bool rawTessHasPatchOut = false;
    bool rawTessHasPatchIn = false;
    bool rawTessTesReadsInput = false;
    bool rawTessReadsInput = false;
    size_t rawTessInStride = 0;
    int rawTessCaptureSlot = -1; // buffer slot VS capture ghi TGLMT_TCIn
    // T4b stage 2: uniform (không phải block/sampler) theo TỪNG stage tess.
    // Mỗi stage có TGLMTUniforms riêng nên backend copy từ pr.uniforms[loc]
    // vào buffer stage-local trước khi bind buffer(16).
    struct StageUniform {
        std::string name;
        size_t offset = 0, size = 0;
        // Kiểu GLSL + số phần tử mảng — cần để nới cột ma trận khi đóng gói
        // dữ liệu GL (column-major chặt) vào layout MSL (cột stride 16).
        std::string glslType;
        int arraySize = 0;
    };
    std::vector<StageUniform> vsUniforms, tcsUniforms, tesUniforms, fsUniforms;
    size_t vsUniformBytes = 0, tcsUniformBytes = 0, tesUniformBytes = 0, fsUniformBytes = 0;
    // T4b stage 2: sampler theo TỪNG stage. texSlot = thứ tự khai báo trong
    // stage (khớp [[texture(k)]]); sampSlot = [[sampler(s)]] (-1 = buffer read).
    struct StageSampler {
        std::string name;
        int texSlot = 0, sampSlot = -1;
        char kind = '2';
    };
    std::vector<StageSampler> vsCaptureSamplers, tcsSamplers, tesSamplers, fsTessSamplers;
    // M5b GL-driven render: uniform layout gộp 2 stage (vs trước, fs sau, align 16),
    // sampler (loc → tên), Apple libraries (chỉ khi device thật).
    struct UniformEntry {
        std::string name;
        size_t offset = 0, size = 0;
        GLint loc = -1; // điền khi glGetUniformLocation
        bool isVS = true;
        GLenum glType = 0; // P10: GL enum type (FLOAT_VEC4...) cho program_interface_query
        // Kiểu GLSL của uniform ("mat3", "vec4", ...). Cần để biết layout byte
        // MSL khi đóng gói dữ liệu: MSL float3x3 = 3 cột float3 stride 16 (=48B)
        // còn GL mat3 = 9 float column-major chặt (=36B) → phải nới cột.
        std::string glslType;
        // Số phần tử của mảng uniform (0 = không phải mảng).
        int arraySize = 0;
    };
    std::vector<UniformEntry> uniformLayout;
    // P10b: reflection glGetActiveUniform (Iris ProgramUniforms.buildUniforms đọc
    // type/size từng active uniform — stub cũ trả FLOAT cho MỌI tên nên
    // `iris_LightmapTextureMatrix` (mat4) bị Iris tắt → lightmap UV = 0 → đen).
    // Gồm cả sampler; name mảng theo spec GL ("name[0]", size = số phần tử).
    struct ActiveUniform {
        std::string name;
        GLenum type = 0;
        GLint size = 1;
    };
    std::vector<ActiveUniform> activeUniforms;
    // glGetActiveAttrib reflection — điền lúc link từ vsC.inputs (ACTIVE attrs).
    struct ActiveAttrib {
        std::string name;
        GLenum type = 0;
        GLint size = 1;
    };
    std::vector<ActiveAttrib> activeAttribs;
    struct FragOutput {
        std::string name;
        GLint location = 0;
        GLenum type = 0;
        GLuint index = 0; // dual-source index (glBindFragDataLocationIndexed)
    };
    std::vector<FragOutput> fragOutputs;
    // glBindFragDataLocation(Indexed): áp ở link, ưu tiên layout(location=) nếu có.
    struct FragDataBind { GLuint color = 0; GLuint index = 0; };
    std::unordered_map<std::string, FragDataBind> fragDataBind;
    // ARB_separate_shader_objects: subroutine reflection (stage -> info).
    struct SubroutineStageInfo {
        std::vector<std::string> impls;                              // thứ tự khai báo toàn stage
        std::unordered_map<std::string, GLuint> implIndex;           // tên -> index GL
        std::vector<std::pair<std::string, std::string>> uniforms;   // (tên, type) theo thứ tự
        std::unordered_map<std::string, std::vector<std::string>> typeImpls; // type -> impls
    };
    std::unordered_map<GLenum, SubroutineStageInfo> subroutines;
    // Pipeline synthetic: trỏ stage gốc để upload uniform/sampler đúng program.
    const ProgramObject* pipelineVS = nullptr;
    const ProgramObject* pipelineFS = nullptr;
    size_t vsUBSize = 0, fsUBSize = 0;
    std::shared_ptr<metal::ILibrary> appleVS, appleFS;
    // Bản FS có inject fixed-function sample mask (chỉ dùng cho MSAA target).
    std::shared_ptr<metal::ILibrary> appleFSMasked;
    // P6f compute: library + pipeline + localSize (từ layout(local_size) converter).
    std::shared_ptr<metal::ILibrary> appleCS;
    std::shared_ptr<metal::IComputePipeline> appleCSPipeline;
    int computeLocalSize[3] = {1, 1, 1};
    // Map block → MSL buffer slot (bindingPoint → slot) cho compute dispatch bind.
    std::vector<GLSLConvertResult::BlockSlot> computeBlockSlots;
    // P6f: compute sampler list (thứ tự khai báo = texture slot) + uniform size.
    std::vector<std::string> computeSamplers;
    size_t computeUBSize = 0;
    // P6g image: (tên, texture slot, binding unit) theo thứ tự khai báo.
    // Slot = samplerCount + imageIndex (chung index space texture).
    // Binding = layout binding, hoặc samplerUnits[tên] nếu layout không có.
    struct ImageSlot { std::string name; int slot; int binding; };
    std::vector<ImageSlot> vsImages, fsImages, computeImages;
    std::vector<ImageSlot> tcsImages, tesImages;
    // P9 atomic counters: (tên, binding, offset, buffer slot) cho compute dispatch.
    // Slot = ssboCnt + index (sau SSBOs, tránh 16/uniforms và 17+/UBO).
    struct AtomicSlot { std::string name; int binding; int offset; int slot; };
    std::vector<AtomicSlot> computeAtomics;
    // P9 graphics atomics: vs/fs riêng (slot 24+, tránh vertex/uniform/UBO).
    std::vector<AtomicSlot> vsAtomics, fsAtomics;
    std::vector<AtomicSlot> tcsAtomics, tesAtomics;
    std::unordered_map<std::string, GLuint> attribBind; // glBindAttribLocation (trước link)
    std::unordered_map<std::string, GLint> attribLoc;   // location sau link
    // Kiểu attribute VS sau link — nguồn cho "fill" ở AppleDrawGL: Metal BẮT
    // vertex descriptor chứa MỌI attribute shader đọc ("Vertex attribute ent(2) is
    // missing from the vertex descriptor" — probe thật); Iris bind attribute theo
    // format của DRAW (MixinVertexFormat.bindAttributesIris), attribute shader có
    // mà format không (vd iris_Entity + POSITION_TEX) không có array enabled →
    // draw phải bù entry trỏ zero buffer. cls: 0=float, 1=int, 2=uint.
    struct AttribFill { GLint loc; uint8_t comps; uint8_t cls; };
    std::vector<AttribFill> attribFill;
    // Sampler mapping (fix unit vs MSL slot): tên sampler theo thứ tự khai báo
    // mỗi stage + unit hiện tại (từ glUniform1i, mặc định 0 đúng GL).
    std::vector<std::string> vsSamplers;
    std::vector<std::string> fsSamplers;
    std::unordered_map<std::string, GLuint> samplerUnits;
    // Loại sampler theo tên ('2' 2D, 'C' cube, 'A' array, 'S' shadow, 'B' buffer)
    // để AppleDrawGL bỏ bind khi texture target không khớp (tránh abort Metal).
    std::unordered_map<std::string, char> samplerKind;
    // Sampler → Metal sampler attribute slot (khác texture slot khi có sampler
    // không dùng; -1 = dùng chung index với texture).
    std::unordered_map<std::string, int> samplerSlots;
    // Tag program entity_shadow (Fix #6): DT+Fog+Proj, 1 fs 2D Sampler0, không
    // vs sampler. AppleDrawGL dùng để bắt draw sample sai texture (quads bóng
    // thấy texture gà) + dump texring tại chỗ.
    bool shadowLike = false;
    // Uniform blocks (UBO read-only, vanilla 1.17+ / Sodium): tên → index/binding.
    // index là thứ tự khai báo gộp vs+fs (ổn định), binding từ glUniformBlockBinding
    // (mặc định 0). Buffer thật từ Context::uniformBindPoints[binding].
    struct UniformBlock {
        std::string name;
        GLuint index = 0;
        GLuint binding = 0;
        int layoutBinding = -1; // layout(binding=N) trong GLSL (-1 = không có)
        bool isVS = true;
        // minSize = kích thước std140 làm tròn 16 == GL UNIFORM_BLOCK_DATA_SIZE.
        size_t minSize = 0;
        // trueSize = end offset lớn nhất (KHÔNG pad cuối) — ngưỡng "buffer thiếu".
        // App bind đúng struct thật (140/56/40/12B) vẫn phải ĐƯỢC UPLOAD với pad 0
        // phía sau; dùng minSize làm ngưỡng sẽ zero-fallback oan → ma trận = 0 →
        // geometry suy biến (ô atlas trống / model vô hình).
        size_t trueSize = 0;
    };
    std::vector<UniformBlock> uniformBlocks;
    // Thứ tự block KHAI BÁO RIÊNG mỗi stage (khớp [[buffer(17+bi)]] mà converter
    // gán trong MSL mỗi stage). AppleDrawGL bind per-stage theo 2 list này;
    // uniformBlocks gộp chỉ còn dùng tra binding point theo tên.
    std::vector<std::string> vsBlocks;
    std::vector<std::string> fsBlocks;
    // P4 SSBO graphics: converter gán slot [[buffer]] TUẦN TỰ 17+k theo thứ tự
    // khai báo chung cho UBO lẫn SSBO mỗi stage (xem glsl_to_msl.cpp) → backend
    // bind theo slot thật trong list này (không tự tính 17+bi).
    struct StageBlockSlot { std::string name; int slot = -1; bool isStorage = false; };
    std::vector<StageBlockSlot> vsShaderBlocks, fsShaderBlocks;
    std::vector<StageBlockSlot> tcsShaderBlocks, tesShaderBlocks;
    // Block `buffer` program-scope: index = storageBlockIndex (thứ tự vs rồi fs,
    // dedupe tên giống uniformBlocks) cho glShaderStorageBlockBinding +
    // SHADER_STORAGE_BLOCK query (0x92E6).
    struct StorageBlock {
        std::string name;
        int layoutBinding = -1;
        size_t size = 0;     // std140, round 16 (GL_BUFFER_DATA_SIZE)
        int numMembers = 0;  // GL_NUM_ACTIVE_VARIABLES
        unsigned stageMask = 0; // 1=VS 2=FS 4=CS (GL_REFERENCED_BY_*)
    };
    std::vector<StorageBlock> storageBlocks;
    // Override binding point (glShaderStorageBlockBinding) theo tên block — áp khi
    // bind graphics + compute, ưu tiên hơn layout(binding=N). Giữ qua relink.
    std::unordered_map<std::string, GLuint> ssboBindOverride;
    GLuint EffectiveSsboBinding(const std::string& name, int layoutBinding) const {
        auto it = ssboBindOverride.find(name);
        if (it != ssboBindOverride.end()) return it->second;
        return (layoutBinding < 0) ? 0u : (GLuint)layoutBinding;
    }
};

struct ProgramPipelineObject {
    GLuint id = 0;
    std::unordered_map<GLbitfield, GLuint> stagePrograms; // shader bit -> program
    GLuint activeProgram = 0;
    GLboolean validateStatus = 0;
    std::string infoLog;
};

// Map một GLenum trong draw buffer list → attachment slot (0..7), -1 nếu
// không phải COLOR_ATTACHMENTi (GL_NONE hoặc hằng số khác). Dùng chung cho
// glClearBufferfv(COLOR), clear/draw paths và resolve attachment index.
inline GLint DrawBufferAttachmentIndex(GLenum db) {
    if (db >= 0x8CE0 && db <= 0x8CE7) return (GLint)(db - 0x8CE0);
    return -1;
}

struct FramebufferObject {
    GLuint id = 0;
    std::unordered_map<GLenum, GLuint> colorTex; // attachment -> texture id
    // Loại object đính kèm + tên object GỐC (spec §9.2): attach renderbuffer
    // phải báo OBJECT_TYPE = GL_RENDERBUFFER, OBJECT_NAME = tên renderbuffer.
    // Trước đây TGLMT flatten renderbuffer thành texture ⇒ báo sai.
    std::unordered_map<GLenum, GLenum> colorObjType; // 0 = none, GL_TEXTURE, GL_RENDERBUFFER
    std::unordered_map<GLenum, GLuint> colorObjName; // tên texture hoặc renderbuffer
    GLenum depthObjType = 0, stencilObjType = 0, depthStencilObjType = 0;
    GLuint depthObjName = 0, stencilObjName = 0, depthStencilObjName = 0;
    // Mip level của từng attachment (vanilla 26.x bake animation per-mip qua
    // GlTextureView(texture, baseMipLevel, 1) + bindFrameBufferTextures(..., level)).
    // Bỏ qua level (luôn 0) làm mọi mip bake alias level 0 → smear atlas.
    std::unordered_map<GLenum, GLint> colorLevel; // attachment -> mip level (mặc định 0)
    std::unordered_map<GLenum, GLint> colorLayer; // attachment -> layer (-1 = toàn texture)
    GLuint depthTex = 0, stencilTex = 0, depthStencilTex = 0;
    GLint depthLevel = 0, stencilLevel = 0, depthStencilLevel = 0;
    GLint depthLayer = -1, stencilLayer = -1, depthStencilLayer = -1;
    GLsizei w = 0, h = 0;
    std::vector<GLenum> drawBuffers = {0x8CE0}; // GL_COLOR_ATTACHMENT0
    // GL_READ_BUFFER (spec §18.2 / ARB_direct_state_access): state riêng từng
    // FBO — mặc định cho FBO mới là COLOR_ATTACHMENT0; NONE hợp lệ (ReadPixels
    // báo INVALID_OPERATION, blit bỏ qua color). Default framebuffer giữ trong
    // shadow 0x0C02 (glReadBuffer bật khi bound READ_FRAMEBUFFER là default FB).
    GLenum readBuffer = 0x8CE0;
    // P10 ARB_framebuffer_no_attachments: defaults cho FBO không attachment.
    GLint defaultWidth = 0, defaultHeight = 0, defaultLayers = 0, defaultSamples = 0;
    GLboolean defaultFixedSampleLocations = 0;
    std::vector<GLfloat> sampleLocations; // ARB/NV_sample_locations: x,y pairs
    GLboolean programmableSampleLocations = 0; // ARB_sample_locations
    GLboolean sampleLocationPixelGrid = 0;
};

struct RenderbufferObject {
    GLuint id = 0;
    GLsizei w = 0, h = 0;
    GLenum internalFormat = 0;
    GLsizei samples = 0;
    GLuint texture = 0; // backing texture (RBO is a texture in TGLMT)
};

struct QueryObject {
    GLuint id = 0;
    GLenum target = 0;
    GLuint64 result = 0;
    bool active = false, ready = true;
    // ARB_pipeline_statistics_query: counter software là tích luỹ từ đầu context,
    // glBeginQuery snapshot lại, glEndQuery tính delta (đúng spec §18.4.2 —
    // kết quả là số lần gọi GIỮA glBegin/glEnd, không phải tổng cả session).
    GLuint64 pipeSnapshot = 0;
    // Occlusion ANY_SAMPLES: byte offset trong occlBuf (UINT64_MAX = không phải
    // occlusion). Sau glEndQuery, GPU ghi 1 vào occlBuf[slot] nếu có fragment
    // pass depth-test; đọc sau CommitAndWait.
    uint64_t occlSlot = UINT64_MAX;
    GLuint stream = 0; // TRANSFORM_FEEDBACK_STREAM_OVERFLOW index
};
struct SyncObject { GLuint id = 0; bool signaled = false; };
// Buffer range cho glBindBufferBase/Range (UBO index 0x8A11, SSBO 0x90D2).
// Vanilla chunk uploader + Sodium persistent mapping dùng đường này.
struct BufferRange {
    GLuint buffer = 0;
    GLintptr offset = 0;
    GLsizeiptr size = 0; // 0 = toàn bộ buffer
};
// Transform feedback object: Metal không có TF native nên TGLMT emulate bằng
// buffer capture — XFB lưu bind points (buffer effects) + state machine + số
// đỉnh đã capture. Tính varying thật cần M5b thực thi program (ghi rõ ở gl_tess_xfb).
struct XfbObject {
    GLuint id = 0;
    bool active = false, paused = false;
    GLenum primitiveMode = 0x0004; // mode của glBeginTransformFeedback (TRIANGLES)
    std::array<GLuint, 4> buffers = {0, 0, 0, 0}; // TRANSFORM_FEEDBACK_BUFFER bindings
    std::array<GLintptr, 4> offsets = {0, 0, 0, 0}; // offset của buffer binding
    std::array<GLsizeiptr, 4> sizes = {0, 0, 0, 0}; // 0 = toàn bộ buffer
    GLuint capturedCount = 0;      // số đỉnh đã capture (cho glDrawTransformFeedback*)
};

struct ExtState {
    GLint rasterSamples = 0;
    GLenum windowRectMode = 0;
    std::vector<GLint> windowRects;
    GLfloat viewportWScale[32] = {};
    GLenum viewportSwizzle[32][4] = {};
    GLfloat coverageColor[4] = {1, 1, 1, 1};
    GLint blendParam = 0;
    GLint coverageModulation = 0;
    std::vector<GLfloat> coverageTable = std::vector<GLfloat>(16, 1.0f);
    GLdouble depthBounds[2] = {0, 1};
    std::map<GLenum, std::vector<std::array<GLdouble, 16>>> matrixStacks;
    std::map<uint64_t, std::array<GLfloat, 4>> texEnvF;
    std::map<uint64_t, std::array<GLint, 4>> texEnvI;
    std::map<uint64_t, std::array<GLfloat, 4>> texGenF;
    std::map<uint64_t, std::array<GLint, 4>> texGenI;
    std::map<std::pair<GLenum, GLuint>, void*> clientPtr;
    std::map<std::pair<GLenum, GLuint>, bool> clientEnabled;
    std::map<uint64_t, std::vector<uint8_t>> programLocals;
    std::map<GLuint, std::string> programStrings;
    GLuint subpixelBias[2] = {0, 0};
    GLfloat conservativeDilate = 1.0f;
    GLint conservativeMode = 0;
    GLuint shadingRateImage = 0;
    GLenum shadingRateCombiner[2] = {0, 0};
    GLenum shadingRateSampleOrder = 0;
    std::map<uint64_t, std::vector<GLenum>> shadingRatePalettes;
    GLenum shadingRate = 0;
    std::map<GLuint64, GLuint> bindlessHandles;
    std::map<GLuint64, bool> bindlessResident;
    GLuint64 nextBindlessHandle = 1;
    std::map<GLuint, GLuint64> bufferAddresses;
    std::map<GLenum, std::map<GLuint, GLuint64>> indexedAddresses;
    std::map<std::string, std::string> namedStrings;
    std::map<GLuint, bool> perfMonitors;
    std::map<GLuint, bool> perfQueries;
    std::map<GLuint, std::string> perfQueryNames;
    GLuint nextPerfObject = 1;
    std::map<GLuint, bool> commandLists;
    std::map<GLuint, bool> commandStates;
    // ARB_sample_locations trên default framebuffer (spec chỉ cho phép 2 pname
    // FRAMEBUFFER_PROGRAMMABLE_SAMPLE_LOCATIONS / SAMPLE_LOCATION_PIXEL_GRID).
    GLboolean defaultProgrammableSampleLocations = 0;
    GLboolean defaultSampleLocationPixelGrid = 0;
    std::vector<GLfloat> defaultSampleLocations;
    GLuint nextCommandObject = 1;
    std::map<GLenum, std::vector<uint8_t>> colorTables;
    std::map<GLenum, GLint> colorTableWidths;
    std::map<GLenum, GLenum> colorTableFormats;
    std::map<GLenum, std::array<GLfloat, 4>> colorTableScale;
    std::map<GLenum, std::array<GLfloat, 4>> colorTableBias;
    std::map<uint64_t, std::array<GLfloat, 4>> imagingF;
    std::map<uint64_t, std::array<GLint, 4>> imagingI;
    std::map<GLenum, std::vector<uint8_t>> convolutionImages;
    std::map<GLenum, std::array<GLsizei, 2>> convolutionSizes;
    std::map<GLenum, std::array<GLint, 3>> histogramParams;
    std::map<GLenum, bool> histogramSink;
    std::map<GLenum, std::array<GLint, 2>> minmaxParams;
    std::map<GLenum, bool> minmaxSink;
    std::map<GLuint, bool> paths;
    GLuint nextPath = 1;
};
class Context {
public:
    static Context& Current();      // thread_local current
    static void MakeCurrent(Context* ctx);
    // Fast path cho version-gate: trả con trỏ context hiện tại (có thể null).
    // Không tạo fallback — dùng để gate nhanh trong extern "C" wrapper.
    static Context* CurrentPtr() { return tCurrent_; }
    // Như CurrentPtr nhưng tên tường minh cho phía GateCheck: trả tCurrent_
    // hiện tại của thread này, KHÔNG tạo fallback context. nullptr khi
    // thread chưa MakeCurrent context nào (caller tự quyết định xử lý).
    static Context* PeekCurrent() { return tCurrent_; }

    ErrorTracker errors;
    StateTracker state;
    ObjectRegistry registry;

    // ---- Version / Profile của context -------------------------------------
    // TGLMT hỗ trợ mọi version Desktop OpenGL 1.0..4.6. Context được tạo với
    // (major, minor, profile, flags) qua tglmtCreateContextAttribs(). Mặc định
    // (không dùng API tạo context nào) = 4.6 Core Profile, giữ hành vi cũ.
    int glMajor = 4;
    int glMinor = 6;
    GlProfile glProfile = GlProfile::Core;
    // GL_CONTEXT_FLAGS bit: DEBUG 0x2 | FORWARD_COMPATIBLE 0x1 | ROBUST 0x4 | NO_ERROR 0x8
    uint32_t glContextFlags = 0;
    // Slot version trong bảng gate (0..18). -1 = ngoài 1.0..4.6.
    int glVersionSlot = 18;
    // Bitmap "entry point nào được phép gọi" của context này, dựng sẵn 1 lần
    // lúc SetVersionProfile. Index = index trong kVersionGateTable. Nhờ vậy
    // version-gate chỉ tốn 1 load + 1 bit-test mỗi lời gọi GL.
    static constexpr int kGateWords = (kVersionGateTableCapacity + 63) / 64;
    uint64_t glGateMask[kGateWords] = {0};

    // Đếm command buffer đã commit / đã execute xong. shared_ptr để completed
    // handler của device (bridge giữ bản sao shared_ptr) còn ghi an toàn ngay
    // cả khi Context đã bị phá — trước đây truyền raw pointer &counters xuống
    // device trong khi counters khai báo SAU device (bị phá TRƯỚC device theo
    // thứ tự ngược) ⇒ CB đang bay ghi vào atomic đã chết = UAF. Khai báo
    // TRƯỚC device ở đây để cũng đúng thứ tự phá (device chết trước counters).
    std::shared_ptr<std::atomic<uint64_t>> cbCommitted =
        std::make_shared<std::atomic<uint64_t>>(0);
    std::shared_ptr<std::atomic<uint64_t>> cbCompleted =
        std::make_shared<std::atomic<uint64_t>>(0);
    std::shared_ptr<metal::IDevice> device;
    std::string backendName = "null";

    std::unordered_map<GLuint, BufferObject> buffers;
    // Id gen duy nhất cho BufferObject::contentGen (xem glTexBuffer cache).
    uint64_t bufGenNext = 1;
    std::unordered_map<GLuint, VertexArrayObject> vaos;
    std::unordered_map<GLuint, TextureObject> textures;
    std::unordered_map<GLuint, SamplerObject> samplers;
    std::unordered_map<GLuint, ShaderObject> shaders;
    std::unordered_map<GLuint, ProgramObject> programs;
    std::unordered_map<GLuint, ProgramPipelineObject> pipelines;
    std::unordered_map<GLuint, FramebufferObject> fbos;
    std::unordered_map<GLuint, RenderbufferObject> renderbuffers;
    std::unordered_map<GLuint, QueryObject> queries;
    std::unordered_map<GLuint, SyncObject> syncs;
    struct ConditionalRender { GLuint query = 0; GLenum mode = 0; bool active = false; };
    ConditionalRender conditionalRender;
    ExtState ext;
    // Fixed-function state (Compatibility Profile): matrix stack, current vertex
    // attributes, immediate mode. Tách riêng khỏi StateTracker để đường
    // modern programmable pipeline không bị ảnh hưởng.
    LegacyState legacy;
    // Chương trình fixed-function SINH RA (VS+FS) — bản sao do Context sở hữu,
    // LegacyState::program trỏ tới đây. NGOÀI Context::programs ⇒ KHÔNG phải
    // GL program object (không xuất hiện trong glGetProgramiv, glUseProgram
    // không chọn được) — docs/LEGACY_TO_METAL_MAPPING.md §2.5.
    ProgramObject legacyProgram;
    std::map<GLuint, std::array<GLint64, 4>> attrib64; // NV_vertex_attrib_integer_64bit current values
    std::unordered_map<GLuint, XfbObject> xfbs;
    // UBO/SSBO bind points (glBindBufferBase/Range): binding → buffer range.
    // A11: upload shadow + bind Metal buffer(17+k) mỗi draw (xem AppleDrawGL).
    std::unordered_map<GLuint, BufferRange> uniformBindPoints;
    std::unordered_map<GLuint, BufferRange> storageBindPoints;
    // P9 atomic counter binding: binding → buffer (GL_ATOMIC_COUNTER_BUFFER).
    // Offset trong buffer lấy từ layout(offset) của shader (không phải từ bind).
    std::unordered_map<GLuint, BufferRange> atomicBindPoints;
    // P6g image binding: unit → (texture, level, layered, layer, access, format).
    // glBindImageTexture ghi; dispatch/draw bind texture vào image slot.
    struct ImageBind { GLuint texture = 0; GLint level = 0; GLboolean layered = 0;
                       GLint layer = 0; GLenum access = 0; GLenum format = 0; };
    std::unordered_map<GLuint, ImageBind> imageBindPoints;
    // P4 debug (KHR_debug + EXT_debug_marker + ARB_parallel_shader_compile).
    GLuint maxShaderCompilerThreads = 0; // 0 = implementation quyết định
    std::vector<std::string> debugGroupStack; // push/pop marker + debug group
    // KHR_debug message log (ring 128) + callback.
    struct DebugMsg { GLenum source = 0, type = 0; GLuint id = 0; GLenum severity = 0; std::string text; };
    std::deque<DebugMsg> debugLog;
    // Callback: GLDEBUGPROC (void(*)(source,type,id,severity,length,message,userParam)).
    using DebugProc = void(*)(GLenum, GLenum, GLuint, GLenum, GLsizei, const GLchar*, const void*);
    DebugProc debugCallback = nullptr;
    const void* debugUserParam = nullptr;
    // Message control filter: (source,type,severity) → enabled. Mặc định bật hết.
    // Lưu các rule disable để check khi invoke callback/log.
    struct DebugFilter { GLenum source, type, severity; bool enabled; };
    std::vector<DebugFilter> debugFilters;
    // Object labels: (identifier, name) → label. Ptr labels: ptr → label.
    std::map<std::pair<GLenum, GLuint>, std::string> objectLabels;
    std::map<const void*, std::string> objectPtrLabels;
    std::map<GLenum, ProxyTex> proxyTex; // target PROXY → spec probe gần nhất

    // clear color/depth/stencil shadow (glClearColor/... + glClear)
    float clearColor[4] = {0, 0, 0, 0};
    double clearDepth = 1.0;
    GLint clearStencil = 0;
    // M5b: draw Apple đầu tiên sau glClear dùng loadActionClear, các draw sau LOAD.
    bool applePendingClear = true; // draw đầu đời cũng clear (target mới, xác định)
    GLbitfield appleClearMask = 0xFFFFFFFFu;
    // FBO đang bound khi glClear gọi (0xFFFFFFFF = wildcard do Renderer tự set
    // cho target mới). So với draw tiêu thụ để lộ clear áp sai target (clrmiss#).
    uint32_t appleClearFBO = 0xFFFFFFFFu;
    // MRT: glClearBufferfv(COLOR, d) clear RIÊNG slot d (glClear thường = mọi slot).
    // Bit d bật → slot d dùng appleClearColorSlot[d] thay vì clearColor chung.
    uint8_t appleClearColorSlots = 0;
    float appleClearColorSlot[8][4] = {};
    // glClear(COLOR) → true: mọi slot của draw kế tiếp clear bằng clearColor chung.
    // (glClearBufferfv(COLOR, d) chỉ bật bit trong appleClearColorSlots.)
    bool appleClearColorAll = false;
    // Thống kê M5b cho HUD chẩn đoán trên máy (không cần debugger).
    struct AppleStats {
        uint64_t drawsAttempted = 0; // số lần EmitDraw gọi AppleDrawGL
        uint64_t drawsEncoded = 0;   // encode GPU thật thành công
        uint64_t noProgram = 0;      // thiếu program/link/libs
        uint64_t noTarget = 0;       // thiếu default target / wrap fail
        uint64_t noPipeline = 0;     // pipeline nil (format attrib lạ...)
    uint64_t strideExpanded = 0; // số draw phải giãn stride lạ (không bội 4) tại draw
        uint64_t miscFail = 0;       // còn lại (VAO, buffer, commit...)
        uint64_t glClears = 0;       // số lần glClear (đối chiếu pendingClear)
        uint64_t blits = 0;          // số lần glBlitFramebuffer (composite cuối?)
        uint64_t copyTex = 0;        // số lần glCopyTexSubImage2D (post chain?)
        uint64_t rangeWarn = 0;      // draw đọc đỉnh/index vượt buffer (TBDR fault?)
        uint64_t hazardWarn = 0;     // draw vừa render vừa sample cùng texture
        uint64_t mipBase = 0;        // sampler 1-level + minfilter mipmap → base (fix A11)
        uint64_t mipLevelSkipped = 0; // draw/clear vào mip level>0 của texture 1-level (animate bake) → bỏ qua an toàn
        uint64_t mipStaged = 0;      // TexSubImage level>0 đã lưu shadow (GPU base-level không sync)
        uint64_t uboSmall = 0;       // UBO buffer thiếu so với struct → zero fallback (chống fault)
        uint64_t uboPad = 0;         // UBO thiếu đúng pad std140 (≤16B) → upload thật + pad 0
        // In-flight write: GPU còn đang đọc shared memory này khi app ghi lại →
        // phải xoay sang buffer pool slot khác (thay vì alloc MTLBuffer mới).
        uint64_t bufRotated = 0;     // số lần xoay pool slot
        uint64_t bufCopyBytes = 0;   // tổng byte memcpy khi xoay (gap + range)
        uint64_t texRotated = 0;     // số lần texture phải chờ/giữ
        uint64_t framesThrottled = 0;// số lần buộc chờ vì vượt ngân sách frame
        uint64_t cbCommittedNow = 0, cbCompletedNow = 0; // mirror counter để log
        uint64_t presentPasses = 0;  // số lần present bằng 1 render pass (flip)
        uint64_t clearRegionFails = 0; // fillRegionColor fail (KHÔNG được xoá cả atlas)
        // Chống in-flight write: ghi shadow→GPU vào buffer/texture mà encoder đã
        // commit nhưng GPU chưa execute (commitAndWait chưa chạy).
        uint64_t bufOrphan = 0;      // flush phải orphan (tạo MTLBuffer mới) thay vì ghi tại chỗ
        uint64_t bufWaitStall = 0;   // flush buffer quá lớn → commitAndWait ( stall, hiếm )
        uint64_t uboFromMap = 0;     // UBO đọc từ gpu->contents() vì buffer đang mapped
        uint64_t texWasRTFlush = 0;  // flush staging trên texture wasRT (nội dung chỉ trên GPU)
        uint64_t texWaitStall = 0;   // flush texture in-flight → commitAndWait trước khi ghi
        // IR lowering stats (chứng minh 1 GL → 0 Metal khi không đổi):
        uint64_t encodersCreated = 0; // số MTLRenderCommandEncoder đã tạo (muốn << draws)
        uint64_t encoderReused = 0;   // số draw tái dùng encoder đang mở (batching)
        uint64_t pipelineReused = 0;  // số draw giữ nguyên pipeline (skip setPipeline)
        uint64_t stateSkipped = 0;    // số set* đã bỏ qua nhờ dirty-check (viewport/cull/...)
        uint64_t uniformReused = 0;   // số draw tái dùng uniform buffer (uniforms không đổi)
        uint64_t depthReused = 0;     // số draw tái dùng depth state (skip makeDepthStencil)
        uint64_t pipelineLookups = 0; // số lần gọi bridge makeCustomPipeline (muốn giảm)
        uint64_t pipelineLookupSkipped = 0; // số draw bỏ cả bridge lookup nhờ IR key cache
        uint64_t bufferCoalesced = 0; // số glBufferSubData gộp (defer, chưa tính flush)
        uint64_t bufferFlushes = 0;   // số lần flush buffer staging lên GPU
        uint64_t texCoalesced = 0;    // số glTexSubImage gộp vào staging
        uint64_t texFlushes = 0;      // số lần flush texture staging (replaceRegion)
        // Deferred full (Phase 1-3): bằng chứng gom lệnh giảm Metal calls.
        uint64_t traceSkipped = 0;    // số draw bỏ trace-encoder thừa (Apple path)
        uint64_t diagSkipped = 0;     // số diagnostic readback/log đã bỏ (release)
        uint64_t ringAllocs = 0;      // số temp upload từ ring (0 MTLBuffer alloc)
        uint64_t ringWraps = 0;       // số lần ring xoay frame (triple-buffer)
        uint64_t tempAllocs = 0;      // số TempUpload rơi về newBuffer (ring đầy/Null)
        uint64_t flushAvoided = 0;    // số lần stage KHÔNG flush encoder nhờ conditional-flush
        uint64_t hazardSplits = 0;    // số lần split pass do feedback hazard (TBDR đúng)
        uint64_t multidrawBatched = 0;// số sub-draws trong MultiDraw* đã batch
        uint64_t psoPrewarmed = 0;    // số pipeline đã prewarm trước frame đầu
        std::map<GLuint, uint64_t> progEncoded; // program id -> số draw đã encode
        // P0 memory accounting (điều tra jetsam): tách shadow CPU (TGLMT tự giữ,
        // dùng được trên cả Null backend) khỏi tài nguyên GPU thật (Shared → cũng
        // là RAM nhưng do Metal quản lý). Shadow = ứng cử viên bị cắt ở P1.
        uint64_t memTexBase = 0;      // sum TextureObject::pixels
        uint64_t memTexMip = 0;       // sum mipData[*].pixels (level >0)
        uint64_t memTexFace = 0;      // sum faces[*] (cubemap)
        uint64_t memBufShadow = 0;    // sum BufferObject::data
        uint64_t memGpuTex = 0;       // sum GPU texture bytes
        uint64_t memGpuBuf = 0;       // sum BufferObject::gpu (bản chính)
        uint64_t memGpuBufPool = 0;   // sum BufferObject::pool slots (xoay in-flight)
        uint64_t memGpuRing = 0;      // sum Context::ringBuf (temp upload 3x4MB)
        uint64_t nTextures = 0, nBuffers = 0, nBufferStaged = 0;
        // Phân chia thời gian CPU theo pha (nanoseconds, tích luỹ) — log build=
        // tách ra drawMs/clrMs/endMs/stallMs để biết frame ~50ms đi đâu khi
        // thr=0 (GPU không nghẽn) mà FPS vẫn thấp. Không cần profiler trên máy.
        uint64_t nsDraw = 0;         // trong AppleDrawGL (encode 1 draw)
        // Chia pha AppleDrawGL (chỉ cộng khi DiagOn — release giữ throughput).
        // Perf harness đọc trực tiếp để tìm hot path, không in ra log release.
        uint64_t nsPipe = 0;         // build key + lookup pipeline
        uint64_t nsUniform = 0;      // staging + upload uniforms tách VS/FS
        uint64_t nsUbo = 0;          // bind UBO per-stage
        uint64_t nsSamp = 0;         // bind texture + sampler
        uint64_t nsIdx = 0;          // rewrite baseVertex + ring upload index
        uint64_t nsClear = 0;        // trong glClear
        uint64_t nsEnd = 0;          // trong Renderer::EndFrame (flush + present)
        uint64_t nsStall = 0;        // trong Context::CommitAndWait (chờ GPU xong)
        uint64_t nsThrottle = 0;     // trong Context::ThrottleGpu (chờ CB cũ nhất) — luôn đo
        uint64_t nPool = 0;          // số slot pool đang có buffer (mem frame=)
        uint64_t maxBuf = 0;         // buffer lớn nhất (bytes) — ai chiếm buf=420MB
        // glBlitFramebuffer = hotspot #1 (gltop#1: 6.5–26ms mỗi frame, 1 call/frame).
        // 5 counters này nói rõ nó rơi vào nhánh nào để biết đường fix.
        uint64_t blitIdentical = 0;  // rect src == dst (không scale, không offset) → đủ điều kiện GPU
        uint64_t blitScaled = 0;     // rect có scale
        uint64_t blitLinear = 0;     // filter != NEAREST
        uint64_t blitFast = 0;       // đi được GPU blit (không readback)
        uint64_t blitFastFail = 0;   // thử GPU blit nhưng bridge từ chối (định dạng/...)
        uint64_t blitCpu = 0;        // rơi CPU fallback: readback + vòng pixel/frame
        // p7: glClear dồn clear-ONLY pass vào chung 1 command buffer.
        // clears = số glClear đi qua makeClearEncoder; clearCBs = số CB đã commit.
        // clears/clearCBs = tỉ lệ dồn (muốn ~1 CB cho nhiều clear liên tiếp).
        uint64_t clears = 0;
        uint64_t clearCBs = 0;
        // P1 deferred compute: dispatches = số glDispatchCompute* đã encode;
        // computeCBs = số CB compute đã commit (dispatches/computeCBs = tỉ lệ dồn;
        // sync mode: mỗi dispatch 1 CB. Muốn computeCBs << dispatches).
        uint64_t computeDispatches = 0;
        uint64_t computeCBs = 0;
    };
    AppleStats appleStats;

    // ARB_pipeline_statistics_query — software counter (spec §18.4.2).
    // Metal KHÔNG có hardware counter cho số lần gọi shader; TGLMT đếm chính xác
    // những gì tính được từ state draw (vertex/primitive/VS-invocation = count×inst
    // và số primitive theo mode). Fragment-shader-invocation KHÔNG tính được →
    // extension không được quảng cáo (xem gl_error_string_debug.cpp) cho tới khi
    // đường counter GPU (P5) chạy thật. Đếm luôn, query bất cứ lúc nào cũng trả
    // đúng phần tính được.
    struct PipeStats {
        uint64_t vertsSubmitted = 0;   // GL_VERTICES_SUBMITTED_ARB
        uint64_t primsSubmitted = 0;   // GL_PRIMITIVES_SUBMITTED_ARB
        uint64_t vsInvocations = 0;    // GL_VERTEX_SHADER_INVOCATIONS_ARB
        uint64_t gsInvocations = 0;    // GL_GEOMETRY_SHADER_INVOCATIONS
        uint64_t gsPrimsWritten = 0;   // GL_GEOMETRY_SHADER_PRIMITIVES_WRITTEN_ARB
        uint64_t fsInvocations = 0;    // GL_FRAGMENT_SHADER_INVOCATIONS_ARB (0: không đo được)
        uint64_t csInvocations = 0;    // GL_COMPUTE_SHADER_INVOCATIONS
        uint64_t xfbPrimsWritten = 0;  // GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN
        uint64_t xfbOverflow = 0;      // GL_TRANSFORM_FEEDBACK_OVERFLOW
        uint64_t xfbStreamOverflow[4] = {0, 0, 0, 0}; // GL_TRANSFORM_FEEDBACK_STREAM_OVERFLOW
    } pipeStats;

    // Occlusion ANY_SAMPLES (EXT_occlusion_query_boolean): buffer visibility
    // do device sở hữu (IDevice::visibilityBuffer), đính trên render pass
    // descriptor. Context chỉ track query active + slot offset.
    static constexpr uint64_t kOcclNumSlots = 256;
    GLuint occlActiveQ = 0;                     // id query occlusion đang active (0 = none)
    uint64_t occlSlot = 0;                      // byte offset của slot active
    bool occlPendingRead = false;               // đã glEndQuery, chờ đọc kết quả

    // RAII đo thời gian CPU của một pha: khai báo biến ở đầu hàm, huỷ tự cộng
    // thời gian vào AppleStats::*field. Không nhánh return nào bị sót.
    struct PhaseTimer {
        AppleStats* st;
        uint64_t AppleStats::*field;
        std::chrono::steady_clock::time_point t0;
        PhaseTimer(AppleStats& s, uint64_t AppleStats::*f)
            : st(&s), field(f), t0(std::chrono::steady_clock::now()) {}
        ~PhaseTimer() {
            auto d = std::chrono::steady_clock::now() - t0;
            st->*field +=
                (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();
        }
    };
    // Như PhaseTimer nhưng chỉ đo khi active (DiagOn) — release không mất
    // clock call nào trong draw path nóng.
    struct DiagPhase {
        AppleStats* st;
        uint64_t AppleStats::*field;
        std::chrono::steady_clock::time_point t0;
        bool on;
        DiagPhase(AppleStats& s, uint64_t AppleStats::*f, bool active)
            : st(&s), field(f), t0(), on(active) {
            if (on) t0 = std::chrono::steady_clock::now();
        }
        ~DiagPhase() {
            if (!on) return;
            auto d = std::chrono::steady_clock::now() - t0;
            st->*field +=
                (uint64_t)std::chrono::duration_cast<std::chrono::nanoseconds>(d).count();
        }
    };

    // IR lowering — deferred materialization (1 OpenGL → 0 Metal nếu chưa cần):
    // pendingEncoder giữ MTLRenderCommandEncoder mở xuyên suốt các draw liên tiếp
    // cùng target; chỉ flush (endEncoding+commitNoWait) khi target đổi / readback /
    // blit / present / frame kết thúc. pending* là shadow của Metal state đã encode,
    // dùng để dirty-check: chỉ encode thứ thực sự đổi.
    std::shared_ptr<metal::IRenderEncoder> pendingEncoder;
    std::shared_ptr<metal::IRenderTarget> pendingTarget;
    std::shared_ptr<metal::IRenderPipeline> pendingPipeline;
    // P1 deferred compute: glDispatchCompute* liên tiếp dồn vào 1 compute encoder
    // (1 MTLCommandBuffer) tới điểm cần thứ tự: draw/clear kế tiếp (commit trước
    // CB của chúng — queue Metal in-order + hazard tracking), glMemoryBarrier,
    // readback/glFinish (commit + wait), frame end. Bất biến: pendingCompute và
    // pendingEncoder không bao giờ cùng tồn tại (dispatch flush render trước;
    // render encoder mới flush compute trước). TGLMT_COMPUTE_SYNC=1 → mỗi
    // dispatch commit+wait ngay (hành vi cũ, an toàn chẩn đoán).
    std::shared_ptr<metal::IComputeEncoder> pendingCompute;
    uint64_t pendingComputeDispatches = 0;
    // Flush compute encoder đang giữ: wait=true → end+commit+waitUntilCompleted
    // (điểm đọc CPU); false → end+commit NoWait (điểm cần thứ tự GPU).
    void FlushPendingCompute(bool wait);
    // P1: buffer từng bind làm SSBO/atomic trong dispatch CHƯA được CPU chờ →
    // có thể chứa dữ liệu GPU đang ghi dở. CPU đọc (map/GetBufferSubData/PBO)
    // buffer này phải chờ compute (SyncComputeWritesTo) — ngoài ra 0 chi phí.
    std::vector<uint32_t> computeWriteBuffers;
    void NoteComputeWriter(GLuint buf) {
        if (!buf) return;
        for (uint32_t v : computeWriteBuffers)
            if (v == buf) return;
        computeWriteBuffers.push_back(buf);
    }
    bool BufferWrittenByCompute(GLuint buf) const {
        for (uint32_t v : computeWriteBuffers)
            if (v == buf) return true;
        return false;
    }
    // Đồng bộ trước khi CPU đọc nội dung buffer: nếu buffer nằm trong tập compute
    // ghi → chờ GPU execute xong (CommitAndWait clear luôn tập này).
    void SyncComputeWritesTo(GLuint buf);
    bool pendingHasDepth = false;
    GLuint pendingDrawFBO = 0xFFFFFFFFu; // FBO id của pass đang mở (0=default)
    // EXT_separate_shader_objects: program đặt bởi glActiveProgramEXT (state thuần).
    GLuint activeProgramEXT = 0;
    GLuint pendingColorTex = 0xFFFFFFFFu; // color texture id att0 khi FBO!=0 (hazard)
    // MRT: texture id từng slot glDrawBuffers của pass đang mở (so reuse + hazard).
    GLuint pendingColorIds[8] = {};
    uint8_t pendingColorCount = 0;
    // Color identity đầy đủ cho reuse-check (đối xứng depth bên dưới): chỉ so
    // texture id là THIẾU — cùng FBO+texture nhưng đổi level/layer (mip view
    // animate của atlas) hoặc texture bị realloc (con trỏ view mới) mà vẫn
    // reuse encoder cũ = vẽ vào level/view cũ, level đích giữ alpha=0.
    GLint pendingColorLevels[8] = {};
    GLint pendingColorLayers[8] = {};
    const metal::ITexture* pendingColorPtrs[8] = {};
    // Depth identity của pass đang mở (so reuse encoder): chỉ so color ids là
    // THIẾU — đổi depth attachment (kể cả cùng FBO đổi depthTex/level/layer
    // qua glFramebufferTexture*) mà vẫn reuse encoder cũ = vẽ vào depth cũ /
    // Metal validation fault. Ghi lúc tạo pass (gl_apple_draw), so trong
    // attachmentsMatch: id + level + layer + con trỏ ITexture thật + samples.
    // Default framebuffer: id=0, ptr=nullptr (depth nội bộ của target).
    GLuint pendingDepthTex = 0;
    GLint pendingDepthLevel = 0;
    GLint pendingDepthLayer = -1;
    const metal::ITexture* pendingDepthPtr = nullptr;
    uint32_t pendingSamples = 1;
    // Texture đang là attachment của pass mở? (realloc storage lúc đang render → phải flush trước)
    bool IsPendingColorId(GLuint id) const {
        if (pendingColorTex == id) return true;
        for (uint8_t i = 0; i < pendingColorCount && i < 8; ++i)
            if (pendingColorIds[i] == id && id != 0) return true;
        return false;
    }
    // GL_READ_BUFFER hiện hành (spec §18.2): FBO bound READ_FRAMEBUFFER →
    // f.readBuffer (NONE được phép, COLOR_ATTACHMENTi); default FB → shadow
    // 0x0C02 (mặc định BACK).
    GLenum CurrentReadBuffer() const {
        GLuint fbo = state.BoundReadFBO();
        if (fbo == 0) {
            GLenum rb = 0x0405; // GL_BACK (default framebuffer double-buffered)
            state.GetShadow(0x0C02 /*READ_BUFFER*/, &rb, sizeof(rb));
            return rb;
        }
        auto it = fbos.find(fbo);
        return (it == fbos.end()) ? (GLenum)0x8CE0 : it->second.readBuffer;
    }
    // GL_DRAW_BUFFERi hiện hành (i < 8): FBO bound DRAW → drawBuffers pad
    // GL_NONE; default FB → i==0 là shadow 0x0C01 (mặc định BACK), i>0 là NONE
    // (fragment color khác 0 mặc định là NONE, spec §17.4.1).
    GLenum CurrentDrawBuffer(GLuint i) const {
        if (i >= 8) return 0x0000;
        GLuint fbo = state.BoundDrawFBO();
        if (fbo == 0) {
            if (i != 0) return 0x0000;
            GLenum db = 0x0405; // GL_BACK
            state.GetShadow(0x0C01 /*DRAW_BUFFER*/, &db, sizeof(db));
            return db;
        }
        auto it = fbos.find(fbo);
        if (it == fbos.end()) return 0x0000;
        const auto& d = it->second.drawBuffers;
        return i < d.size() ? d[i] : (GLenum)0x0000;
    }
    // GL_READ_BUFFER → attachment slot cho glReadPixels/glCopyTex*/blit
    // (spec §18.2/§18.3: nguồn đọc là READ_BUFFER, không phải luôn attachment 0).
    // GL_COLOR_ATTACHMENTi → i; GL_NONE → -1 (caller báo INVALID_OPERATION);
    // GL_BACK/GL_FRONT (default FB) → 0.
    GLint ReadBufferSlot() const {
        GLenum rb = CurrentReadBuffer();
        if (rb >= 0x8CE0 && rb <= 0x8CE7) return (GLint)(rb - 0x8CE0);
        if (rb == 0x0000 /*GL_NONE*/) return -1;
        return 0;
    }
    bool pendingViewportValid = false;
    metal::Viewport pendingViewport{0,0,0,0,0,1};
    bool pendingCullValid = false;
    bool pendingCullEnabled = false;
    uint32_t pendingCullMode = 0, pendingFrontFace = 0;
    // GL_DEPTH_CLAMP (ARB_depth_clamp) → MTLDepthClipModeClamp/Clip.
    bool pendingDepthClampValid = false;
    bool pendingDepthClamp = false;
    bool pendingBlendValid = false;
    float pendingBlend[4] = {0,0,0,0};
    bool pendingDepthValid = false;
    uint32_t pendingDepthFunc = 0;
    bool pendingDepthMask = true;
    std::shared_ptr<metal::IDepthStencilState> pendingDepthState;
    bool pendingFillValid = false;
    bool pendingFillLines = false;
    // glPolygonOffset / glPolygonOffsetClamp (ARB_polygon_offset_clamp) → Metal
    // setDepthBias:slopeScale:clamp:. Đúng spec: bias = units × r (r = minimum
    // resolvable difference), slopeScale = factor, clamp = clamp (0 = không clamp,
    // theo convention của Vulkan/Metal).
    bool pendingPolyOffValid = false;
    float pendingPolyBias = 0.0f, pendingPolySlope = 0.0f, pendingPolyClamp = 0.0f;
    bool pendingScissorValid = false;
    bool pendingScissorEnabled = false;
    metal::ScissorRect pendingScissor{0,0,0,0};
    // Bind-state dedupe KHÔNG đặt ở Context: mọi site bind (tess/capture/
    // atomic/image) đều phải cập nhật thì dễ quên → cache sai → đọc nhầm
    // buffer. Thay vào đó chính IRenderEncoder tự nhớ state đã encode (state
    // Metal sống trong encoder) và bỏ qua lệnh lặp. Xem MetalInterface.h.
    // Uniform staging cache: program → bytes lần cuối đã upload (tránh newBuffer mỗi draw
    // khi uniforms không đổi). Chỉ dùng cho vs/fsUB 16-slot; UBO per-draw vẫn upload
    // vì buffer source có thể đổi qua glBufferSubData.
    struct UniformCache {
        std::vector<uint8_t> vsBytes, fsBytes;
        std::shared_ptr<metal::IBuffer> vsBuf, fsBuf;
        size_t vsOff = 0, fsOff = 0;
        GLuint prog = 0;
        bool valid = false;
        // Gen uniform của program lúc staging (xem ProgramObject::uniformGen):
        // khớp gen hiện tại → bỏ hẳn dựng staging + memcmp ở draw sau.
        uint64_t stagedGen = 0;
    };
    UniformCache uniformCache;
    // IR pipeline-key cache (Deferred State Translation đầy đủ):
    // key = mọi input bridge dùng để build PSO (libs+fmt+attribs+stride+depth+blend).
    // Nếu key giống pending → tái dùng pendingPipeline, BỎ CẢ bridge lookup
    // (trước đây mỗi draw vẫn build string + mutex dù đã cache PSO).
    struct PipelineKey {
        // identity của ILibrary (serial ổn định theo vòng đời), KHÔNG phải
        // con trỏ: relink tạo library mới có thể trùng địa chỉ cũ ⇒ cache
        // trả về pipeline của shader cũ (shader mới không bao giờ chạy).
        uint64_t vsLib = 0;
        uint64_t fsLib = 0;
        // Số lần link của program (xem ProgramObject::linkGen) — đảm bảo
        // cache KHÔNG BAO GIỜ trùng khoá dù identity có bị trùng.
        uint64_t programGen = 0;
        metal::PixelFormat fmt = metal::PixelFormat::Invalid;
        uint32_t stride = 0;
        bool depth = false;
        uint32_t samples = 1;
        bool stencil = false;
        // Format depth THẬT của target (opts.depthFmt): bridge ghi vào PSO
        // descriptor. Thiếu trong key ⇒ hai target cùng (depth,stencil) bool
        // nhưng khác depth format (Depth32Float vs Depth24Stencil8) hit nhầm
        // PSO cũ. Bất biến "(depth,stencil) ⇒ depthFmt" chỉ đúng khi còn 2
        // format — khoá bằng field tường minh.
        metal::PixelFormat depthFmt = metal::PixelFormat::Invalid;
        // GL_SAMPLE_ALPHA_TO_COVERAGE (0x8010) → MTLRenderPipelineDescriptor
        // alphaToCoverageEnabled (bridge đọc từ PipelineOpts). Pipeline PSO
        // bake cờ này ⇒ phải nằm trong key, thiếu là tái dùng PSO sai MSAA.
        bool alphaToCoverage = false;
        metal::StencilDesc stencilDesc;
        // MRT: format + blend + writeMask từng slot glDrawBuffers.
        uint32_t colorCount = 1;
        metal::PixelFormat colorFmts[8] = {};
        metal::AttachmentBlend blends[8];
        // Mảng cố định (tối đa 16 attrib theo GL): tránh vector + cấp phát lại
        // mỗi draw khi so sánh pipeline key.
        uint32_t nAttribs = 0;
        metal::CustomAttrib attribs[16] = {};
        bool operator==(const PipelineKey& o) const {
            if (vsLib != o.vsLib || fsLib != o.fsLib ||
                programGen != o.programGen || fmt != o.fmt ||
                stride != o.stride || depth != o.depth || samples != o.samples ||
                stencil != o.stencil || depthFmt != o.depthFmt ||
                colorCount != o.colorCount ||
                alphaToCoverage != o.alphaToCoverage)
                return false;
            if (stencil) {
                if (stencilDesc.enabled != o.stencilDesc.enabled) return false;
                if (stencilDesc.enabled) {
                    auto faceEq = [](const metal::StencilFaceDesc& a,
                                     const metal::StencilFaceDesc& b) {
                        return a.func == b.func && a.ref == b.ref &&
                               a.readMask == b.readMask && a.writeMask == b.writeMask &&
                               a.sfail == b.sfail && a.dpfail == b.dpfail &&
                               a.dppass == b.dppass;
                    };
                    if (!faceEq(stencilDesc.front, o.stencilDesc.front) ||
                        !faceEq(stencilDesc.back, o.stencilDesc.back)) return false;
                }
            }
            for (uint32_t i = 0; i < colorCount && i < 8; ++i) {
                if (colorFmts[i] != o.colorFmts[i]) return false;
                const auto& a = blends[i];
                const auto& b = o.blends[i];
                if (a.enabled != b.enabled || a.writeMask != b.writeMask) return false;
                if (a.enabled) {
                    if (a.srcRGB != b.srcRGB || a.dstRGB != b.dstRGB ||
                        a.srcAlpha != b.srcAlpha || a.dstAlpha != b.dstAlpha ||
                        a.rgbOp != b.rgbOp || a.alphaOp != b.alphaOp)
                        return false;
                }
            }
            if (nAttribs != o.nAttribs) return false;
            for (uint32_t i = 0; i < nAttribs; ++i) {
                const auto& a = attribs[i];
                const auto& b = o.attribs[i];
                if (a.loc != b.loc || a.size != b.size || a.type != b.type ||
                    a.normalized != b.normalized || a.offset != b.offset ||
                    a.bufferIndex != b.bufferIndex || a.stride != b.stride ||
                    a.divisor != b.divisor)
                    return false;
            }
            return true;
        }
        // FNV-1a trên ĐÚNG các field operator== so sánh (key bằng nhau ⇒
        // hash bằng nhau): cache lọc entry bằng hash trước khi == toàn bộ.
        uint64_t hash() const {
            uint64_t h = 0xCBF29CE484222325ull;
            auto mix = [&h](uint64_t v) {
                h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
            };
            mix(vsLib); mix(fsLib); mix(programGen);
            mix((uint64_t)(uint32_t)fmt); mix(stride);
            mix(depth ? 1 : 0); mix(samples); mix(stencil ? 1 : 0);
            mix((uint64_t)(uint32_t)depthFmt);
            mix(colorCount); mix(alphaToCoverage ? 1 : 0);
            if (stencil && stencilDesc.enabled) {
                auto face = [&mix](const metal::StencilFaceDesc& f) {
                    mix(f.func); mix((uint64_t)(uint32_t)f.ref);
                    mix(f.readMask); mix(f.writeMask);
                    mix(f.sfail); mix(f.dpfail); mix(f.dppass);
                };
                face(stencilDesc.front); face(stencilDesc.back);
            }
            for (uint32_t i = 0; i < colorCount && i < 8; ++i) {
                mix((uint64_t)(uint32_t)colorFmts[i]);
                const auto& b = blends[i];
                mix(b.enabled ? 1 : 0); mix(b.writeMask);
                if (b.enabled) {
                    mix(b.srcRGB); mix(b.dstRGB); mix(b.srcAlpha); mix(b.dstAlpha);
                    mix(b.rgbOp); mix(b.alphaOp);
                }
            }
            mix(nAttribs);
            for (uint32_t i = 0; i < nAttribs; ++i) {
                const auto& a = attribs[i];
                mix(a.loc); mix(a.size); mix(a.type); mix(a.normalized ? 1 : 0);
                mix(a.offset); mix(a.bufferIndex); mix(a.stride); mix(a.divisor);
            }
            return h ? h : 1;
        }
    };
    PipelineKey pendingPipeKey;
    bool pendingPipeValid = false;
    // PSO đã resolve từ key (sống qua flush encoder — PSO tái dùng cho pass sau).
    // Khác pendingPipeline (state đã bind trong encoder đang mở, reset khi flush).
    std::shared_ptr<metal::IRenderPipeline> cachedPipe;
    // MRU N-entry cho key→PSO: game ping-pong vài pipeline liên tục
    // (opaque/cutout/translucent/entity/GUI) nên cache 1 entry miss hoài →
    // bridge lookup (string+mutex) mỗi draw. Tuyến tính N nhỏ rẻ hơn nhiều.
    static constexpr size_t kPipeCacheN = 32;
    struct PipeCacheEnt {
        PipelineKey key;
        uint64_t hash = 0; // key.hash() lúc insert — lọc nhanh trước ==
        std::shared_ptr<metal::IRenderPipeline> pipe;
        bool valid = false;
    };
    PipeCacheEnt pipeCache[kPipeCacheN];
    // ---- Resource staging (upload coalescing): buffer + texture updates defer ----
    // Buffer: glBufferSubData* chỉ memcpy vào shadow + ghi range vào staging;
    // GPU copy + didModifyRange dồn đến FlushBufferStaging() (trước draw dùng buffer,
    // ReadPixels/Blit/finish). Các range kề/chồng được merge → 1 memcpy+didModify.
    // bytes != rỗng: payload đi theo range (dùng khi shadow CPU đã bỏ — P1). Flush
    // ghi payload đè lên GPU buffer, phần ngoài range lấy từ GPU/shadow cũ.
    struct BufRange { size_t off = 0, len = 0; std::vector<uint8_t> bytes; };
    std::unordered_map<GLuint, std::vector<BufRange>> pendingBufRanges;
    // stage + merge (upload coalescing). src != nullptr → carry payload (shadow rỗng).
    void StageBufferRange(GLuint buf, size_t off, size_t len, const uint8_t* src = nullptr);
    void FlushBufferStaging(GLuint buf); // flush 1 buffer (merge ranges)
    void FlushAllBufferStaging();        // flush tất cả (finish/readback)
    struct BufferView { const uint8_t* p = nullptr; size_t size = 0; };
    // Đồng bộ + trả nội dung buffer hiện hành (xả staging trước nếu shadow rỗng).
    BufferView SyncBuffer(GLuint buf);
    // PBO pack: trả shadow CPU sẵn sàng ghi [0, end). Shadow có thể đã bị bỏ
    // trên Apple backend (P1) → materialize từ GPU trước, rồi resize.
    std::vector<uint8_t>* MutablePbo(GLuint buf, size_t end);
    // Texture: glTexSubImage* ghi region vào staging (kèm payload bytes — P1);
    // replaceRegion dồn đến FlushTextureStaging() (trước draw sampling texture đó,
    // blit/readback). Merge khi cùng texture và regions kề nhau cùng row pitch.
    // bytes tight w*h*bpp: đi theo region nên flush KHÔNG cần shadow CPU — đó là
    // thứ cho phép bỏ bản sao base-level (P1: mỗi texture từng giữ 2 bản).
    struct TexRegion { uint32_t x = 0, y = 0, w = 0, h = 0; GLenum format = 0; GLenum type = 0;
                       std::vector<uint8_t> bytes; };
    std::unordered_map<GLuint, std::vector<TexRegion>> pendingTexRegions;
    void FlushTextureStaging(GLuint tex); // flush 1 texture (gộp regions thành bbox)
    void FlushAllTextureStaging();
    // In-flight guard dùng chung: texture vừa được sample bởi CB đã commit
    // mà GPU chưa execute (lastReadGen == waitGen) → mọi đường GHI THẲNG lên
    // GPU (kể cả level>0/cube tức thì, không qua staging) phải đợi trước khi
    // replaceRegion, nếu không CB đang bay đọc nội dung mới → texture chớp.
    void WaitTextureInflightRead(TextureObject& tx);
    // IR: giữ temp buffers (uniform/UBO/index rewrite) sống đến flush.
    // Encoder Metal giữ con trỏ MTLBuffer; nếu shared_ptr chết trước commit,
    // ARC release có thể thu hồi trước khi GPU chạy → phải giữ ở đây.
    std::vector<std::shared_ptr<metal::IBuffer>> pendingKeep;
    void FlushPendingEncoder(); // end encoder + flush batch CB (observer đóng dấu stamps)
    // Same-CB batching: chỉ endEncoding encoder đang mở (FlushPendingCompute
    // trước như cũ) + reset shadow/keep của encoder đó, NHƯNG giữ nguyên
    // pendingPoolStamps/pendingTextureStamps/pendingUsed* — chúng được đóng
    // dấu bằng gen THẬT tại thời điểm batch CB commit (xem
    // RestampPendingAtBatchCommit qua device observer), không phải bây giờ
    // (batch chưa commit nên gen dự đoán cbCommitted+1 có thể lệch).
    void EndPendingEncoderOnly();
    // Device observer khi batch CB commit: đóng dấu lại slot pool/texture
    // bằng gen hiện tại của cbCommitted (đã gồm batch CB) rồi xoá cả 4 list
    // stamps/used của render. pendingComputeUsedBuffers KHÔNG xoá ở đây —
    // nó thuộc vòng đời FlushPendingCompute (compute CB riêng, không qua
    // batch). Chỉ gọi từ observer + fallback trong FlushPendingEncoder khi
    // observer không bắn (Null backend / batch rỗng).
    void RestampPendingAtBatchCommit();
    void InvalidatePendingOnTargetChange(); // helper khi FBO đổi (flush nếu target khác)
    // ---- Deferred full (Phase 1-3): diag gate + conditional flush + ring ----
    // DiagOn: chỉ bật diagnostic nặng (fprintf/readback/scan). Đọc opt.diag —
    // launcher bật qua TGLMT_DIAG=1 (mục TGLMT ở tab Đồ hoạ), không cần rebuild.
    // Release/Minecraft thật: tắt để giữ 60fps, vẫn giữ LogDebug callback.
    bool DiagOn();
    // ---- TexBind ring (Fix #6: chẩn đoán bind divergence từ xa) ----
    // Ghi mọi glActiveTexture/glBindTexture/glBindTextureUnit/glBindTextures/
    // glGenTextures/glDeleteTextures (1 dòng/call, không alloc). Dump khi bind
    // id chưa có trong registry (bindheal#) hoặc draw shadow-like sample sai
    // texture (shadowmis#/shadowsig#) → thấy ngay call nào làm unit trỏ sai.
    struct TexBindRec { uint64_t seq; char op; GLuint unit; GLuint tex; GLenum target; };
    static constexpr int kTexRingN = 96;
    TexBindRec texRing[kTexRingN] = {};
    uint32_t texRingHead = 0, texRingCount = 0;
    uint64_t texRingSeq = 0;
    void RecordTexBind(char op, GLuint unit, GLuint tex, GLenum target) {
        TexBindRec& r = texRing[texRingHead];
        r.seq = ++texRingSeq; r.op = op; r.unit = unit; r.tex = tex; r.target = target;
        texRingHead = (texRingHead + 1) % kTexRingN;
        if (texRingCount < kTexRingN) ++texRingCount;
    }
    void DumpTexBindRing(const char* tag); // impl Context.cpp (oldest → newest)
    // Tài nguyên đã dùng trong pass đang mở (để conditional-flush: stage không
    // liên quan thì KHÔNG phá batching). Ghi nhận ở AppleDrawGL khi bind.
    // Vector + linear find thay unordered_map: số phần tử rất nhỏ (vài chục
    // buffer của 1 pass) nên unordered_map chỉ thêm malloc/free mỗi draw.
    struct UsedRec { uint32_t id = 0; };
    std::vector<UsedRec> pendingUsedBuffers;
    std::vector<UsedRec> pendingComputeUsedBuffers;
    std::vector<UsedRec> pendingUsedTextures;
    void NoteBufferUsed(GLuint buf);
    void StampPoolBuffer(GLuint bufId, BufferObject& bo);
    // Slot ring (uniform/UBO/index) mà encoder đang mở đã bind vào: mốc
    // ringUsedGen chỉ ghi lúc RingAlloc, nhưng gen-hit/memcmp-hit/index-cache
    // bind lại region CŨ vào batch mới mà không alloc ⇒ reader gen thật lệch
    // mốc. RestampPendingAtBatchCommit đóng lại ringUsedGen[slot] bằng gen
    // CB THẬT (mirror pendingPoolStamps/pendingTextureStamps), để guard
    // reset cursor ở NextFrame không bao giờ cho ghi đè region chưa đọc xong.
    void NoteRingRef(metal::IBuffer* buf);
    std::vector<uint8_t> pendingRingRefs; // slot indices, khử trùng tại chỗ
    // Diag ring-bind verify (A11 tint hunt): ghi lại (prog, buf, off, bytes
    // kỳ vọng của ColorModulator) tại mỗi lần bind plain-uniform; NextFrame
    // kế tiếp kiểm chứng bytes còn nguyên trong ring. Lệch = bị ghi đè sau
    // upload (overwrite-after-bind) — phân biệt với lỗi packing/bind.
    struct RingBindRec {
        GLuint prog = 0;
        metal::IBuffer* buf = nullptr;
        size_t off = 0;
        float expect[4] = {0, 0, 0, 0};
        uint64_t frame = 0; // frameSeq lúc bind (late-verify: giữ 3 frame)
    };
    std::vector<RingBindRec> pendingRingBinds;
    void RecordRingBind(GLuint prog, metal::IBuffer* buf, size_t off, const float expect[4]);
    void VerifyRingBinds();
    void NoteTextureUsed(GLuint tex);
    // Đóng dấu "texture này sắp được CB chứa draw hiện tại đọc": ghi gen dự
    // đoán (cbCommitted+1) ngay, và ghi vào pendingTextureStamps để
    // FlushPendingEncoder đóng lại bằng gen CB THẬT sau commit (gen dự đoán
    // lệch khi có CB khác commit xen giữa bind và commit của encoder).
    void StampTextureRead(TextureObject& tx, GLuint texId);
    std::vector<GLuint> pendingTextureStamps;
    // Slot pool (buffer id + con trỏ slot) mà encoder đang mở đã bind vào:
    // FlushPendingEncoder đóng lại usedGen bằng gen CB thật (xem
    // StampBufferPoolGen ở gl_apple_draw.cpp — gen dự đoán lúc bind lệch
    // khi có commit xen giữa bind và encoder commit → slot bị tái dùng sớm).
    std::vector<std::pair<GLuint, std::shared_ptr<metal::IBuffer>>> pendingPoolStamps;
    static bool UsedHas(const std::vector<UsedRec>& v, GLuint id) {
        for (const auto& r : v) if (r.id == id) return true;
        return false;
    }
    // ---- FBO wrap cache ----
    // device->wrapAsTarget() cấp phát 1 AppleTarget mới + mutex + set lookup mỗi
    // draw (và takeDepthInit phải tra mỗi lần). Cache theo (fbo, colorTex, depthTex)
    // + gen (gen tăng khi texture/FBO bị xoá) cho phép tái dùng target đang mở.
    struct WrapEntry {
        uint64_t gen = 0;
        GLuint fbo = 0;
        const metal::ITexture* col = nullptr; // att0 (so nhanh 1-attachment)
        const metal::ITexture* dep = nullptr;
        // MRT: danh sách slot glDrawBuffers (nullptr = GL_NONE), so khớp khi n>1.
        const metal::ITexture* cols[8] = {};
        uint8_t nCols = 0;
        std::shared_ptr<metal::IRenderTarget> tgt;
    };
    static constexpr int kWrapCacheN = 4;
    WrapEntry wrapCache[kWrapCacheN];
    uint32_t wrapNext = 0;
    uint64_t objectGen = 1; // tăng khi texture/FBO bị xoá hoặc resize
    std::shared_ptr<metal::IRenderTarget> WrapTarget(GLuint fbo, metal::ITexture* col,
                                                     metal::ITexture* dep);
    std::shared_ptr<metal::IRenderTarget> WrapTarget(GLuint fbo,
                                                     const metal::ITexture* const* cols,
                                                     uint32_t nCols, metal::ITexture* dep);
    // True nếu stage buffer/tex này bắt buộc flush encoder đang mở (đã dùng
    // trong pass). False → chỉ stage, giữ batching (đếm flushAvoided).
    bool MustFlushForBufferStage(GLuint buf);
    bool MustFlushForTextureStage(GLuint tex);
    // Ring allocator (triple-buffer, WWDC19 pattern): 3×4MB Shared buffers,
    // bump-pointer, xoay theo frame. TempUploads (uniform/UBO/index/fan-expand)
    // lấy từ đây → 0 MTLBuffer alloc trong frame. Trả (buf, offset); nullptr
    // khi chưa init/size quá lớn (caller fallback newBuffer + đếm tempAllocs).
    static constexpr size_t kRingSize = 4 * 1024 * 1024;
    // p6: 5 → 16 slot. Cửa sổ tái dùng cùng slot ring là kRingFrames frame
    // sau; mốc ringUsedGen ghi lệch 1 CB về phía sớm (xem Context::NextFrame)
    // ⇒ guard reset dùng so sánh NGHIÊM ngặt ringUsedGen<cbCompleted. Không
    // dựa vào giả định framesInFlight (LoadOptions cho tới 256 CB).
    static constexpr size_t kRingFrames = 16;
    std::shared_ptr<metal::IBuffer> ringBuf[kRingFrames];
    size_t ringCursor[kRingFrames] = {};
    // Đợi (cbCommitted) của frame gần nhất đã dùng slot ring — NextFrame chỉ
    // reset cursor khi GPU đã execute xong (không đoán theo số slot nữa).
    uint64_t ringUsedGen[kRingFrames] = {};
    uint64_t frameSeq = 0; // tăng mỗi EndFrame/NextFrame (triple-buffer rotation)
    // Số thứ tự draw (gl_DrawID cho đường raw SPIRV-Cross needsDrawIndex):
    // tăng MỖI lần AppleDrawGL nhận một draw (kể cả đường tess/GS trả sớm).
    // EmitDraw không truyền ordinal qua AppleDrawGL nên bộ đếm này là nguồn.
    uint64_t drawOrdinal = 0;
    std::pair<metal::IBuffer*, size_t> RingAlloc(size_t n, size_t align = 256);
    void NextFrame(); // xoay ring + tăng frameSeq (gọi ở BeginFrame/EndFrame)
    // commitAndWait bọc lại để đếm "thế hệ GPU đã kịp execute". Mọi site
    // device->commitAndWait() PHẢI qua đây, nếu không waitGen không tăng và
    // FlushBufferStaging sẽ orphan thừa (đúng nhưng chậm). CommitAndWait TỰ
    // FlushPendingEncoder TRƯỚC (đóng render encoder đang mở) rồi mới
    // commit+wait — caller không cần flush trước, và TUYỆT ĐỐI không gọi
    // device->commitAndWait() trực tiếp khi còn encoder đang mở (barrier
    // commit trước CB draw chưa endEncoding = thứ tự sai).
    void CommitAndWait();
    uint64_t waitGen = 1; // tăng mỗi lần GPU đã execute xong mọi command đã commit
    // ---- In-flight tracking (thay cho waitGen mỗi frame) ----
    // AppleDevice tăng cbCommitted mỗi [commandBuffer commit] và cbCompleted trong
    // addCompletedHandler. Một queue Metal thực thi IN ORDER ⇒ cbCompleted ==
    // số việc đã xong; chênh lệch = số frame việc đang bay.
    // In-flight write (ghi đè shared memory GPU đang đọc) chỉ xảy ra khi
    // GpuBusy(); buffer lúc đó xoay sang pool slot khác thay vì alloc mới.
    // Counters khai báo + định nghĩa ở gần `device` đầu class (shared_ptr) —
    // không lặp ở đây. GpuBusy phải chịu được shared_ptr chưa gắn (null).
    bool GpuBusy() const {
        return cbCommitted && cbCompleted &&
               cbCommitted->load(std::memory_order_relaxed) >
                   cbCompleted->load(std::memory_order_relaxed);
    }
    // Ngân sách CB đang bay (cbCommitted - cbCompleted) trước khi buộc chờ.
    // p6 đặt 4 khi mỗi frame commit ~3 CB. Đo trên máy thật (log 2026-12-13):
    // 17,7 CB/frame (10,4 encoder + 4,3 clear-batch + present + blit/compute)
    // nên ngân sách 4 < 0,25 frame → ThrottleGpu chờ ~8,9ms/frame dù GPU chỉ
    // dùng 50-78%. Đặt 32 ≈ dưới 2 frame CB: đủ sâu để GPU không đói, vẫn
    // chặn lặp vô hạn khi GPU tụt hậu bất thường (guard 8 vòng ở ThrottleGpu).
    static constexpr uint32_t kMaxFramesInFlight = 32;
    // Cấu hình runtime: launcher setenv TRƯỚC khi Context sinh ra (tab Đồ hoạ →
    // mục TGLMT). Compile-time chỉ là mặc định → không phải build lại dylib để
    // đổi. Mọi key đọc 1 lần trong LoadOptions().
    //   TGLMT_FRAMES_IN_FLIGHT 1..256 (mặc định kMaxFramesInFlight, đơn vị CB;
    //                                giá trị 1..15 bị kẹp lên 16 khi áp dụng)
    //   TGLMT_BUF_POOL         1..8  (mặc định 8 — slot buffer xoay khi GPU bận)
    //   TGLMT_POOL_MB          0..1024 (mặc định 192 — trần TỔNG slot pool).
    //   TGLMT_DIAG             1     (xem DiagOn)
    struct Options {
        uint32_t framesInFlight = kMaxFramesInFlight;
        // Slot pool/buffer: đủ cho số frame GPU đang bay đọc buffer dùng lại
        // mỗi frame (entity/dynamic VBO). Trần RAM do poolBudgetMB chặn.
        size_t bufPoolSlots = 8;
        // Trần pool (MB). Slot pool từng đo tới 320MB sau spike load chunk →
        // góp phần chạm jetsam (limit 2148MB). Vượt trần → KHÔNG alloc slot mới,
        // rớt vào nhánh chờ (CommitAndWait) thay vì giữ thêm RAM. 0 = không giới hạn.
        size_t poolBudgetMB = 192;
        // TGLMT_COMPUTE_SYNC=1: mỗi glDispatchCompute commit+wait ngay (hành vi
        // cũ — an toàn tuyệt đối, dùng để chẩn đoán). Mặc định 0: deferred.
        bool computeSync = false;
        bool diag = false;
    };
    Options opt;
    static Options LoadOptions();
    // Chặn CPU chỉ khi vượt ngân sách frame đang bay. Trước đây SwapBuffers
    // commitAndWait() MỖI frame → CPU/GPU nối tiếp (mất pipeline, +2 frame
    // input latency → lia cam nhanh thấy model đứng lại). Giờ chỉ chặn khi cần.
    void ThrottleGpu();
    // P0: đo lại shadow CPU vs GPU resource → appleStats.mem*. Chỉ để chẩn đoán
    // (quét toàn bộ textures/buffers) — gọi trước khi log frame=, không gọi /frame.
    void RefreshMemStats();
    // P1b: giải phóng phần TGLMT giữ THÊM mà đọc lại được từ GPU: shadow mip
    // (glTexSubImage2D level>0 trên texture immutable — Voxy: 126MB), shadow
    // face-mip, wrap-target cache (AppleTarget giữ id<MTLTexture>), pool buffer.
    // KHÔNG đụng shadow base/face (có thể là bản duy nhất của format chưa upload).
    // Trả số byte shadow đã trả lại. Gọi từ TGLMT_TrimMemory (memory warning của
    // launcher) hoặc MaybeTrimForAllocation trước alloc lớn.
    size_t TrimCachedMemory();
    // Gọi NGAY TRƯỚC khi cấp phát GPU >= ~32MB: nếu bộ nhớ còn dùng được
    // (os_proc_available_memory) < need + headroom thì TrimCachedMemory() trước
    // để không chạm trần Jetsam (iPhone 8 Plus ~2.1GB) khi Voxy tạo lại world.
    void MaybeTrimForAllocation(size_t needBytes);
    // P1: đọc level-0 texture từ GPU vào `out` (thoả w*h*4, row = w*4, không lật).
    // Trả false nếu không đọc được (Null / không phải RGBA8-ish / fail) → caller
    // dùng shadow. `out` sống đến hết frame và KHÔNG ghi ngược vào tx.pixels —
    // nếu ghi, shadow sẽ hồi sinh và nuốt mất đúng phần bộ nhớ P1 tiết kiệm.
    // face >= 0: đọc riêng một face cubemap qua textureLayerView (Metal cube
    // không cho readback nguyên texture như 2D). face < 0: 2D/array/3D volume.
    bool ReadTextureGPU(const TextureObject& tx, std::vector<uint8_t>& out, int face = -1,
                        int level = 0);
    // PSO prewarm (Phase 4): dựng trước pipeline cho program đã link để frame
    // đầu không hitch giây. Trả true nếu đã đảm bảo pipeline tồn tại.
    bool PrewarmPipelineForProgram(GLuint prog);

    // debug callback (glDebugMessageCallback)
    TGLMTDebugProc debugCb = nullptr;
    const void* debugUser = nullptr;

    void LogDebug(GLenum src, GLenum type, GLuint id, GLenum sev, const std::string& msg);

    Context(const std::string& backend = "null");
    // Đặt version/profile/flags của context. Dùng bởi tglmtCreateContextAttribs.
    // Trả false nếu (major, minor, profile) không hợp lệ (xem ValidateAttribs).
    bool SetVersionProfile(int major, int minor, GlProfile profile, uint32_t flags);
    // Version >= (major, minor)?
    bool VersionAtLeast(int major, int minor) const {
        return glMajor > major || (glMajor == major && glMinor >= minor);
    }
    // GLSL version đi kèm context ("" nếu context < 2.0 ⇒ không có GLSL).
    const char* ShadingLanguageVersion() const;
    // End any open Metal encoder before members die. Without this, a caller that
    // draws but never reaches Renderer::EndFrame aborts in Metal with
    // "Command encoder released without endEncoding" during Context destruction.
    ~Context();
private:
    static thread_local Context* tCurrent_;
    // Thread đang sở hữu context này làm current (0 = chưa ai giữ). MakeCurrent
    // trên thread khác khi owner != 0 và != thread gọi → no-op (không đổi
    // current của thread gọi, giữ nguyên hành vi cũ cho đường single-thread).
    // MakeCurrent(nullptr) / destructor của chính owner thread xoá owner.
    std::atomic<uint64_t> ownerThreadId_{0};
};

} // namespace tglmt
