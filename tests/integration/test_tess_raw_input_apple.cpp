// test_tess_raw_input_apple.cpp — D14.7c: raw TCS đọc gl_in từ VS capture.
// VS có attribute + varying; TCS đọc gl_in/vPos/vBias, ghi gl_out + varying;
// TES đọc lại gl_in/TCS varying. Kỳ vọng rawTess=true và tâm đỏ.
// LƯU Ý (fix 2026-12-12): VS capture đọc gl_Position NGUYÊN BẢN theo ngữ
// nghĩa GL (clip space [-1,1], trước khi đổi sang Metal [0,1] ở rasterizer)
// — bản cũ của test dựa vào z đã-convert bị leak vào capture (z=0.0 → 0.5).
// Nay VS đặt z=0.5 sẵn nên cổng `z > 0.2` trong TES vẫn đúng ngữ nghĩa.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include <cstdio>
#include <cstring>

static const char* kVS =
    "#version 460 core\n"
    "layout(location = 0) in vec2 aPos;\n"
    "layout(location = 1) in float aBias;\n"
    "uniform float uBias;\n"
    "out vec2 vPos;\n"
    "out float vBias;\n"
    "void main() {\n"
    "  vPos = aPos;\n"
    "  vBias = aBias + uBias;\n"
    "  gl_Position = vec4(aPos, 0.5, 1.0);\n"
    "}\n";
static const char* kTCS =
    "#version 460 core\n"
    "layout(vertices = 3) out;\n"
    "in vec2 vPos[];\n"
    "out vec2 tcPos[];\n"
    "in float vBias[];\n"
    "out float tcBias[];\n"
    "in gl_PerVertex { vec4 gl_Position; } gl_in[];\n"
    "out gl_PerVertex { vec4 gl_Position; } gl_out[];\n"
    "patch out vec4 pColor;\n"
    "void main() {\n"
    "  tcPos[gl_InvocationID] = vPos[gl_InvocationID];\n"
    "  tcBias[gl_InvocationID] = vBias[gl_InvocationID];\n"
    "  gl_out[gl_InvocationID].gl_Position = gl_in[gl_InvocationID].gl_Position;\n"
    "  if (gl_InvocationID == 0)\n"
    "    pColor = (vBias[0] > 0.5) ? vec4(1.0, 0.0, 0.0, 1.0) : vec4(0.0, 1.0, 0.0, 1.0);\n"
    "  gl_TessLevelOuter[0] = 1.0; gl_TessLevelOuter[1] = 1.0; gl_TessLevelOuter[2] = 1.0;\n"
    "  gl_TessLevelInner[0] = 1.0;\n"
    "}\n";
static const char* kTES =
    "#version 460 core\n"
    "layout(triangles) in;\n"
    "in gl_PerVertex { vec4 gl_Position; } gl_in[];\n"
    "in vec2 tcPos[];\n"
    "in float tcBias[];\n"
    "patch in vec4 pColor;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "  vec3 uv = gl_TessCoord;\n"
    "  vec2 p = tcPos[0] * uv.x + tcPos[1] * uv.y + tcPos[2] * uv.z;\n"
    "  float cp = (gl_in[0].gl_Position.z > 0.2 && gl_in.length() == 3) ? 1.0 : 0.0;\n"
    "  vColor = pColor * cp * ((tcBias[0] > 0.5) ? 1.0 : 0.0);\n"
    "  gl_Position = vec4(p, 0.0, 1.0);\n"
    "}\n";
static const char* kFS =
    "#version 460 core\n"
    "in vec4 vColor;\n"
    "layout(location = 0) out vec4 c;\n"
    "void main() { c = vColor; }\n";

static tglmt::GLuint Compile(tglmt::GLenum type, const char* src, const char* nm) {
    using namespace tglmt::gl;
    tglmt::GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    tglmt::GLint ok = 0;
    glGetShaderiv(s, 0x8B81, &ok);
    if (!ok) {
        char log[2048] = {};
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        printf("FAIL %s compile: %s\n", nm, log);
        return 0;
    }
    return s;
}

int main() {
    tglmt::Context ctx("apple");
    tglmt::Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) { printf("test_tess_raw_input_apple SKIP: no MTL device\n"); return 77; }
    using namespace tglmt::gl;
    auto target = ctx.device->makeRenderTarget(64, 64, tglmt::metal::PixelFormat::RGBA8Unorm);
    if (!target) { printf("FAIL target\n"); return 1; }
    ctx.device->setDefaultRenderTarget(target);
    tglmt::GLuint vs = Compile(0x8B31, kVS, "vs");
    tglmt::GLuint tc = Compile(0x8E88, kTCS, "tcs");
    tglmt::GLuint te = Compile(0x8E87, kTES, "tes");
    tglmt::GLuint fs = Compile(0x8B30, kFS, "fs");
    if (!vs || !tc || !te || !fs) return 1;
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
    auto pit = ctx.programs.find(p);
    if (pit == ctx.programs.end() || !pit->second.rawTess) {
        printf("FAIL: program không đi raw tess (fallback legacy)\n");
        return 1;
    }
    tglmt::GLint ub = glGetUniformLocation(p, "uBias");
    if (ub < 0) { printf("FAIL uniform\n"); return 1; }
    glUseProgram(p);
    glUniform1f(ub, 1.0f);
    glPatchParameteri(0x8E72, 3);
    glViewport(0, 0, 64, 64);
    glDisable(0x0B71); glDisable(0x0B44); glDisable(0x0BE2); glDisable(0x0B90);
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    glClear(0x4000);
    // interleaved [x,y,bias] — capture descriptor dùng chung vertex binding 0.
    const float verts[9] = {-0.8f, -0.8f, 1.0f,
                            0.8f, -0.8f, 1.0f,
                            0.0f, 0.8f, 1.0f};
    tglmt::GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao); glBindVertexArray(vao);
    glGenBuffers(1, &vbo); glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(verts), verts, 0x88E4);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406, 0, 12, (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 1, 0x1406, 0, 12, (void*)8);
    glDrawArrays(0x000E, 0, 3);
    if (glGetError() != 0) { printf("FAIL draw\n"); return 1; }
    ctx.FlushPendingEncoder(); ctx.CommitAndWait();
    unsigned char px[4] = {};
    glReadPixels(32, 32, 1, 1, 0x1908, 0x1401, px);
    printf("mid=(%u,%u,%u,%u) raw=1\n", px[0], px[1], px[2], px[3]);
    if (!(px[0] > 200 && px[1] < 50 && px[2] < 50)) {
        printf("FAIL: center not red\n");
        return 1;
    }
    printf("test_tess_raw_input_apple PASS (raw TCS gl_in + VS capture)\n");
    return 0;
}
