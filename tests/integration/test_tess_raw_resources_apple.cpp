// test_tess_raw_resources_apple.cpp — D-014 Phase 3: raw TCS/TES + per-stage
// plain uniform. TCS và TES có TGLMTUniforms riêng (buffer 16) do link/draw
// điền; pixel đỏ chứng minh uniform TCS/TES đến đúng stage.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include <cstdio>
#include <cstring>

static const char* kVS =
    "#version 460 core\n"
    "void main() { gl_Position = vec4(0.0); }\n";
static const char* kTCS =
    "#version 460 core\n"
    "layout(vertices = 3) out;\n"
    "out vec2 vPos[];\n"
    "patch out vec4 pColor;\n"
    "uniform vec4 uPatchColor;\n"
    "uniform sampler2D uTex;\n"
    "layout(std140, binding = 0) uniform U { vec4 uBlockColor; };\n"
    "layout(std430, binding = 1) buffer S { vec4 uSsboColor; };\n"
    "layout(binding = 0, offset = 0) uniform atomic_uint uCounter;\n"
    "layout(rgba8, binding = 0) uniform readonly image2D uImg;\n"
    "void main() {\n"
    "  vec2 c[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));\n"
    "  vPos[gl_InvocationID] = c[gl_InvocationID];\n"
    "  pColor = uPatchColor * uBlockColor * uSsboColor * texture(uTex, vec2(0.5)) * imageLoad(uImg, ivec2(0));\n"
    "  uint cnt = atomicCounterIncrement(uCounter);\n"
    "  if (cnt > 1000000u) pColor = vec4(0.0, 1.0, 0.0, 1.0);\n"
    "  gl_TessLevelOuter[0] = 1.0; gl_TessLevelOuter[1] = 1.0; gl_TessLevelOuter[2] = 1.0;\n"
    "  gl_TessLevelInner[0] = 1.0;\n"
    "}\n";
static const char* kTES =
    "#version 460 core\n"
    "layout(triangles) in;\n"
    "in vec2 vPos[];\n"
    "patch in vec4 pColor;\n"
    "uniform vec4 uTint;\n"
    "uniform sampler2D uTex;\n"
    "layout(std140, binding = 0) uniform U2 { vec4 uTint2; };\n"
    "layout(rgba8, binding = 0) uniform readonly image2D uImg;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "  vec2 p = vPos[0] * gl_TessCoord.x + vPos[1] * gl_TessCoord.y + vPos[2] * gl_TessCoord.z;\n"
    "  vColor = pColor * uTint * uTint2 * texture(uTex, vec2(0.5)) * imageLoad(uImg, ivec2(0));\n"
    "  gl_Position = vec4(p, 0.0, 1.0);\n"
    "}\n";
static const char* kFS =
    "#version 460 core\n"
    "in vec4 vColor;\n"
    "layout(location = 0) out vec4 fragColor;\n"
    "void main() { fragColor = vColor; }\n";

static tglmt::GLuint Compile(tglmt::GLenum type, const char* src, const char* nm) {
    using namespace tglmt::gl;
    tglmt::GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    tglmt::GLint ok = 0;
    glGetShaderiv(s, 0x8B81, &ok);
    if (!ok) {
        char log[4096] = {};
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        printf("FAIL %s compile: %s\n", nm, log);
        return 0;
    }
    return s;
}

