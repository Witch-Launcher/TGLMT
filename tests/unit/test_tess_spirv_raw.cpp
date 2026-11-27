// test_tess_spirv_raw.cpp — D-014 Phase 3: TCS/TES qua glslang + SPIRV-Cross.
// Kiểm tra MSL/reflection/link raw mà không cần GPU: TCS = compute kernel
// (multi_patch_workgroup), TES = post-tess vertex đọc buffer TCS.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace tglmt;
using namespace tglmt::gl;

static int gFails = 0;
static void Check(bool ok, const char* msg) {
    if (!ok) { printf("FAIL: %s\n", msg); ++gFails; }
}

static const char* kVS =
    "#version 460 core\n"
    "void main() { gl_Position = vec4(0.0); }\n";
static const char* kTCS =
    "#version 460 core\n"
    "layout(vertices = 3) out;\n"
    "out vec2 vPos[];\n"
    "patch out vec4 pColor;\n"
    "void main() {\n"
    "  vec2 c[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));\n"
    "  vPos[gl_InvocationID] = c[gl_InvocationID];\n"
    "  pColor = vec4(1.0, 0.0, 0.0, 1.0);\n"
    "  gl_TessLevelOuter[0] = 1.0; gl_TessLevelOuter[1] = 1.0; gl_TessLevelOuter[2] = 1.0;\n"
    "  gl_TessLevelInner[0] = 1.0;\n"
    "}\n";
static const char* kTES =
    "#version 460 core\n"
    "layout(triangles) in;\n"
    "in vec2 vPos[];\n"
    "patch in vec4 pColor;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "  vec2 p = vPos[0] * gl_TessCoord.x + vPos[1] * gl_TessCoord.y + vPos[2] * gl_TessCoord.z;\n"
    "  vColor = pColor;\n"
    "  gl_Position = vec4(p, 0.0, 1.0);\n"
    "}\n";
static const char* kFS =
    "#version 460 core\n"
    "in vec4 vColor;\n"
    "layout(location = 0) out vec4 fragColor;\n"
    "void main() { fragColor = vColor; }\n";

static GLuint Compile(GLenum type, const char* src, const char* nm) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        printf("FAIL %s compile: %s\n", nm, log);
        return 0;
    }
    return s;
}

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    GLuint vs = Compile(GL_VERTEX_SHADER, kVS, "vs");
    GLuint tc = Compile(GL_TESS_CONTROL_SHADER, kTCS, "tcs");
    GLuint te = Compile(GL_TESS_EVALUATION_SHADER, kTES, "tes");
    GLuint fs = Compile(GL_FRAGMENT_SHADER, kFS, "fs");
    if (!vs || !tc || !te || !fs) return 1;

    auto& tcC = ctx.shaders[tc].conv;
    auto& teC = ctx.shaders[te].conv;
    Check(tcC.rawABI && tcC.isTessControl, "TCS rawABI/isTessControl");
    Check(teC.rawABI && teC.isTessEval, "TES rawABI/isTessEval");
    Check(tcC.msl.find("TGLMT_tcs") != std::string::npos, "TCS entry TGLMT_tcs");
    Check(teC.msl.find("TGLMT_tes") != std::string::npos, "TES entry TGLMT_tes");
    Check(tcC.msl.find("spvOut [[buffer(28)]]") != std::string::npos,
          "TCS spvOut buffer 28");
    Check(tcC.msl.find("spvTessLevel [[buffer(26)]]") != std::string::npos,
          "TCS factor buffer 26");
    Check(tcC.msl.find("spvIndirectParams [[buffer(29)]]") != std::string::npos,
          "TCS indirect buffer 29");
    Check(tcC.msl.find("[[stage_in]]") == std::string::npos,
          "TCS không stage_in (multi_patch_workgroup)");
    Check(tcC.tessVertices == 3, "TCS tessVertices=3");
    Check(tcC.tessOutStride == 8, "TCS per-vertex stride=8 (vec2)");
    Check(tcC.tessPatchOutStride == 16, "TCS patch stride=16 (vec4)");
    Check(tcC.tessHasPatchOut, "TCS có patch output");
    Check(teC.tessPatchType == 3, "TES domain triangles");
    Check(teC.tessInStride == 8, "TES per-vertex stride=8");
    Check(teC.tessPatchInStride == 16, "TES patch stride=16");
    Check(teC.tessHasPatchIn, "TES có patch input");
    Check(teC.msl.find("spvIn [[buffer(22)]]") != std::string::npos,
          "TES spvIn buffer 22");
    Check(teC.msl.find("spvPatchIn [[buffer(20)]]") != std::string::npos,
          "TES spvPatchIn buffer 20");
    Check(teC.msl.find("[[stage_in]]") == std::string::npos,
          "TES không stage_in (raw_buffer_tese_input)");

    GLuint p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, tc);
    glAttachShader(p, te); glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        printf("link failed: %s\n", ctx.programs[p].infoLog.c_str());
        return 1;
    }
    auto& pr = ctx.programs[p];
    Check(pr.rawTess, "link rawTess=true");
    Check(pr.tessControlPoints == 3, "link control points=3");
    Check(pr.tessPatchType == 3, "link patch type=triangles");
    Check(pr.tessFactorSlot == 26, "link TCS factor slot=26");
    Check(pr.rawTessOutStride == 8, "link TCS out stride=8");
    Check(pr.rawTessPatchOutStride == 16, "link patch out stride=16");
    Check(pr.rawTessTesReadsInput, "link TES reads TCS output");
    Check(pr.tessControlMSL.find("MTLTriangleTessellationFactorsHalf") != std::string::npos,
          "link patch factor struct triangle");
    Check(pr.tessEvalMSL.find("spvIn[gl_PrimitiveID * 3]") != std::string::npos,
          "link TES stride thật = 3 control point");

    if (gFails) { printf("test_tess_spirv_raw: %d FAIL\n", gFails); return 1; }
    printf("test_tess_spirv_raw PASS\n");
    return 0;
}
