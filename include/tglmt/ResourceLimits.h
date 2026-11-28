// tglmt/ResourceLimits.h — preflight Metal argument-table limits cho MSL stage.
//
// Metal (A11/Apple4) có bảng sampler 16 entry và texture 96 entry cho MỖI
// stage. GL không có query riêng cho sampler table; nếu shader vượt limit,
// Metal compiler sẽ từ chối MSL và app chỉ thấy link error khó hiểu. Helper
// này đếm từ reflection trước khi compile MSL để link fail sớm, rõ ràng.
#pragma once

#include "tglmt/GLSLConverter.h"
#include "tglmt/limits.h"
#include <string>

namespace tglmt {

struct StageTableUse {
    int samplers = 0; // số sampler state (không tính samplerBuffer)
    int textures = 0; // số texture binding (sampled + image/buffer)
};

// Đếm theo slot thực tế đã cấp. Dùng max(slot)+1 thay vì size để bắt cả
// trường hợp slot thưa (SPIRV-Cross/legacy cấp slot không liên tục).
inline StageTableUse CountStageTableUse(const GLSLConvertResult& conv) {
    int maxSampler = -1;
    int maxTexture = -1;
    for (size_t k = 0; k < conv.samplers.size(); ++k) {
        const GLSLVar& s = conv.samplers[k];
        const int tex = s.mslTextureSlot >= 0 ? s.mslTextureSlot : (int)k;
        if (tex > maxTexture) maxTexture = tex;
        // samplerBuffer chỉ dùng texture table, không có sampler state.
        if (!s.isBuffer && s.samplerSlot >= 0 && s.samplerSlot > maxSampler)
            maxSampler = s.samplerSlot;
    }
    for (size_t k = 0; k < conv.images.size(); ++k) {
        const GLSLVar& im = conv.images[k];
        const int tex = im.mslTextureSlot >= 0
                            ? im.mslTextureSlot
                            : (int)conv.samplers.size() + (int)k;
        if (tex > maxTexture) maxTexture = tex;
    }
    return {maxSampler + 1, maxTexture + 1};
}

// Trả false + err nếu vượt bảng Metal. Tách khỏi CountStageTableUse để test
// được cả nhánh texture mà không cần tạo shader 97 image.
inline bool ValidateStageTableUse(const StageTableUse& use, const char* stage,
                                  std::string* err) {
    if (use.samplers > kMetalMaxSamplersPerStage) {
        if (err)
            *err = std::string("error: ") + stage + " dùng " +
                   std::to_string(use.samplers) + " sampler, vượt Metal sampler "
                   "argument table (" + std::to_string(kMetalMaxSamplersPerStage) +
                   ") — HARDWARE_LIMITED";
        return false;
    }
    if (use.textures > kMetalMaxTexturesPerStage) {
        if (err)
            *err = std::string("error: ") + stage + " dùng " +
                   std::to_string(use.textures) + " texture, vượt Metal texture "
                   "argument table (" + std::to_string(kMetalMaxTexturesPerStage) +
                   ") — HARDWARE_LIMITED";
        return false;
    }
    return true;
}

}  // namespace tglmt
