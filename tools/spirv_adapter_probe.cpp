// Probe GLSL→MSL qua adapter SPIR-V: in kết quả + reflection tối thiểu.
// Dùng để kiểm tra MSL bằng `xcrun metal` (không cần GPU).
#include "tglmt/GLSLToMSLSpirv.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s <vertex|fragment> <file.glsl>\n", argv[0]);
        return 2;
    }
    uint32_t stage = strcmp(argv[1], "vertex") == 0 ? 0x8B31u : 0x8B30u;
    std::ifstream in(argv[2]);
    std::ostringstream ss;
    ss << in.rdbuf();
    tglmt::GLSLConvertResult r;
    std::string err;
    bool ok = tglmt::ConvertGLSLtoMSLSpirv(ss.str(), stage, &r, &err);
    if (!ok) {
        fprintf(stderr, "FAIL: %s\n", err.c_str());
        return 1;
    }
    printf("// ok entry=%s uniformBytes=%zu fragStruct=%d\n", r.entryPoint.c_str(),
           r.uniformBufferSize, (int)r.fragStructOutputs);
    printf("// inputs=%zu outputs=%zu uniforms=%zu samplers=%zu blocks=%zu\n",
           r.inputs.size(), r.outputs.size(), r.uniforms.size(), r.samplers.size(),
           r.blocks.size());
    for (auto& u : r.uniforms)
        if (!u.isSampler)
            printf("// U %s %s off=%zu size=%zu array=%d bool=%d\n", u.name.c_str(),
                   u.glslType.c_str(), u.uniformOffset, u.uniformSize, u.arraySize, 0);
    for (auto& s : r.samplers)
        printf("// S %s %s slot=%d\n", s.name.c_str(), s.glslType.c_str(), s.samplerSlot);
    printf("%s", r.msl.c_str());
    return 0;
}
