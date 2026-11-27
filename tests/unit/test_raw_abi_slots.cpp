// test_raw_abi_slots.cpp — D-014: reflection raw slot phải khớp slot engine
// dùng lúc draw/dispatch. Nếu lệch, MSL bind sai buffer/texture mà không có
// lỗi link ⇒ test này chặn hồi quy âm thầm.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include <cstdio>
#include <string>

using namespace tglmt;
using namespace tglmt::gl;

static int gFails = 0;
static void Check(bool ok, const char* msg) {
    if (!ok) { printf("FAIL: %s\n", msg); ++gFails; }
}

static const char* kVS =
    "#version 460 core\n"
    "layout(location=0) in vec2 p;\n"
    "uniform vec4 vsTint;\n"
    "void main(){ gl_Position = vec4(p, 0.0, 1.0) + vsTint * 0.0; }\n";

static const char* kFS =
    "#version 460 core\n"
    "out vec4 c;\n"
    "uniform vec4 tint;\n"
    "uniform sampler2D tex;\n"
    "layout(rgba32f, binding=0) uniform image2D img;\n"
    "layout(std430, binding=0) buffer B { float v[]; };\n"
    "layout(binding=0, offset=0) uniform atomic_uint ac;\n"
    "void main(){\n"
    "  uint n = atomicCounterIncrement(ac);\n"
    "  vec4 t = texture(tex, vec2(0.5));\n"
    "  vec4 i = imageLoad(img, ivec2(0));\n"
    "  c = tint * t + i + vec4(v[0] + float(n));\n"
    "}\n";

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &kVS, nullptr);
    glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &kFS, nullptr);
    glCompileShader(fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        printf("link failed: %s\n", ctx.programs[p].infoLog.c_str());
        printf("VS: %s\nFS: %s\n", ctx.shaders[vs].infoLog.c_str(),
               ctx.shaders[fs].infoLog.c_str());
        return 1;
    }

    auto& vsC = ctx.shaders[vs].conv;
    auto& fsC = ctx.shaders[fs].conv;
    auto& pr = ctx.programs[p];

    Check(vsC.rawABI && fsC.rawABI, "rawABI=true cho VS/FS");
    Check(!vsC.spirv.empty() && !fsC.spirv.empty(), "SPIR-V được lưu để re-emit");

    // Plain uniform: slot 16, layout do reflection quyết định.
    for (auto& u : fsC.uniforms) {
        if (u.name == "tint") {
            Check(u.mslBufferSlot == 16, "plain uniform slot 16");
            Check(u.mslSize == u.uniformSize, "plain uniform mslSize khớp");
        }
    }
    // Sampler: texture/sampler slot 0.
    for (auto& s : fsC.samplers) {
        if (s.name == "tex") {
            Check(s.mslTextureSlot == 0, "sampler texture slot 0");
            Check(s.mslSamplerSlot == 0, "sampler sampler slot 0");
        }
    }
    // SSBO: slot raw >= 17, engine copy đúng.
    Check(!fsC.blocks.empty(), "SSBO block được reflection");
    int blockSlot = -1;
    for (auto& b : fsC.blocks)
        if (b.name == "B") blockSlot = b.mslBufferSlot;
    Check(blockSlot >= 17, "SSBO slot >= 17");
    Check(pr.fsShaderBlocks.size() == fsC.blocks.size(), "engine copy đủ block");
    if (!pr.fsShaderBlocks.empty())
        Check(pr.fsShaderBlocks[0].slot == blockSlot, "engine block slot khớp raw");

    // Image tách: texture slot sau sampled image (1), engine copy đúng.
    Check(fsC.images.size() == 1, "image được reflection");
    if (fsC.images.size() == 1) {
        Check(fsC.images[0].mslTextureSlot == 1, "image texture slot = samplerCount");
        Check(!pr.fsImages.empty() && pr.fsImages[0].slot == 1,
              "engine image slot khớp raw");
    }

    // Atomic: buffer slot sau block, engine copy đúng.
    Check(fsC.atomicCounters.size() == 1, "atomic counter được reflection");
    Check(fsC.atomicSlots.size() == 1, "atomic slot được reflection");
    if (fsC.atomicSlots.size() == 1) {
        Check(fsC.atomicCounters[0].mslBufferSlot == blockSlot + 1,
              "atomic buffer slot sau block");
        Check(fsC.atomicSlots[0].slot == blockSlot + 1,
              "atomic slot khớp mslBufferSlot");
        Check(!pr.fsAtomics.empty() && pr.fsAtomics[0].slot == blockSlot + 1,
              "engine atomic slot khớp raw");
    }

    // MSL bind đúng: sampler/image/atomic/buffer.
    Check(fsC.msl.find("[[buffer(16)]]") != std::string::npos, "MSL có buffer(16)");
    Check(fsC.msl.find("[[buffer(" + std::to_string(blockSlot) + ")]]") !=
              std::string::npos,
          "MSL SSBO đúng slot raw");
    Check(fsC.msl.find("[[texture(0)]]") != std::string::npos, "MSL sampler texture(0)");
    Check(fsC.msl.find("[[texture(1)]]") != std::string::npos, "MSL image texture(1)");

    if (gFails == 0) { printf("test_raw_abi_slots: OK\n"); return 0; }
    printf("test_raw_abi_slots FAIL: %d\n", gFails);
    return 1;
}
