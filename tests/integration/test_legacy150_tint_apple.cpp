// test_legacy150_tint_apple.cpp — E2E đường #version 150 (handmade converter):
// shader kiểu Mojang 1.20.1 (mat4/mat3/vec3/float/vec4 xen kẽ + ColorModulator +
// FogColor) vẽ quad texel×vertexColor(ubyte)×ColorModulator; assert pixel ±1.
// Triệu chứng thiết bị: menu 1.19.4/1.20.1 ám đỏ→xanh theo phiên dù
// ColorModulator nguồn luôn (1,1,1,1) (tintdraw) → nghi layout lệch giữa
// staging offset và struct MSL sau vec3/mat3/float. Thiếu MTL device → SKIP 77.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 150 core\n"
    "in vec3 Position;\n"
    "in vec2 UV;\n"
    "in vec4 Color;\n"
    "uniform mat4 ProjMat;\n"
    "uniform mat4 ModelViewMat;\n"
    "uniform mat3 NormalMat;\n"
    "uniform vec3 LightDir;\n"
    "uniform float FogStart;\n"
    "uniform vec4 ColorModulator;\n"
    "uniform vec4 FogColor;\n"
    "uniform float FogEnd;\n"
    "out vec4 vColor;\n"
    "out vec2 vUV;\n"
    "out float vFog;\n"
    "void main(){\n"
    "  gl_Position = ProjMat * ModelViewMat * vec4(Position, 1.0);\n"
    "  vColor = Color * (1.0 + LightDir.x * 0.0 + NormalMat[1][1] * 0.0);\n"
    "  vUV = UV;\n"
    "  vFog = clamp((-Position.z - FogStart) / max(FogEnd - FogStart, 0.001), 0.0, 1.0);\n"
    "}\n";

const char* kFS =
    "#version 150 core\n"
    "in vec4 vColor;\n"
    "in vec2 vUV;\n"
    "in float vFog;\n"
    "uniform sampler2D Sampler0;\n"
    "uniform vec4 ColorModulator;\n"
    "uniform vec4 FogColor;\n"
    "out vec4 fragColor;\n"
    "void main(){\n"
    "  vec4 c = texture(Sampler0, vUV) * vColor * ColorModulator;\n"
    "  fragColor = mix(c, FogColor, vFog * 0.0);\n"
    "}\n";

const char* kVsPlain =
    "#version 150 core\n"
    "in vec3 Position;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); }\n";
const char* kFsPlain =
    "#version 150 core\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = vec4(0.0, 1.0, 0.0, 1.0); }\n";

GLuint Compile(GLenum t, const char* s) {
    GLuint h = glCreateShader(t);
    glShaderSource(h, 1, &s, nullptr);
    glCompileShader(h);
    GLint ok = 0;
    glGetShaderiv(h, 0x8B81, &ok);
    if (!ok) {
        char buf[2048] = {0};
        glGetShaderInfoLog(h, sizeof(buf), nullptr, buf);
        printf("compile fail: %s\n", buf);
        return 0;
    }
    return h;
}

GLuint Link(GLuint vs, GLuint fs) {
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char buf[2048] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("link fail: %s\n", buf);
        return 0;
    }
    return p;
}

void Ident4(float* m) { for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.0f : 0.0f; }
void Ident3Sentinel(float* m) { // diag = 3 (sentinel lệch offset sẽ lộ)
    for (int i = 0; i < 9; ++i) m[i] = (i % 4 == 0) ? 3.0f : 0.0f;
}

