// test_texbuffer_unmap_apple.cpp — Hồi quy: ghi buffer qua
// glMapBufferRange/glUnmapBuffer (và bản Named) KHÔNG tăng contentGen
// ⇒ cache glTexBuffer (BindBufTex) không upload lại ⇒ shader đọc dữ
// liệu CŨ. Đây là đường Blaze3D 1.21.11 dùng cho CloudFaces
// (isamplerBuffer R8I): mỗi lần regenerate mây nó map buffer ghi mặt mây
// rồi glTexBuffer bind lại — cache cũ làm mây đứng yên ở dữ liệu lần
// đầu (vòng mây hình thoi trên iOS khi nhìn lên). Test dùng R32I
// (texel i32 dương, sạch dấu) để cách ly lỗi cache khỏi việc ký.
//
// Ca A: BufferData texel {255,0,0} (R32I) → draw ra đỏ (upload đầu, đối chứng).
// Ca B: Map/Unmap (bound) ghi {0,255,0} + rebind → phải ra xanh lá
//       (trước fix: vẫn đỏ vì cache không hết hạn).
// Ca C: BufferSubData {0,0,255} + rebind → xanh dương (đối chứng:
//       đường staged có tăng gen nên vốn đã đúng).
// Ca D: như B nhưng Named (glMapNamedBufferRange/glUnmapNamedBuffer).
//
// Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 460 core\n"
    "layout(location=0) in vec2 p;\n"
    "uniform isamplerBuffer faces;\n"
    "layout(location=0) out vec4 col;\n"
    "void main(){\n"
    "  ivec4 a = texelFetch(faces, 0);\n"
    "  ivec4 b = texelFetch(faces, 1);\n"
    "  ivec4 c = texelFetch(faces, 2);\n"
    "  col = vec4(float(a.r), float(b.r), float(c.r), 255.0) / 255.0;\n"
    "  gl_Position = vec4(p, 0, 1);\n"
    "}\n";
const char* kFS =
    "#version 460 core\nlayout(location=0) in vec4 col; out vec4 c;\nvoid main(){ c = col; }\n";

bool Near(unsigned char v, unsigned char e) { return v + 4 >= e && v <= e + 4; }

struct Ctx {
    Context* c = nullptr;
    GLuint prog = 0;
    GLint facesLoc = -1;
};

std::array<unsigned char, 4> DrawAndRead(Ctx& x, GLint unit) {
    glUseProgram(x.prog);
    if (x.facesLoc >= 0) glUniform1i(x.facesLoc, unit);
    glViewport(0, 0, 64, 64);
    glDrawArrays(0x0004 /*TRIANGLES*/, 0, 3);
    x.c->FlushPendingEncoder();
    x.c->CommitAndWait();
    std::vector<unsigned char> px(64 * 64 * 4, 0);
    glReadPixels(0, 0, 64, 64, 0x1908 /*RGBA*/, 0x1401 /*UNSIGNED_BYTE*/, px.data());
    const unsigned char* m = px.data() + (32 * 64 + 32) * 4;
    return {m[0], m[1], m[2], m[3]};
}

