#pragma once
// GLSLConverter — dịch GLSL ES 3.0/GL 4.60 (subset có tài liệu) sang MSL.
// KHÔNG đoán: ngoài subset sẽ báo lỗi rõ ràng (ok=false + log). Mọi shader của
// app Aquarium nằm trong subset; test pixel-proof so với spirv-cross.
//
// Subset hỗ trợ (vertex + fragment):
//  - `#version xxx` (bỏ qua, chấp nhận 300 es / 460 core)
//  - `layout(location=N) in/out` với float, vec2/3/4, mat4 (+ uint/int biến thể)
//  - `uniform` float/vec/mat + sampler2D (uniform block KHÔNG hỗ trợ → lỗi rõ)
//  - varyings in/out khớp location 2 stage; gl_Position/gl_PointSize (vertex),
//    gl_PointCoord (fragment → param [[point_coord]]),
//    gl_FragCoord (fragment → param [[position]]),
//    gl_FrontFacing (fragment → param [[front_facing]], entity PER_FACE_LIGHTING)
//  - `texture(sampler, uv)` [, bias] → .sample(); texelFetch → LỖI rõ
//  - `discard;` → `discard_fragment();`
//  - hàm/thân lệnh/biểu thức: pass-through (MSL tương thích C-like), trừ tên
//    varying/uniform/attribute được viết lại thành struct access.
//  - global `const` → thêm `constant`; global không-const → LỖI rõ.
// Quy ước sinh: vertex fn `TGLMT_vs`, fragment fn `TGLMT_fs`; varyings qua
// `[[user(locnN)]]` (đúng cách spirv-cross nối stage); uniforms vào
// `constant TGLMTUniforms& tglmt_u [[buffer(16)]]`; vertex input `TGLMT_VIn
// ... [[stage_in]]`; fragment input `TGLMT_FIn ... [[stage_in]]`.
// Kỷ luật code (không đoán mò): khai báo trước hàm; tên biến cục bộ/hàm helper
// không trùng tên varying/uniform/attribute; main không `return` sớm có giá trị
// (về `return;` trần được viết lại); không mảng/uniform-block/double/texelFetch.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace tglmt {

