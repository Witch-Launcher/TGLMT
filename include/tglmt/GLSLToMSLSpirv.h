#pragma once
// GLSLToMSLSpirv — đường dịch GLSL → MSL dùng glslang + SPIRV-Cross (D-013).
//
// Chỉ dùng cho VERTEX/FRAGMENT (phần còn lại giữ converter cũ làm fallback).
// Kết quả vẫn tuân theo hợp đồng `GLSLConvertResult` + layout MSL cũ mà
// link/draw path đang dùng:
//   • entry `TGLMT_vs` / `TGLMT_fs`;
//   • plain uniform gộp `constant TGLMTUniforms& tglmt_u [[buffer(16)]]`;
//   • attribute `[[attribute(N)]]`, varying `[[user(locnN)]]`;
//   • UBO/SSBO ở buffer 17+k; sampler `[[texture(k)]]`/`[[sampler(k)]]`.
//
// Trả false khi glslang/SPIRV-Cross không xử lý được hoặc gặp dạng ngoài
// subset (khi đó caller fallback converter cũ). Không bao giờ trả MSL rỗng.
#include <cstdint>
#include <string>
#include <vector>

#include "tglmt/GLSLConverter.h"

namespace tglmt {

// true nếu build có glslang + SPIRV-Cross.
bool GLSLSpirvPathAvailable();

// Dịch 1 stage. `out` chỉ bị ghi khi trả true.
bool ConvertGLSLtoMSLSpirv(const std::string& glsl, uint32_t stage,
                           GLSLConvertResult* out, std::string* error);

// D-014: re-emit MSL từ SPIR-V đã lưu, dùng location cuối do glLinkProgram
// quyết định (attribute/varying/fragData). Không chạy lại glslang; slot tài
// nguyên (UBO/SSBO/sampler/texture/atomic) giữ nguyên như lần compile.
// `finalLocs` là reflection của stage với `inputs`/`outputs` đã cập nhật
// location/index. Dùng cho raw path; legacy vẫn RewriteLocns trên MSL text.
bool ReemitMSLFromSpirv(const std::string& glsl, const std::vector<uint32_t>& spirv,
                        uint32_t stage, const GLSLConvertResult& finalLocs,
                        GLSLConvertResult* out, std::string* error);

} // namespace tglmt
