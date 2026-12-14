// test_atlas_animate_mip_apple.cpp — Hồi quy đường animate sprite vào
// block atlas theo từng mip level (MC 1.21.11: animate_sprite_blit vẽ vào
// mipView[level] qua FBO; nước/kelp/seagrass biến mất từng nhóm = ứng viên
// "ghi nhầm level").
//
//  A. Encoder reuse KHÔNG xét level/layer của COLOR attachment: pass đang
//     mở ở level 0 bị tái dùng cho draw level 1 của CÙNG FBO+texture ⇒
//     sprite ghi vào level 0, level 1 vẫn (0,0,0,0) ⇒ terrain sample LOD>=1
//     đọc alpha=0 → cutout discard / translucent tàng hình. Depth đã có
//     identity đầy đủ (id+level+layer+ptr), color thì không — clip test
//     bằng cách đổi colorLevel trực tiếp trong FramebufferObject (white-box:
//     glFramebufferTexture2D đổi level có flush encoder ở AttachToFBO, nhưng
//     điều kiện reuse phải đúng theo cấu trúc như depth, không phụ thuộc
//     mọi caller đều nhớ flush).
//     Kịch bản đúng pattern MC: 1 FBO, draw đỏ vào level 0, KHÔNG flush,
//     đổi sang level 1, draw xanh lá. Assert: level 1 = xanh, level 0 giữ đỏ.
//  B. glTexImage2D level 0 (realloc GPU) không xoá levelViews/layerViews cũ
//     ⇒ FBO attach level>0 sau reload vẽ vào texture đời trước qua view cũ.
//     Assert trạng thái: sau realloc, cache view phải rỗng.
//
// Thiếu MTL device → SKIP (77). Backend Null → SKIP (77).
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
    "#version 460 core\nlayout(location=0) in vec2 p; layout(location=0) out vec2 uv;\n"
    "void main(){uv=p*0.5+0.5; gl_Position=vec4(p,0,1);}\n";
const char* kFSRed =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(1.0,0.0,0.0,1.0);}\n";
const char* kFSGreen =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(0.0,1.0,0.0,1.0);}\n";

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

std::array<unsigned char, 4> ReadPx(GLuint fbo, GLuint tex, GLint level, int x, int y) {
    // Gắn tex@level vào fbo đọc (fbo riêng, attach đổi được phép flush ở đây).
    glBindFramebuffer(0x8CA9 /*DRAW*/, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, level);
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    unsigned char px[4] = {0, 0, 0, 0};
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

bool Near(unsigned char v, unsigned char e) { return v + 4 >= e && v <= e + 4; }

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_atlas_animate_mip_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }

    auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được default render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    // Triangle phủ màn hình, attrib 0 = vec2.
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
    GLuint progGreen = MakeProg(kFSGreen);
    TGLMT_CHECK(progRed && progGreen, "link prog đỏ/xanh");

    // Atlas 64x64, 3 mip levels (như GlDevice cấp khi tạo atlas).
    GLuint tex = 0;
    glCreateTextures(0x0DE1, 1, &tex);
    glTextureStorage2D(tex, 3, 0x8058 /*RGBA8*/, 64, 64);
    TGLMT_CHECK(glGetError() == GL_NO_ERROR, "TexStorage2D atlas no error");

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8CA9, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
    TGLMT_CHECK(glCheckFramebufferStatus(0x8CA9) == 0x8CD5, "atlas FBO level0 complete");

    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);

    // Pass 1: đỏ vào level 0 — encoder MỞ, không flush.
    glUseProgram(progRed);
    glViewport(0, 0, 64, 64);
    glDrawArrays(0x0004, 0, 3);
    TGLMT_CHECK(ctx.pendingEncoder != nullptr, "encoder còn mở sau draw level0 (điều kiện reuse)");

    // Đổi attachment sang level 1 của CÙNG texture trên CÙNG FBO mà không qua
    // AttachToFBO (white-box, xem chú thích đầu file): điều kiện reuse của
    // AppleDrawGL phải tự nhận ra identity color đã đổi.
    {
        auto fit = ctx.fbos.find(fbo);
        TGLMT_CHECK(fit != ctx.fbos.end(), "fbo tồn tại trong Context");
        if (fit != ctx.fbos.end()) {
            fit->second.colorLevel[0] = 1;
            fit->second.w = 32;
            fit->second.h = 32;
        }
    }
    // Pass 2: xanh vào level 1, viewport theo mip như MC (W>>L).
    glUseProgram(progGreen);
    glViewport(0, 0, 32, 32);
    glDrawArrays(0x0004, 0, 3);

    ctx.FlushPendingEncoder();
    ctx.CommitAndWait();

    GLuint fboRead = 0;
    glGenFramebuffers(1, &fboRead);
    auto pxL1 = ReadPx(fboRead, tex, 1, 16, 16);
    printf("[atlas] level1(16,16)=(%u,%u,%u,%u)\n", pxL1[0], pxL1[1], pxL1[2], pxL1[3]);
    TGLMT_CHECK(Near(pxL1[0], 0) && Near(pxL1[1], 255) && Near(pxL1[2], 0) && Near(pxL1[3], 255),
                "level1 nhận pixel xanh lá alpha=255 (trước fix: (0,0,0,0) — encoder level0 bị reuse)");

    auto pxL0 = ReadPx(fboRead, tex, 0, 16, 16);
    printf("[atlas] level0(16,16)=(%u,%u,%u,%u)\n", pxL0[0], pxL0[1], pxL0[2], pxL0[3]);
    TGLMT_CHECK(Near(pxL0[0], 255) && Near(pxL0[1], 0) && Near(pxL0[2], 0) && Near(pxL0[3], 255),
                "level0 giữ màu đỏ của pass trước (không bị pass level1 ghi đè)");

    // ---- B: realloc level0 phải xoá cache mip view ----
    {
        GLuint tex2 = 0;
        glCreateTextures(0x0DE1, 1, &tex2);
        glTextureStorage2D(tex2, 2, 0x8058, 32, 32);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex2, 1);
        glUseProgram(progRed);
        glViewport(0, 0, 16, 16);
        glDrawArrays(0x0004, 0, 3); // tạo + cache level view 1
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        auto it2 = ctx.textures.find(tex2);
        TGLMT_CHECK(it2 != ctx.textures.end() && !it2->second.levelViews.empty(),
                    "level view đã được cache trước realloc (tiền điều kiện B)");

        std::vector<unsigned char> green32(32 * 32 * 4);
        for (size_t i = 0; i + 3 < green32.size(); i += 4) {
            green32[i] = 0; green32[i + 1] = 255; green32[i + 2] = 0; green32[i + 3] = 255;
        }
        glBindTexture(0x0DE1, tex2);
        glTexImage2D(0x0DE1, 0, 0x8058, 32, 32, 0, 0x1908, 0x1401, green32.data());
        it2 = ctx.textures.find(tex2);
        TGLMT_CHECK(it2 != ctx.textures.end() && it2->second.levelViews.empty() &&
                        it2->second.layerViews.empty(),
                    "TexImage2D level0 realloc xoá levelViews/layerViews cũ (trước fix: view đời trước còn sót)");
        glDeleteTextures(1, &tex2);
    }

    glDeleteFramebuffers(1, &fboRead);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
