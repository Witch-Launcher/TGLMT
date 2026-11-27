// test_compute_spirv_raw.cpp — D-014: compute stage qua glslang + SPIRV-Cross.
// Kiểm tra reflection/slot raw khớp MSL: plain uniform buffer 16, SSBO 17,
// atomic 18, sampled image 0, storage image 1; localSize đọc từ SPIR-V.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include <cstdio>
#include <cstring>

static int gFails = 0;
static void Check(bool ok, const char* msg) {
    if (!ok) { printf("FAIL: %s\n", msg); ++gFails; }
}

int main() {
    tglmt::Context ctx("null");
    tglmt::Context::MakeCurrent(&ctx);
    using namespace tglmt;
    using namespace tglmt::gl;

    const char* cs =
        "#version 450\n"
        "layout(local_size_x=8, local_size_y=4, local_size_z=2) in;\n"
        "layout(std430, binding=0) buffer B { float data[]; } b;\n"
        "layout(rgba32f, binding=1) uniform image2D img;\n"
        "layout(binding=0) uniform atomic_uint ac;\n"
        "uniform sampler2D tex;\n"
        "uniform vec4 tint;\n"
        "void main(){\n"
        "  uint i=gl_GlobalInvocationID.x;\n"
        "  b.data[i]=tint.x+texture(tex,vec2(0.5)).x;\n"
        "  imageStore(img,ivec2(i,0),vec4(1));\n"
        "  atomicCounterIncrement(ac);\n"
        "}\n";
    GLuint sh = glCreateShader(0x91B9);
    glShaderSource(sh, 1, &cs, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, 0x8B81, &ok);
    Check(ok == 1, "compute compile raw");
    auto sit = ctx.shaders.find(sh);
    Check(sit != ctx.shaders.end(), "shader object");
    if (sit != ctx.shaders.end()) {
        const auto& c = sit->second.conv;
        Check(c.rawABI, "compute rawABI=true");
        Check(c.isCompute, "compute isCompute=true");
        Check(c.localSize[0] == 8 && c.localSize[1] == 4 && c.localSize[2] == 2,
              "localSize 8x4x2 từ SPIR-V");
        Check(c.msl.find("kernel void TGLMT_cs") != std::string::npos,
              "MSL entry TGLMT_cs");
        Check(c.msl.find("tglmt_u [[buffer(16)]]") != std::string::npos,
              "plain uniform buffer 16");
        Check(c.msl.find("[[buffer(17)]]") != std::string::npos, "SSBO buffer 17");
        Check(c.msl.find("[[buffer(18)]]") != std::string::npos, "atomic buffer 18");
        Check(c.msl.find("[[texture(0)]]") != std::string::npos, "sampled image 0");
        Check(c.msl.find("[[texture(1)]]") != std::string::npos, "storage image 1");
        Check(c.blocks.size() == 1 && c.blocks[0].mslBufferSlot == 17,
              "block reflection slot 17");
        Check(c.images.size() == 1 && c.images[0].mslTextureSlot == 1,
              "image reflection slot 1");
        Check(c.samplers.size() == 1 && c.samplers[0].mslTextureSlot == 0,
              "sampler reflection slot 0");
        Check(c.atomicCounters.size() == 1 && c.atomicCounters[0].mslBufferSlot == 18,
              "atomic reflection slot 18");
        Check(c.uniformBufferSize >= 16, "uniform buffer size >=16");
    }

    GLuint p = glCreateProgram();
    glAttachShader(p, sh);
    glLinkProgram(p);
    glGetProgramiv(p, 0x8B82, &ok);
    Check(ok == 1, "compute link raw");
    auto pit = ctx.programs.find(p);
    Check(pit != ctx.programs.end(), "program object");
    if (pit != ctx.programs.end()) {
        const auto& pr = pit->second;
        Check(!pr.computeMSL.empty(), "computeMSL set");
        Check(pr.computeMSL.find("kernel void TGLMT_cs") != std::string::npos,
              "linked MSL entry TGLMT_cs");
        Check(pr.computeLocalSize[0] == 8 && pr.computeLocalSize[1] == 4 &&
              pr.computeLocalSize[2] == 2, "program localSize 8x4x2");
        Check(pr.computeBlockSlots.size() == 1 && pr.computeBlockSlots[0].slot == 17,
              "program block slot 17");
        Check(pr.computeAtomics.size() == 1 && pr.computeAtomics[0].slot == 18,
              "program atomic slot 18");
        Check(pr.computeImages.size() == 1 && pr.computeImages[0].slot == 1,
              "program image slot 1");
        Check(pr.computeSamplers.size() == 1 && pr.computeSamplers[0] == "tex",
              "program sampler list");
        Check(pr.computeUBSize >= 16, "program computeUBSize >=16");
    }
    Check(glGetUniformLocation(p, "tint") >= 0, "tint location");
    Check(glGetUniformLocation(p, "tex") >= 0, "tex location");
    Check(glGetUniformLocation(p, "b.data") == -1, "block member không phải uniform");

    glDeleteProgram(p);
    glDeleteShader(sh);
    printf("test_compute_spirv_raw: %s (%d fails)\n", gFails ? "FAIL" : "OK", gFails);
    return gFails ? 1 : 0;
}