bool PxNear(const unsigned char* px, int r, int g, int b) {
    auto near1 = [](int a, int e) { return std::abs(a - e) <= 1; };
    printf("  pixel=(%u,%u,%u,%u) expect≈(%d,%d,%d)\n", px[0], px[1], px[2], px[3], r, g, b);
    return near1(px[0], r) && near1(px[1], g) && near1(px[2], b);
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_legacy150_tint_apple SKIP: no MTL device\n");
        return 77;
    }
    auto target = ctx.device->makeRenderTarget(16, 16, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    // Texture 1x1 texel (128,64,255,255).
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexParameteri(0x0DE1, 0x2801, 0x2600);
    glTexParameteri(0x0DE1, 0x2800, 0x2600);
    const unsigned char texel[4] = {128, 64, 255, 255};
    glTexImage2D(0x0DE1, 0, 0x8058, 1, 1, 0, 0x1908, 0x1401, texel);
    TGLMT_CHECK(glGetError() == 0, "texture upload không lỗi");

    GLuint prog = Link(Compile(0x8B31, kVS), Compile(0x8B30, kFS));
    GLuint progPlain = Link(Compile(0x8B31, kVsPlain), Compile(0x8B30, kFsPlain));
    TGLMT_CHECK(prog != 0 && progPlain != 0, "link #150 PASS");
    if (!prog || !progPlain) return TGLMT_RESULT;

    // Quad fullscreen: Position float3, UV float2, Color ubyte4 normalized (255,128,255,255).
    const float pos[18] = {-1,-1,0, 1,-1,0, -1,1,0, -1,1,0, 1,-1,0, 1,1,0};
    const float uv[12] = {0,0, 1,0, 0,1, 0,1, 1,0, 1,1};
    const unsigned char col[24] = {255,128,255,255, 255,128,255,255, 255,128,255,255,
                                   255,128,255,255, 255,128,255,255, 255,128,255,255};
    GLuint pb = 0, ub = 0, cb = 0, vao = 0;
    glGenBuffers(1, &pb); glBindBuffer(0x8892, pb);
    glBufferData(0x8892, sizeof(pos), pos, 0x88E4);
    glGenBuffers(1, &ub); glBindBuffer(0x8892, ub);
    glBufferData(0x8892, sizeof(uv), uv, 0x88E4);
    glGenBuffers(1, &cb); glBindBuffer(0x8892, cb);
    glBufferData(0x8892, sizeof(col), col, 0x88E4);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    auto attrib = [&](GLuint loc, GLuint buf, GLint sz, GLenum ty, GLboolean norm) {
        glBindBuffer(0x8892, buf);
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc, sz, ty, norm, 0, nullptr);
    };
    attrib(0, pb, 3, 0x1406, GL_FALSE);
    attrib(1, ub, 2, 0x1406, GL_FALSE);
    attrib(2, cb, 4, 0x1401, GL_TRUE);

    glUseProgram(prog);
    glActiveTexture(0x84C0);
    glBindTexture(0x0DE1, tex);
    glUniform1i(glGetUniformLocation(prog, "Sampler0"), 0);
    float ident[16], n3[9];
    Ident4(ident);
    Ident3Sentinel(n3);
    glUniformMatrix4fv(glGetUniformLocation(prog, "ProjMat"), 1, GL_FALSE, ident);
    glUniformMatrix4fv(glGetUniformLocation(prog, "ModelViewMat"), 1, GL_FALSE, ident);
    glUniformMatrix3fv(glGetUniformLocation(prog, "NormalMat"), 1, GL_FALSE, n3);
    glUniform3f(glGetUniformLocation(prog, "LightDir"), 9.0f, 8.0f, 7.0f);
    glUniform1f(glGetUniformLocation(prog, "FogStart"), 1000.0f);
    glUniform1f(glGetUniformLocation(prog, "FogEnd"), 2000.0f);
    glUniform4f(glGetUniformLocation(prog, "FogColor"), 0.0f, 0.0f, 0.0f, 1.0f);
    glViewport(0, 0, 16, 16);
    glDisable(0x0B71); glDisable(0x0BE2); glDisable(0x0B90);
    TGLMT_CHECK(glGetError() == 0, "setup không lỗi");

    auto drawRead = [&](unsigned char* px) {
        glClearColor(0, 0, 0, 1);
        glClear(0x00004000);
        glDrawArrays(0x0004, 0, 6);
        glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, px);
    };
    unsigned char px[4] = {0, 0, 0, 0};

    // Dump MSL để đối chiếu attribute slot + thứ tự struct uniform.
    {
        auto& pr = ctx.programs[prog];
        printf("=== vertexMSL ===\n%s\n=== fragmentMSL ===\n%s\n", pr.vertexMSL.c_str(), pr.fragmentMSL.c_str());
        printf("=== attribLoc ===\n");
        for (auto& kv : pr.attribLoc) printf("  %s -> loc %d\n", kv.first.c_str(), (int)kv.second);
        printf("=== uniformLayout (vsUB=%zu fsUB=%zu) ===\n", pr.vsUBSize, pr.fsUBSize);
        for (auto& e : pr.uniformLayout)
            printf("  %s %s off=%zu size=%zu loc=%d isVS=%d arr=%d\n", e.glslType.c_str(),
                   e.name.c_str(), e.offset, e.size, (int)e.loc, (int)e.isVS, e.arraySize);
    }

    // Ca 0: modulator identity + color toàn 255 → expect đúng texel (128,64,255).
    printf("ca0 modulator=(1,1,1,1) color=255:\n");
    {
        unsigned char white[24];
        for (int i = 0; i < 24; ++i) white[i] = 255;
        glBindBuffer(0x8892, cb);
        glBufferSubData(0x8892, 0, sizeof(white), white);
        glUseProgram(prog);
        glUniform4f(glGetUniformLocation(prog, "ColorModulator"), 1.0f, 1.0f, 1.0f, 1.0f);
        drawRead(px);
        TGLMT_CHECK(PxNear(px, 128, 64, 255), "ca0: identity giữ nguyên texel");
        const unsigned char colOrig[24] = {255,128,255,255, 255,128,255,255, 255,128,255,255,
                                           255,128,255,255, 255,128,255,255, 255,128,255,255};
        glBufferSubData(0x8892, 0, sizeof(colOrig), colOrig);
    }

    // Ca 1: modulator (0.5, 1, 0.25, 1) → expect (64, 32, 64) ±1.
    printf("ca1 modulator=(0.5,1,0.25,1):\n");
    glUniform4f(glGetUniformLocation(prog, "ColorModulator"), 0.5f, 1.0f, 0.25f, 1.0f);
    drawRead(px);
    TGLMT_CHECK(PxNear(px, 64, 32, 64), "ca1: pixel khớp texel*color*modulator");

    // Ca 2: đổi riêng ColorModulator → (0.25, 0.5, 1, 1) expect (32, 16, 255) ±1.
    printf("ca2 modulator=(0.25,0.5,1,1):\n");
    glUniform4f(glGetUniformLocation(prog, "ColorModulator"), 0.25f, 0.5f, 1.0f, 1.0f);
    drawRead(px);
    TGLMT_CHECK(PxNear(px, 32, 16, 255), "ca2: đổi modulator có hiệu lực đúng");

    // Ca 3: xen program plain rồi quay lại (cache single-entry thrash).
    printf("ca3 xen program plain rồi quay lại modulator=(0.5,1,0.25,1):\n");
    glUseProgram(progPlain);
    drawRead(px);
    glUseProgram(prog);
    glUniform4f(glGetUniformLocation(prog, "ColorModulator"), 0.5f, 1.0f, 0.25f, 1.0f);
    drawRead(px);
    TGLMT_CHECK(PxNear(px, 64, 32, 64), "ca3: sau thrash vẫn đúng");

    // Ca 6: glColorMask(R,G,B on, A off) — writeMask GL→Metal phải ĐẢO nibble
    // (MTLColorWriteMaskRed=1<<3 ... Alpha=1<<0, ngược GL R=1 G=2 B=4 A=8).
    // Cast thẳng như bản cũ ⇒ mask RGB(7) thành Alpha+Blue+Green: kênh R
    // không ghi → pixel giữ màu clear (tint đỏ menu trên máy thật).
    // Expect: texel(128,64,255) × vtx(1,128/255,1,1) × CM(1,1,1,1) = (128,32,255),
    // alpha giữ nguyên từ clear (=255). Trước fix: R = clear R (10).
    printf("ca6 glColorMask RGB-on/A-off:\n");
    glUseProgram(prog);
    glUniform4f(glGetUniformLocation(prog, "ColorModulator"), 1.0f, 1.0f, 1.0f, 1.0f);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    glClearColor(10.0f / 255.0f, 20.0f / 255.0f, 30.0f / 255.0f, 1.0f);
    glClear(0x00004000);
    glDrawArrays(0x0004, 0, 6);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, px);
    printf("  px=(%u,%u,%u,%u) expect ~(128,32,255,255)\n", px[0], px[1], px[2], px[3]);
    TGLMT_CHECK(PxNear(px, 128, 32, 255), "ca6: mask RGB ghi đủ R/G/B (không lọt clear ở R)");

    // Ca 4/5: đúng kiểu Blaze3D 1.20.1 — BindAttribLocation theo thứ tự format
    // POSITION_COLOR_TEX (Position=0, Color=1, UV=2) TRƯỚC link, shader khai báo
    // Position/UV/Color. Ca 4: interleaved 1 buffer (stride 24). Ca 5: buffer
    // riêng từng attrib. Cùng expect (64,32,64) với modulator (0.5,1,0.25,1).
    {
        GLuint vs2 = Compile(0x8B31, kVS), fs2 = Compile(0x8B30, kFS);
        GLuint prog2 = glCreateProgram();
        glAttachShader(prog2, vs2);
        glAttachShader(prog2, fs2);
        glBindAttribLocation(prog2, 0, "Position");
        glBindAttribLocation(prog2, 1, "Color");
        glBindAttribLocation(prog2, 2, "UV");
        glLinkProgram(prog2);
        GLint ok2 = 0;
        glGetProgramiv(prog2, 0x8B82, &ok2);
        TGLMT_CHECK(ok2 == GL_TRUE, "ca4/5: link với BindAttribLocation PASS");
        if (ok2 == GL_TRUE) {
            float ident2[16], n3b[9];
            Ident4(ident2);
            Ident3Sentinel(n3b);
            auto setupProg2 = [&]() {
                glUseProgram(prog2);
                glUniform1i(glGetUniformLocation(prog2, "Sampler0"), 0);
                glUniformMatrix4fv(glGetUniformLocation(prog2, "ProjMat"), 1, GL_FALSE, ident2);
                glUniformMatrix4fv(glGetUniformLocation(prog2, "ModelViewMat"), 1, GL_FALSE, ident2);
                glUniformMatrix3fv(glGetUniformLocation(prog2, "NormalMat"), 1, GL_FALSE, n3b);
                glUniform3f(glGetUniformLocation(prog2, "LightDir"), 9.0f, 8.0f, 7.0f);
                glUniform1f(glGetUniformLocation(prog2, "FogStart"), 1000.0f);
                glUniform1f(glGetUniformLocation(prog2, "FogEnd"), 2000.0f);
                glUniform4f(glGetUniformLocation(prog2, "FogColor"), 0.0f, 0.0f, 0.0f, 1.0f);
                glUniform4f(glGetUniformLocation(prog2, "ColorModulator"), 0.5f, 1.0f, 0.25f, 1.0f);
            };
            // Ca 4: interleaved (pos3f + color4ub + uv2f, stride 24).
            std::vector<unsigned char> packed;
            for (int i = 0; i < 6; ++i) {
                const unsigned char vtx[24] = {0};
                (void)vtx;
                float p[3] = {pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]};
                unsigned char c[4] = {255, 128, 255, 255};
                float u[2] = {uv[i * 2], uv[i * 2 + 1]};
                packed.insert(packed.end(), (unsigned char*)p, (unsigned char*)p + 12);
                packed.insert(packed.end(), c, c + 4);
                packed.insert(packed.end(), (unsigned char*)u, (unsigned char*)u + 8);
            }
            GLuint ib = 0, vao2 = 0;
            glGenBuffers(1, &ib);
            glBindBuffer(0x8892, ib);
            glBufferData(0x8892, (GLsizeiptr)packed.size(), packed.data(), 0x88E4);
            glGenVertexArrays(1, &vao2);
            glBindVertexArray(vao2);
            glBindBuffer(0x8892, ib);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, 0x1406, GL_FALSE, 24, nullptr);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 4, 0x1401, GL_TRUE, 24, (const void*)(uintptr_t)12);
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(2, 2, 0x1406, GL_FALSE, 24, (const void*)(uintptr_t)16);
            setupProg2();
            printf("ca4 interleaved MC-loc:\n");
            drawRead(px);
            TGLMT_CHECK(PxNear(px, 64, 32, 64), "ca4: interleaved + BindAttribLocation đúng pixel");

            // Ca 5: buffer riêng, loc theo MC (1=Color, 2=UV).
            GLuint vao3 = 0;
            glGenVertexArrays(1, &vao3);
            glBindVertexArray(vao3);
            attrib(0, pb, 3, 0x1406, GL_FALSE);
            attrib(1, cb, 4, 0x1401, GL_TRUE);
            attrib(2, ub, 2, 0x1406, GL_FALSE);
            setupProg2();
            printf("ca5 separate-buffer MC-loc:\n");
            drawRead(px);
            TGLMT_CHECK(PxNear(px, 64, 32, 64), "ca5: separate buffer + MC-loc đúng pixel");
        }
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
