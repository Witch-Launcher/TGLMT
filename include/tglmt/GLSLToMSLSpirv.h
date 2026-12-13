#pragma once
// GLSLToMSLSpirv — đường dịch GLSL -> MSL dùng glslang + SPIRV-Cross
// (D-013/D-014). Hỗ trợ VERTEX / FRAGMENT / COMPUTE / TESS_CONTROL /
// TESS_EVAL; GS không qua đường này (emulation ở module khác, xem D-008).
// Kết quả tuân theo hợp đồng `GLSLConvertResult` + layout MSL mà link/draw
// path đang dùng:
//   • entry `TGLMT_vs` / `TGLMT_fs` / `TGLMT_cs` / `TGLMT_tcs` / `TGLMT_tes`;
//   • plain uniform gộp `constant TGLMTUniforms& tglmt_u [[buffer(16)]]`;
//   • attribute `[[attribute(N)]]`, varying `[[user(locnN)]]`;
//   • UBO/SSBO/atomic ở buffer 17+ (tránh buffer nội bộ 17..30 của
//     SPIRV-Cross khi đã phát — xem GLSLConvertResult.internalBufferSlots);
//     sampler `[[texture(k)]]`/`[[sampler(k)]]`.
//
// Routing nằm ở `gl_shader.cpp` (dùng `DetectGlslSourceEnv`): chỉ shader
// core >=330 không dùng `subroutine` mới vào đường SPIRV này, và lỗi ở đây
// là lỗi cứng (COMPILE_STATUS=false + infoLog) — không fallback handmade.
// Trả false khi glslang/SPIRV-Cross không xử lý được hoặc gặp dạng ngoài
// subset; không bao giờ trả MSL rỗng khi trả true.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "tglmt/GLSLConverter.h"

namespace tglmt {

// Kết quả parse `#version` + profile + `subroutine` từ GLSL source (đã strip
// comment/string). Dùng chung cho routing ở gl_shader.cpp.
struct GlslSourceEnv {
    int version = 0;              // số #version (vd 460); 0 = không có dòng #version
    bool hasVersion = false;
    bool isCore = false;          // token `core` trên dòng #version
    bool isCompatibility = false; // token `compatibility` trên dòng #version
    bool isES = false;            // token `es` trên dòng #version (GLSL ES — A5 ngoài phạm vi)
    bool hasSubroutine = false;   // token `subroutine` ngoài comment/string
};

// Parse env của GLSL source. Không có #version => version=0/hasVersion=false
// (routing coi như mặc định 110). GLSL >=330 không khai profile = core theo
// mặc định của glslang; chỉ `#version ... compatibility` mới là compat.
GlslSourceEnv DetectGlslSourceEnv(const std::string& src);

// true nếu build có glslang + SPIRV-Cross.
bool GLSLSpirvPathAvailable();

// Dịch 1 stage. `out` chỉ bị ghi khi trả true.
// `specValues` (tuỳ chọn): specialization constants của glSpecializeShader
// dạng (constant_id, value); nullptr/rỗng = không áp. Áp qua
// SPIRV-Cross get_constant() trước compile; constant_id không tồn tại trong
// SPIR-V => trả false.
bool ConvertGLSLtoMSLSpirv(const std::string& glsl, uint32_t stage,
                           GLSLConvertResult* out, std::string* error,
                           const std::vector<std::pair<uint32_t, uint32_t>>* specValues = nullptr);

// D-014: re-emit MSL từ SPIR-V đã lưu, dùng location cuối do glLinkProgram
// quyết định (attribute/varying/fragData). Không chạy lại glslang; slot tài
// nguyên (UBO/SSBO/sampler/texture/atomic) giữ nguyên như lần compile.
// `finalLocs` là reflection của stage với `inputs`/`outputs` đã cập nhật
// location/index (kèm specializationValues nếu compile lần đầu có áp).
// Dùng cho raw path; legacy vẫn RewriteLocns trên MSL text.
bool ReemitMSLFromSpirv(const std::string& glsl, const std::vector<uint32_t>& spirv,
                        uint32_t stage, const GLSLConvertResult& finalLocs,
                        GLSLConvertResult* out, std::string* error);

} // namespace tglmt
