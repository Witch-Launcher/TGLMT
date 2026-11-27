// tools/spirv_msl_probe.cpp — chẩn đoán: GLSL → glslang → SPIR-V → SPIRV-Cross MSL.
// In MSL + reflection để đối chiếu hợp đồng layout với draw path.
// Không phải CTest gate; chạy tay: ./spirv_msl_probe <file.glsl> [vertex|fragment]
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <SPIRV/GlslangToSpv.h>
#include <spirv_msl.hpp>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static std::string ReadAll(const char* p) {
    std::ifstream f(p);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: %s <file> [vertex|fragment]\n", argv[0]); return 2; }
    std::string src = ReadAll(argv[1]);
    bool vert = true;
    if (argc >= 3 && std::string(argv[2]) == "fragment") vert = false;

    glslang::InitializeProcess();
    EShLanguage lang = vert ? EShLangVertex : EShLangFragment;
    glslang::TShader shader(lang);
    const char* s[1] = {src.c_str()};
    int len[1] = {(int)src.size()};
    shader.setStringsWithLengths(s, len, 1);
    shader.setEnvInput(glslang::EShSourceGlsl, lang, glslang::EShClientOpenGL, 330);
    shader.setEnvClient(glslang::EShClientOpenGL, glslang::EShTargetOpenGL_450);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);
    shader.setSourceEntryPoint("main");
    shader.setEntryPoint("main");
    shader.setAutoMapBindings(true);
    shader.setAutoMapLocations(true);
    if (!shader.parse(GetDefaultResources(), 330, false, EShMsgDefault)) {
        std::fprintf(stderr, "PARSE FAIL:\n%s\n", shader.getInfoLog());
        return 1;
    }
    glslang::TProgram program;
    program.addShader(&shader);
    if (!program.link(EShMsgDefault)) {
        std::fprintf(stderr, "LINK FAIL:\n%s\n", program.getInfoLog());
        return 1;
    }
    program.mapIO();
    std::vector<uint32_t> spirv;
    glslang::SpvOptions opt;
    opt.disableOptimizer = true;
    glslang::GlslangToSpv(*program.getIntermediate(lang), spirv, &opt);

    spirv_cross::CompilerMSL msl(spirv);
    auto mopts = msl.get_msl_options();
    mopts.set_msl_version(2, 0);
    msl.set_msl_options(mopts);

    auto res = msl.get_shader_resources();
    std::fprintf(stderr, "=== reflection ===\n");
    auto dump = [&](const char* kind, const spirv_cross::SmallVector<spirv_cross::Resource>& list) {
        for (auto& r : list) {
            std::string n = msl.get_name(r.id);
            if (n.empty()) n = msl.get_fallback_name(r.id);
            std::fprintf(stderr, "  %-14s %-24s loc=%d bind=%d set=%d\n", kind, n.c_str(),
                         msl.has_decoration(r.id, spv::DecorationLocation) ? (int)msl.get_decoration(r.id, spv::DecorationLocation) : -1,
                         msl.has_decoration(r.id, spv::DecorationBinding) ? (int)msl.get_decoration(r.id, spv::DecorationBinding) : -1,
                         msl.has_decoration(r.id, spv::DecorationDescriptorSet) ? (int)msl.get_decoration(r.id, spv::DecorationDescriptorSet) : -1);
        }
    };
    dump("stage_input", res.stage_inputs);
    dump("stage_output", res.stage_outputs);
    dump("uniform_buf", res.uniform_buffers);
    dump("sampled_img", res.sampled_images);
    dump("separate_img", res.separate_images);

    std::printf("%s\n", msl.compile().c_str());
    glslang::FinalizeProcess();
    return 0;
}
