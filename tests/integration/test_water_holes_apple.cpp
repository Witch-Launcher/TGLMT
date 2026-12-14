// test_water_holes_apple.cpp — Hai lỗ hổng cấu trúc nghi liên quan nước
// nhấp nháy (subagent phiên 17 soi):
//
//  A. PromoteGpuMipChain bị chặn khi texture đã là render target (wasRT):
//     TexImage2D level>0 SAU lần attach đầu chỉ ghi shadow CPU, GPU giữ
//     chain thiếu level ⇒ sampler LOD>=1 đọc level cũ/rỗng. MC-faithful:
//     atlas attach làm RT (animate mipView) rồi mới upload mip bằng CPU.
//     Assert: sample textureLod(1.0) ra màu của level 1 (xanh lá), không
//     phải màu level 0 (đỏ) do LOD bị clamp vì thiếu chain.
//  B. Deferred-clear wildcard (Resize/BeginFrame đặt appleClearFBO=~0u)
//     bị draw đầu tiên "ăn" kể cả khi draw đó vào FBO atlas khác FBO 0:
//     encoder áp LoadOp::Clear toàn bộ mip level bằng clearColor hiện tại
//     ⇒ tile tĩnh (animate pass chỉ vẽ lại tile động) bị xoá mỗi lần
//     wildcard bắn trúng. Assert: pixel tĩnh xa vùng vẽ giữ nguyên màu cũ.
//
// Thiếu MTL device → SKIP (77). Backend Null → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 460 core\nlayout(location=0) in vec2 p; layout(location=0) out vec2 uv;\n"
    "void main(){uv=p*0.5+0.5; gl_Position=vec4(p,0,1);}\n";
const char* kFSRed =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(1.0,0.0,0.0,1.0);}\n";
const char* kFSBlue =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(0.0,0.0,1.0,1.0);}\n";
const char* kFSGreen =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(0.0,1.0,0.0,1.0);}\n";
const char* kFSLod1 =
    "#version 460 core\nuniform sampler2D s; in vec2 uv; out vec4 c;\n"
    "void main(){c=textureLod(s, uv, 1.0);}\n";

GLuint MakeProg(const char* fsSrc) {
    GLuint v = glCreateShader(0x8B31), f = glCreateShader(0x8B30);
    glShaderSource(v, 1, &kVS, nullptr);
    glShaderSource(f, 1, &fsSrc, nullptr);
    glCompileShader(v);
    glCompileShader(f);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char buf[1024] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("link fail: %s\n", buf);
        return 0;
    }
    return p;
}

std::vector<unsigned char> Solid(int w, int h, unsigned char r, unsigned char g,
                                 unsigned char b, unsigned char a) {
    std::vector<unsigned char> v((size_t)w * h * 4);
    for (size_t i = 0; i + 3 < v.size(); i += 4) {
        v[i] = r; v[i + 1] = g; v[i + 2] = b; v[i + 3] = a;
    }
    return v;
}

bool Near(unsigned char v, unsigned char e) { return v + 4 >= e && v <= e + 4; }