struct GLSLVar {
    std::string glslType;   // "vec3", "mat4", "sampler2D", ...
    std::string name;
    int location = -1;      // explicit layout, hoặc >=kTempLocBase (linker gán sau)
    // Dual-source (GL 3.3): layout(location=N, index=I). index=1 → MSL color(N+1)
    // khi N=0 (chỉ attachment 0 hợp lệ). Default 0 = MRT thường.
    int index = 0;
    // GLSL 4.60 §4.3.4 interpolation qualifier.
    //   ""             -> smooth (MSL default center_perspective)
    //   "flat"         -> [[flat]]        (MSL: no interpolation, provoking vertex)
    //   "noperspective"-> [[center_no_perspective]]
    //   "centroid"     -> [[center]]
    // Trước đây qualifier bị strip mà KHÔNG emit attribute tương ứng -> MSL
    // default center_perspective, tức GLSL "flat" lại nội suy mượt (sai spec).
    std::string interpolation;
    // Output fragment có layout(location=) TƯỜNG MINH hay không. Cần để phân
    // biệt "location thật" với "số tạm 900+" mà linker gán sau — nếu lẫn,
    // glBindFragDataLocation sẽ bị bỏ qua (GL: layout tường minh thắng).
    bool hasExplicitLocation = false;
    std::string mslType;    // "float3", "float4x4", ...
    size_t uniformOffset = 0; // chỉ cho uniforms
    size_t uniformSize = 0;
    int arraySize = 0;      // 0 = không mảng, >0 = uniform array[N] (vanilla/Sodium)
    // P-Tess T1: mảng per-vertex TCS `in/out T x[]` (unsized) → -1 lúc parse,
    // chuẩn hoá = tessVertices sau đó. SSBO unsized cũng dùng -1 (quy ước chung).
    bool isPatch = false;  // P-Tess: `patch out/in` (per-patch, khác per-vertex)
    bool isSampler = false;
    // Metal sampler attribute slot (khác texture slot khi sampler không dùng:
    // pack khai báo >16 texture nhưng chỉ sample một phần — Photon deferred4).
    int samplerSlot = -1;
    bool isBuffer = false;       // samplerBuffer/isamplerBuffer/usamplerBuffer
    std::string sampleType = "float"; // float/int/uint (cho buffer + read)
    bool isCube = false;   // samplerCube → texturecube (panorama)
    bool isArray = false;  // sampler2DArray → texture2d_array
    bool isShadow = false; // sampler2DShadow → texture2D approx (bỏ compare ref)
    bool is1D = false;     // P3: sampler1D → texture2d approx (storage w×1, y=0.5)
    bool is3D = false;     // P3: sampler3D → texture3d (GL_TEXTURE_3D thật)
    // VS attribute khai signed nhưng format GL là unsigned (Iris ENTITY_ID
    // `iris_Entity` = GL_UNSIGNED_SHORT×4, shader `in ivec3`): Metal GPU Apple từ
    // chối UShort4→signed int. TGLMT_VIn khai uintN (cùng dấu với format) + convert
    // intN ở entry; fill-zero dùng format UINT.
    bool forceUnsignedAttr = false;
    // P6g image: `layout(rgba8[, binding=N]) uniform [readonly|writeonly] image2D img;`
    // → texture2d<T, access::RW> (imageLoad/Store → .read/.write). access: 'R' read,
    // 'W' write, 'B' read_write (mặc định). binding: layout binding, -1 = glUniform1i.
    bool isImage = false;
    char imageAccess = 'B';
    int imageBinding = -1;
    // P9 atomic counter: `layout(binding=N, offset=M) uniform atomic_uint ac;`
    // → device atomic_uint* (atomicCounterIncrement/Decrement/Get → MSL atomics).
    bool isAtomicCounter = false;
    int atomicBinding = -1;
    int atomicOffset = 0;
    // D-014 raw SPIRV-Cross ABI: MSL argument slot do SPIRV-Cross cấp. -1 = ABI
    // packed cũ (converter legacy). Với sampler, mslTextureSlot và mslSamplerSlot
    // tách nhau (Metal có bảng texture và sampler riêng); samplerSlot giữ nghĩa cũ.
    int mslBufferSlot = -1;
    int mslTextureSlot = -1;
    int mslSamplerSlot = -1;
    size_t mslSize = 0;    // sizeof phần tử trong buffer arg (layout MSL)
    size_t mslStride = 0;  // stride mảng (0 = không mảng)
    bool isSeparateSampler = false; // `uniform sampler s;` (tách khỏi texture)
};
// Uniform block (UBO read-only): `layout(std140[, binding=N]) uniform Block { ... }`.
struct GLSLBlock {
    std::string name;
    std::vector<GLSLVar> members;
    size_t bufferSize = 0;
    int binding = -1; // layout(binding=N): -1 = không khai báo (mặc định 0)
    // P6f SSBO: block `buffer B { ... };` → device (read-write), khác UBO (constant).
    // member có mảng không kích thước (float v[]) → arraySize = -1 (MSL: device T*).
    bool isStorage = false;
    // D-014 raw: MSL buffer slot do SPIRV-Cross cấp (-1 = legacy converter).
    int mslBufferSlot = -1;
};
// Location tạm cho varying/attribute thiếu layout: LinkProgram viết lại số thật.
constexpr int kTempLocBase = 900;