bool PxEq(const std::array<unsigned char, 4>& p, int r, int g, int b) {
    return Near(p[0], (unsigned char)r) && Near(p[1], (unsigned char)g) &&
           Near(p[2], (unsigned char)b) && Near(p[3], 255);
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_texbuffer_unmap_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }

    auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được default render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    float tri[6] = {-1, -1, 3, -1, -1, 3};
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892 /*ARRAY_BUFFER*/, vbo);
    glBufferData(0x8892, sizeof(tri), tri, 0x88E4 /*STATIC_DRAW*/);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406 /*FLOAT*/, GL_FALSE, 8, (const void*)0);

    GLuint vs = glCreateShader(0x8B31 /*VERTEX*/), fs = glCreateShader(0x8B30 /*FRAGMENT*/);
    glShaderSource(vs, 1, &kVS, nullptr);
    glShaderSource(fs, 1, &kFS, nullptr);
    glCompileShader(vs);
    glCompileShader(fs);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint ok = 0;
    glGetProgramiv(prog, 0x8B82 /*LINK_STATUS*/, &ok);
    if (!ok) {
        char buf[1024] = {0};
        glGetProgramInfoLog(prog, sizeof(buf), nullptr, buf);
        printf("link fail: %s\n", buf);
        TGLMT_CHECK(false, "link prog texelFetch");
        return 1;
    }
    Ctx x{&ctx, prog, glGetUniformLocation(prog, "faces")};

    // Ca A0 (đối chứng đường varying): VS hardcode đỏ, không sampler.
    {
        const char* vs0 =
            "#version 460 core\nlayout(location=0) in vec2 p;\n"
            "layout(location=0) out vec4 col;\n"
            "void main(){ col = vec4(1.0, 0.0, 0.0, 1.0); gl_Position = vec4(p, 0, 1); }\n";
        GLuint v0 = glCreateShader(0x8B31), f0 = glCreateShader(0x8B30);
        glShaderSource(v0, 1, &vs0, nullptr);
        glShaderSource(f0, 1, &kFS, nullptr);
        glCompileShader(v0);
        glCompileShader(f0);
        GLuint p0 = glCreateProgram();
        glAttachShader(p0, v0);
        glAttachShader(p0, f0);
        glLinkProgram(p0);
        GLint ok0 = 0;
        glGetProgramiv(p0, 0x8B82, &ok0);
        TGLMT_CHECK(ok0 == 1, "ca A0: link prog hằng số");
        if (ok0) {
            Ctx x0{&ctx, p0, -1};
            auto pA0 = DrawAndRead(x0, 0);
            printf("[A0] const red -> (%u,%u,%u,%u)\n", pA0[0], pA0[1], pA0[2], pA0[3]);
            TGLMT_CHECK(PxEq(pA0, 255, 0, 0), "ca A0: varying hằng số ra đỏ (đối chứng pipeline)");
            glDeleteProgram(p0);
        }
        glDeleteShader(v0);
        glDeleteShader(f0);
    }
    TGLMT_CHECK(x.facesLoc >= 0, "uniform faces tồn tại");

    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);
    glClearColor(0, 0, 0, 1);

    const unsigned char RED[12] = {255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char GRN[12] = {0, 0, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0};
    const unsigned char BLU[12] = {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 0};

    // ---------- Ca A+B+C: đường bound ----------
    {
        GLuint buf = 0, tex = 0;
        glGenBuffers(1, &buf);
        glBindBuffer(0x8892, buf);
        glBufferData(0x8892, 12, RED, 0x88E4);
        glGenTextures(1, &tex);
        glActiveTexture(0x84C0 /*TEXTURE0*/);
        glBindTexture(0x8C2A /*TEXTURE_BUFFER*/, tex);
        glTexBuffer(0x8C2A, 0x8235 /*R32I*/, buf);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "ca A: texBuffer không lỗi");

        auto pa = DrawAndRead(x, 0);
        printf("[A] bufferData red -> (%u,%u,%u,%u)\n", pa[0], pa[1], pa[2], pa[3]);
        TGLMT_CHECK(PxEq(pa, 255, 0, 0), "ca A: upload đầu ra đúng đỏ");

        // Ca A2 (đối chứng): fetch ở FS thay vì VS — cùng tex/buf/unit.
        {
            const char* vs2 =
                "#version 460 core\nlayout(location=0) in vec2 p;\n"
                "layout(location=0) out vec4 col;\n"
                "void main(){ col = vec4(1.0); gl_Position = vec4(p, 0, 1); }\n";
            const char* fs2 =
                "#version 460 core\nlayout(location=0) in vec4 col;\n"
                "uniform isamplerBuffer faces;\n"
                "out vec4 c;\n"
                "void main(){\n"
                "  ivec4 a = texelFetch(faces, 0);\n"
                "  ivec4 b = texelFetch(faces, 1);\n"
                "  ivec4 d = texelFetch(faces, 2);\n"
                "  c = vec4(float(a.r), float(b.r), float(d.r), 255.0) / 255.0;\n"
                "}\n";
            GLuint v2 = glCreateShader(0x8B31), f2 = glCreateShader(0x8B30);
            glShaderSource(v2, 1, &vs2, nullptr);
            glShaderSource(f2, 1, &fs2, nullptr);
            glCompileShader(v2);
            glCompileShader(f2);
            GLuint p2 = glCreateProgram();
            glAttachShader(p2, v2);
            glAttachShader(p2, f2);
            glLinkProgram(p2);
            GLint ok2 = 0;
            glGetProgramiv(p2, 0x8B82, &ok2);
            TGLMT_CHECK(ok2 == 1, "ca A2: link prog FS-fetch");
            if (ok2) {
                Ctx x2{&ctx, p2, glGetUniformLocation(p2, "faces")};
                auto pA2 = DrawAndRead(x2, 0);
                printf("[A2] FS fetch red -> (%u,%u,%u,%u)\n", pA2[0], pA2[1], pA2[2], pA2[3]);
                TGLMT_CHECK(PxEq(pA2, 255, 0, 0), "ca A2: FS texelFetch buffer ra đỏ");
                glDeleteProgram(p2);
            }
            glDeleteShader(v2);
            glDeleteShader(f2);
        }

        // Ca B: ghi qua Map/Unmap rồi rebind cùng tex+buf (như Blaze3D mây).
        glBindBuffer(0x8892, buf);
        void* mp = glMapBufferRange(0x8892, 0, 12, 0x0002u /*MAP_WRITE_BIT*/ | 0x0004u /*MAP_INVALIDATE_RANGE_BIT*/);
        TGLMT_CHECK(mp != nullptr, "ca B: map được buffer");
        if (mp) {
            memcpy(mp, GRN, 12);
            TGLMT_CHECK(glUnmapBuffer(0x8892) == 1, "ca B: unmap ok");
        }
        glActiveTexture(0x84C0);
        glBindTexture(0x8C2A, tex);
        glTexBuffer(0x8C2A, 0x8235, buf);
        auto pb = DrawAndRead(x, 0);
        printf("[B] map/unmap green -> (%u,%u,%u,%u)\n", pb[0], pb[1], pb[2], pb[3]);
        TGLMT_CHECK(PxEq(pb, 0, 255, 0),
                    "ca B: ghi qua Map/Unmap phải upload lại qua cache glTexBuffer (xanh lá)");

        // Ca C (đối chứng): BufferSubData vốn qua staging tăng gen.
        glBindBuffer(0x8892, buf);
        glBufferSubData(0x8892, 0, 12, BLU);
        glActiveTexture(0x84C0);
        glBindTexture(0x8C2A, tex);
        glTexBuffer(0x8C2A, 0x8235, buf);
        auto pc = DrawAndRead(x, 0);
        printf("[C] subdata blue -> (%u,%u,%u,%u)\n", pc[0], pc[1], pc[2], pc[3]);
        TGLMT_CHECK(PxEq(pc, 0, 0, 255), "ca C: BufferSubData upload lại đúng (xanh dương)");

        glDeleteTextures(1, &tex);
        glDeleteBuffers(1, &buf);
    }

    // ---------- Ca D: đường Named, unit 1 ----------
    {
        GLuint buf = 0, tex = 0;
        glCreateBuffers(1, &buf);
        glNamedBufferData(buf, 12, RED, 0x88E4);
        glGenTextures(1, &tex);
        glActiveTexture(0x84C1 /*TEXTURE1*/);
        glBindTexture(0x8C2A, tex);
        glTexBuffer(0x8C2A, 0x8235, buf);
        auto pd0 = DrawAndRead(x, 1);
        printf("[D0] named red -> (%u,%u,%u,%u)\n", pd0[0], pd0[1], pd0[2], pd0[3]);
        TGLMT_CHECK(PxEq(pd0, 255, 0, 0), "ca D0: named upload đầu đúng đỏ");

        void* mp = glMapNamedBufferRange(buf, 0, 12, 0x0002u | 0x0004u);
        TGLMT_CHECK(mp != nullptr, "ca D: map named được");
        if (mp) {
            memcpy(mp, GRN, 12);
            TGLMT_CHECK(glUnmapNamedBuffer(buf) == 1, "ca D: unmap named ok");
        }
        glActiveTexture(0x84C1);
        glBindTexture(0x8C2A, tex);
        glTexBuffer(0x8C2A, 0x8235, buf);
        auto pd = DrawAndRead(x, 1);
        printf("[D] map/unmap named green -> (%u,%u,%u,%u)\n", pd[0], pd[1], pd[2], pd[3]);
        TGLMT_CHECK(PxEq(pd, 0, 255, 0),
                    "ca D: ghi qua MapNamed/UnmapNamed phải upload lại (xanh lá)");

        glDeleteTextures(1, &tex);
        glDeleteBuffers(1, &buf);
    }

    Context::MakeCurrent(nullptr);
    if (tglmt_test::Failures() == 0)
        printf("test_texbuffer_unmap_apple PASS\n");
    return TGLMT_RESULT;
}