std::array<unsigned char, 4> ReadPx(GLuint fbo, GLuint tex, GLint level, int x, int y) {
    glBindFramebuffer(0x8CA9 /*DRAW*/, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, level);
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    unsigned char px[4] = {0, 0, 0, 0};
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_water_holes_apple SKIP: no MTL device\n");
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
    glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(tri), tri, 0x88E4);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406, GL_FALSE, 8, (const void*)0);

    GLuint progRed = MakeProg(kFSRed);
    GLuint progBlue = MakeProg(kFSBlue);
    GLuint progGreen = MakeProg(kFSGreen);
    GLuint progLod = MakeProg(kFSLod1);
    TGLMT_CHECK(progRed && progBlue && progGreen && progLod, "link các prog");
    if (!progRed || !progBlue || !progGreen || !progLod) return 1;

    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);
    glClearColor(0, 0, 0, 1);

    // ---- Ca A: attach-as-RT rồi TexImage level>0 ----
    {
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(0x0DE1, tex);
        glTexParameteri(0x0DE1, 0x2801, 0x2703 /*LINEAR_MIPMAP_LINEAR*/);
        glTexParameteri(0x0DE1, 0x2800, 0x2601 /*LINEAR*/);
        glTexParameteri(0x0DE1, 0x2802, 0x812F /*CLAMP_TO_EDGE*/);
        glTexParameteri(0x0DE1, 0x2803, 0x812F /*CLAMP_TO_EDGE*/);
        auto red32 = Solid(32, 32, 255, 0, 0, 255);
        glTexImage2D(0x0DE1, 0, 0x8058, 32, 32, 0, 0x1908, 0x1401, red32.data());

        // Đánh dấu wasRT: attach FBO + vẽ như animate pass của MC.
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        glUseProgram(progBlue);
        glViewport(0, 0, 32, 32);
        glDrawArrays(0x0004, 0, 3); // ghi đè level0 bằng xanh dương qua RT
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        {
            auto it = ctx.textures.find(tex);
            TGLMT_CHECK(it != ctx.textures.end() && it->second.wasRT,
                        "tiền điều kiện A: texture đã là render target (wasRT)");
        }
        glBindFramebuffer(0x8CA9, 0);

        // Upload CPU level 1 xanh lá SAU khi đã là RT.
        auto green16 = Solid(16, 16, 0, 255, 0, 255);
        glBindTexture(0x0DE1, tex);
        glTexImage2D(0x0DE1, 1, 0x8058, 16, 16, 0, 0x1908, 0x1401, green16.data());
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "TexImage2D level1 không lỗi GL");

        // Sample LOD 1 lên default target → phải xanh lá (level1 trên GPU),
        // không phải xanh dương (level0 bị LOD clamp vì chain thiếu).
        glUseProgram(progLod);
        glActiveTexture(0x84C0);
        glBindTexture(0x0DE1, tex);
        glViewport(0, 0, 64, 64);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        std::vector<unsigned char> px(64 * 64 * 4, 0);
        glReadPixels(0, 0, 64, 64, 0x1908, 0x1401, px.data());
        unsigned char* mid = px.data() + (32 * 64 + 32) * 4;
        printf("[holesA] lod1 center=(%u,%u,%u,%u)\n", mid[0], mid[1], mid[2], mid[3]);
        TGLMT_CHECK(Near(mid[0], 0) && Near(mid[1], 255) && Near(mid[2], 0) && Near(mid[3], 255),
                    "TexImage level>0 sau attach-RT lên được GPU (trước fix: đỏ/xanh dương do thiếu chain)");
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    // ---- Ca B: wildcard deferred clear không được ăn vào FBO atlas ----
    {
        GLuint tex = 0;
        glCreateTextures(0x0DE1, 1, &tex);
        glTextureStorage2D(tex, 1, 0x8058, 64, 64);
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        // Nạp atlas xanh lá toàn bộ.
        glUseProgram(progGreen);
        glViewport(0, 0, 64, 64);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        GLuint fboRead = 0;
        glGenFramebuffers(1, &fboRead);
        auto before = ReadPx(fboRead, tex, 0, 40, 40);
        TGLMT_CHECK(Near(before[1], 255), "tiền điều kiện B: atlas đã xanh lá");

        // Mô phỏng Resize: wildcard pending clear + clearColor magenta.
        ctx.applePendingClear = true;
        ctx.appleClearMask = 0xFFFFFFFFu;
        ctx.appleClearFBO = 0xFFFFFFFFu;
        glClearColor(1, 0, 1, 1);
        // Draw ĐẦU TIÊN sau đó vào atlas (KHÔNG phải default FBO): chỉ tô
        // góc trên-trái 16x16 bằng đỏ (viewport nhỏ). Phần còn lại của level
        // thuộc về tile tĩnh — không được bị clear magenta xoá.
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        glUseProgram(progRed);
        glViewport(0, 48, 16, 16);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();

        auto after = ReadPx(fboRead, tex, 0, 40, 40);
        printf("[holesB] static tile (40,40)=(%u,%u,%u,%u) before=(%u,%u,%u,%u)\n",
               after[0], after[1], after[2], after[3], before[0], before[1], before[2], before[3]);
        TGLMT_CHECK(Near(after[0], 0) && Near(after[1], 255) && Near(after[2], 0) && Near(after[3], 255),
                    "tile tĩnh giữ xanh lá (trước fix: magenta do wildcard clear ăn vào FBO atlas)");
        glDeleteFramebuffers(1, &fboRead);
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
        glClearColor(0, 0, 0, 1);
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