struct GLSLConvertResult {
    bool ok = false;
    std::string log;
    std::string msl;                 // 1 stage (gọi riêng cho vs/fs)
    std::string entryPoint = "TGLMT_vs"; // hoặc TGLMT_fs
    std::vector<GLSLVar> inputs;     // attributes (vs) / varyings-in (fs)
    std::vector<GLSLVar> outputs;    // varyings-out (vs) / color-out (fs)
    std::vector<GLSLVar> uniforms;   // cả sampler2D (isSampler=true)
    std::vector<GLSLVar> samplers;   // tách riêng cho tiện bind
    std::vector<GLSLVar> images;     // P6g: image vars (thứ tự khai báo = texture slot)
    std::vector<GLSLVar> atomicCounters; // P9: atomic_uint vars (buffer slot)
    std::vector<GLSLBlock> blocks;   // UBO blocks (read-only)
    size_t uniformBufferSize = 0;    // sizeof(TGLMTUniforms), đã align
    bool usesPointSize = false;
    // Metal chỉ có 1 clip_distance; TGLMT hỗ trợ gl_ClipDistance[0].
    bool usesClipDistance = false;
    bool usesClipDistanceIn = false;
    bool usesPointCoord = false;
    bool usesFragCoord = false;
    bool usesFrontFacing = false;
    // screenquad vanilla không attribute, dựng đỉnh từ gl_VertexID/gl_InstanceID.
    bool usesVertexID = false;
    bool usesInstanceID = false;
    bool isVertex = true;
    // Converter phát fragment output dạng STRUCT (có [[color(N)]]) thay vì
    // trả float4 trần. Linker dùng cờ này để biết index color nào trong MSL
    // cần viết lại theo location/index GL cuối cùng.
    bool fragStructOutputs = false;
    // P6f: compute shader (stage 0x91B9). localSize = workgroup size đọc từ
    // `layout(local_size_x/y/z) in;` — backend cần để dispatch threadsPerThreadgroup.
    bool isCompute = false;
    int localSize[3] = {1, 1, 1};
    // P-Tess: tessellation control (0x8E88) / evaluation (0x8E87, T2).
    // TCS → MSL kernel (MoltenVK/SPIRV-Cross pattern): thread = (invocation, patch).
    bool isTessControl = false;
    bool isTessEval = false;
    // P-Tess T2: domain của TES — 3=triangles, 4=quads, 2=isolines (0 = chưa khai báo).
    int tessPatchType = 0;
    // TES spacing: 0=equal_spacing, 1=fractional_even, 2=fractional_odd.
    int tessSpacing = 0;
    // TES vertex order: 0=ccw (mặc định), 1=cw. Metal đổi front-facing winding.
    int tessVertexOrder = 0;
    // layout(vertices=N) out (TCS bắt buộc): số invocation/patch, stride cho
    // buffer per-vertex. T4 dispatch grid=(N, numPatches,1), threadgroup=(N,1,1).
    int tessVertices = 0;
    // D-014 raw tess ABI: stride struct per-vertex/per-patch do SPIRV-Cross sinh
    // (`spvOut` buffer 28, `spvPatchOut` 27, `spvIn` 22, `spvPatchIn` 20).
    size_t tessOutStride = 0;
    size_t tessPatchOutStride = 0;
    size_t tessInStride = 0;
    size_t tessPatchInStride = 0;
    bool tessHasPatchOut = false;
    bool tessHasPatchIn = false;
    // Raw TCS đọc input per-vertex (spvIn buffer 22) — cần VS capture.
    bool tessReadsInput = false;
    struct TessInputField {
        std::string name;
        std::string mslType;
        int arraySize = 0;
    };
    std::vector<TessInputField> tessInputFields;
    // Buffer slot cho tess I/O (T4 bind theo bảng này; tess I/O không có GL binding).
    struct TessIOSlot {
        std::string name;   // tên var GLSL (gl_in.* ghi "gl_Position"/"gl_PointSize")
        int slot = -1;      // [[buffer(slot)]]
        bool isInput = false;
        bool isPatch = false;
        bool isGlIn = false; // từ khối gl_in (vị trí VS stage, T4 điền)
        std::string mslType; // kiểu phần tử (cho T4 tính sizeof)
        int count = 0;       // số phần tử mỗi patch (= tessVertices hoặc size patch array)
    };
    std::vector<TessIOSlot> tessSlots;
    // Factor buffer (MTLTriangleTessellationFactorsHalf, 8B/patch): -1 = không dùng.
    int tessFactorSlot = -1;
    // TES đọc gl_TessLevel*: buffer factor Half (tri 8B / quad 12B mỗi patch).
    int tesFactorSlot = -1;
    // P-Tess T4b: VS prepass (compute) chạy vertex shader thật để sinh gl_in cho
    // TCS. Slot output capture được bake trong MSL; backend cấp buffer theo bảng.
    bool vertexCapture = false;
    struct CaptureSlot {
        std::string name;   // varying hoặc gl_Position/gl_PointSize
        int slot = -1;      // [[buffer(slot)]]
        std::string mslType;
        bool isGlIn = false;
        int arraySize = 0;  // >0: out T name[N] (XFB capture toàn mảng)
    };
    std::vector<CaptureSlot> captureSlots;
    int captureIndexSlot = -1;
    int captureDrawSlot = -1;
    int captureDescSlot = -1;
    // P6f backend: map block → MSL buffer slot. GL bind theo bindingPoint
    // (glBindBufferBase), converter gán slot theo thứ tự khai báo → backend
    // cần bảng này để bind storageBindPoints[binding] → buffer(slot).
    struct BlockSlot { int binding; int slot; bool isStorage; std::string name; };
    std::vector<BlockSlot> blockSlots;
    // P9 atomic: (tên, binding, offset, slot) — backend bind atomicBindPoints[binding]→buffer(slot+offset).
    struct AtomicSlot { std::string name; int binding; int offset; int slot; };
    std::vector<AtomicSlot> atomicSlots;
    // D-014 raw SPIRV-Cross ABI: true = MSL do SPIRV-Cross sinh trực tiếp; slot
    // nằm trong GLSLVar/GLSLBlock (mslBufferSlot/mslTextureSlot/mslSamplerSlot),
    // engine bind theo slot đó thay vì ABI packed TGLMTUniforms cũ.
    bool rawABI = false;
    // SPIR-V gốc (giữ để re-emit MSL tại glLinkProgram với location cuối).
    std::vector<uint32_t> spirv;
    // SPIRV-Cross internal entry params (buffer 17..30 theo mặc định của
    // CompilerMSL::Options trong spirv_msl.hpp). Adapter whitelist các param
    // này (giữ nguyên trong entry signature, không xếp vào plain uniform) và
    // ghi nhận slot ở đây để draw path bind. needsSwizzle/needsViewMask/
    // needsDynamicOffsets: draw path chưa bind được ⇒ adapter compile FAIL
    // với err rõ ràng thay vì phát MSL sai slot.
    bool needsDrawIndex = false;
    int drawIndexBufferSlot = -1;
    bool needsBufferSizes = false;
    int bufferSizeBufferSlot = -1;
    bool needsSwizzle = false;
    int swizzleBufferSlot = -1;
    bool needsViewMask = false;
    int viewMaskBufferSlot = -1;
    bool needsDynamicOffsets = false;
    int dynamicOffsetsBufferSlot = -1;
    std::vector<int> internalBufferSlots;
    // glSpecializeShader: (constant_id, value) đã áp qua SPIRV-Cross lúc
    // compile — giữ lại để ReemitMSLFromSpirv áp lại lúc link (re-emit).
    std::vector<std::pair<uint32_t, uint32_t>> specializationValues;
};

// Convert 1 shader stage. stage = 0x8B31 (VERTEX), 0x8B30 (FRAGMENT),
// 0x91B9 (COMPUTE), 0x8E88 (TESS_CONTROL), 0x8E87 (TESS_EVAL — T2 triangles).
// tessDomainHint: 0 = tự suy (TCS N>=4 → quads), 3/4 = domain TES đã biết.
// Link dùng hint để TCS chọn đúng factor struct khi triangle domain có N>3.
GLSLConvertResult ConvertGLSLtoMSL(const std::string& glsl, uint32_t stage,
                                   bool vertexCapture = false, int tessDomainHint = 0);

} // namespace tglmt