int main() {
    tglmt::Context ctx("apple");
    tglmt::Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) { printf("test_tess_raw_resources_apple SKIP: no MTL device\n"); return 77; }
    using namespace tglmt::gl;
    auto target = ctx.device->makeRenderTarget(64, 64, tglmt::metal::PixelFormat::RGBA8Unorm);
    if (!target) { printf("FAIL target\n"); return 1; }
    ctx.device->setDefaultRenderTarget(target);

    tglmt::GLuint vs = Compile(0x8B31, kVS, "vs");
    tglmt::GLuint tc = Compile(0x8E88, kTCS, "tcs");
    tglmt::GLuint te = Compile(0x8E87, kTES, "tes");
    tglmt::GLuint fs = Compile(0x8B30, kFS, "fs");
    if (!vs || !tc || !te || !fs) return 1;
    auto& tcc = ctx.shaders[tc].conv;
    auto& tec = ctx.shaders[te].conv;
    if (!tcc.rawABI || !tcc.isTessControl || !tec.rawABI || !tec.isTessEval) {
        printf("FAIL tess không raw (tcs raw=%d tes raw=%d)\n",
               (int)tcc.rawABI, (int)tec.rawABI);
        return 1;
    }
    tglmt::GLuint p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, tc); glAttachShader(p, te); glAttachShader(p, fs);
    glLinkProgram(p);
    tglmt::GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char log[4096] = {};
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        printf("FAIL link: %s\n", log);
        return 1;
    }
    auto& pr = ctx.programs[p];
    if (!pr.rawTess) { printf("FAIL link rawTess=false\n"); return 1; }
    glUseProgram(p);
    tglmt::GLint locPatch = glGetUniformLocation(p, "uPatchColor");
    tglmt::GLint locTint = glGetUniformLocation(p, "uTint");
    if (locPatch < 0 || locTint < 0) {
        printf("FAIL uniform location patch=%d tint=%d\n", locPatch, locTint);
        return 1;
    }
    glUniform4f(locPatch, 1.0f, 0.0f, 0.0f, 1.0f);
    glUniform4f(locTint, 1.0f, 1.0f, 1.0f, 1.0f);
    static const unsigned char kWhite[4] = {255, 255, 255, 255};
    tglmt::GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexImage2D(0x0DE1, 0, 0x1908, 1, 1, 0, 0x1908, 0x1401, kWhite);
    glTexParameteri(0x0DE1, 0x2801, 0x2600);
    glTexParameteri(0x0DE1, 0x2800, 0x2600);
    glActiveTexture(0x84C0);
    glBindTexture(0x0DE1, tex);
    static const float kBlock[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    tglmt::GLuint ubo = 0;
    glGenBuffers(1, &ubo);
    glBindBuffer(0x8A11, ubo);
    glBufferData(0x8A11, sizeof(kBlock), kBlock, 0x88E4);
    glBindBufferBase(0x8A11, 0, ubo);
    static const float kSsbo[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    tglmt::GLuint ssbo = 0;
    glGenBuffers(1, &ssbo);
    glBindBuffer(0x90D2, ssbo);
    glBufferData(0x90D2, sizeof(kSsbo), kSsbo, 0x88E4);
    glBindBufferBase(0x90D2, 1, ssbo);
    static const unsigned int kCounter[1] = {0};
    tglmt::GLuint atomic = 0;
    glGenBuffers(1, &atomic);
    glBindBuffer(0x92C0, atomic);
    glBufferData(0x92C0, sizeof(kCounter), kCounter, 0x88E4);
    glBindBufferBase(0x92C0, 0, atomic);
    glBindImageTexture(0, tex, 0, 0, 0, 0x88B8, 0x8058);
    glViewport(0, 0, 64, 64);
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    glClear(0x00004000);
    glDrawArrays(0x000E /*GL_PATCHES*/, 0, 3);
    if (glGetError() != 0) { printf("FAIL gl error\n"); return 1; }
    unsigned char px[64 * 64 * 4];
    memset(px, 0, sizeof(px));
    glReadPixels(0, 0, 64, 64, 0x1908, 0x1401, px);
    unsigned char* mid = px + (32 * 64 + 32) * 4;
    printf("mid=(%u,%u,%u,%u)\n", mid[0], mid[1], mid[2], mid[3]);
    if (!(mid[0] > 200 && mid[1] < 50 && mid[2] < 50)) {
        printf("FAIL center pixel not red (uniform TCS/TES sai)\n");
        return 1;
    }
    printf("test_tess_raw_resources_apple PASS (raw TCS/TES plain uniform + sampler + UBO + SSBO + atomic + image)\n");
    return 0;
}
