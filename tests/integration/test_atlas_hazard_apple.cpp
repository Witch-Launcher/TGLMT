// test_atlas_hazard_apple.cpp — Hồi quy 4 lỗ hổng hazard quanh atlas động
// (MC animate_sprite vẽ vào FBO từng mip level; nước/kelp ẩn hiện trên A11):
//
//  A (R1): Ghi qua render-target (animate) KHÔNG đóng dấu lastReadGen →
//     CPU ghi tức thì (TexImage/TexSubImage level>0) tưởng an toàn, ghi đè/xé với
//     pass đang bay: upload commit TRƯỚC batch CB chưa commit nên pass
//     chụp SAU và đè mất upload (iOS Shared: replaceRegion tức thì, pass
//     chạy sau cũng đè). Assert: sau draw level1 đỏ (encoder còn mở),
//     texture đã có stamp gen > completed; TexSubImage level1 xanh lá
//     thắng (đọc lại = xanh), không phải đỏ.
//  B (R2): glGenerateMipmap không flush encoder đang mở → mipgen CB
//     commit+wait TRƯỚC batch CB của draw vừa gọi → mip sinh từ dữ liệu
//     cũ. Assert: lod1 = màu của draw vừa xong (xanh lá), không phải đỏ cũ.
//  C (R5): glCopyTexImage2D thay tx.gpu mà không xoá levelViews/layerViews
//     → view đời cũ còn sót cho lần attach sau. Assert trắng-bạch (như
//     ca B của test_atlas_animate_mip_apple): views rỗng sau copy.
//  D (R6): Attach level>0 không đặt wasRT (chỉ level 0) → staged flush
//     gộp bbox qua vùng GPU-only, zero-fill đè nội dung đã bake.
//     Assert: wasRT=true sau attach level 1.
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

std::vector<unsigned char> Solid(int w, int h, unsigned char r, unsigned char g,
                                 unsigned char b, unsigned char a) {
    std::vector<unsigned char> v((size_t)w * h * 4);
    for (size_t i = 0; i + 3 < v.size(); i += 4) {
        v[i] = r; v[i + 1] = g; v[i + 2] = b; v[i + 3] = a;
    }
    return v;
}

bool Near(unsigned char v, unsigned char e) { return v + 4 >= e && v <= e + 4; }
bool IsGreen(const std::array<unsigned char, 4>& p) {
    return Near(p[0], 0) && Near(p[1], 255) && Near(p[2], 0) && Near(p[3], 255);
}
bool IsRed(const std::array<unsigned char, 4>& p) {
    return Near(p[0], 255) && Near(p[1], 0) && Near(p[2], 0) && Near(p[3], 255);
}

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
        printf("test_atlas_hazard_apple SKIP: no MTL device\n");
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
    GLuint progGreen = MakeProg(kFSGreen);
    TGLMT_CHECK(progRed && progGreen, "link prog đỏ/xanh");
    if (!progRed || !progGreen) return 1;

    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);
    glClearColor(0, 0, 0, 1);

    GLuint fboRead = 0;
    glGenFramebuffers(1, &fboRead);

    // ---- Ca A (R1): RT-write phải đóng dấu gen; CPU ghi sau thắng ----
    {
        // Texture mutable đúng flow MC (TexImage2D từng level, không storage):
        // TexSubImage level>0 trên immutable thiếu mipData nên dùng
        // TexImage2D level1 cho đường ghi CPU tức thì (cùng guard chờ gen).
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(0x0DE1, tex);
        auto black64 = Solid(64, 64, 0, 0, 0, 255);
        glTexImage2D(0x0DE1, 0, 0x8058, 64, 64, 0, 0x1908, 0x1401, black64.data());
        auto red32pre = Solid(32, 32, 255, 0, 0, 255);
        glTexImage2D(0x0DE1, 1, 0x8058, 32, 32, 0, 0x1908, 0x1401, red32pre.data());
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "A: TexImage2D level0/1 không lỗi");
        ctx.CommitAndWait();
        // Unbind khỏi unit 0: flow MC animate sample frame-texture riêng,
        // atlas chỉ là đích ghi — không được dính legacy bind mọi texture
        // đang bound (gl_apple_draw.cpp:4616) vô tình đóng dấu thay.
        glBindTexture(0x0DE1, 0);

        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 1);
        glUseProgram(progRed);
        glViewport(0, 0, 32, 32);
        glDrawArrays(0x0004, 0, 3); // đỏ vào level1, encoder CÒN MỞ
        TGLMT_CHECK(ctx.pendingEncoder != nullptr,
                    "A: encoder còn mở sau draw level1 (tiền điều kiện)");
        {
            auto it = ctx.textures.find(tex);
            uint64_t done = ctx.cbCompleted ? ctx.cbCompleted->load() : 0;
            uint64_t stamp = (it != ctx.textures.end()) ? it->second.lastReadGen : 0;
            printf("[hazardA] lastReadGen=%llu completed=%llu\n",
                   (unsigned long long)stamp, (unsigned long long)done);
            TGLMT_CHECK(it != ctx.textures.end() && stamp > done,
                        "A: ghi qua RT đóng dấu gen bay (trước fix lastReadGen=0)");
        }

        // CPU ghi tức thì level1 xanh lá TRƯỚC khi flush encoder.
        auto green32 = Solid(32, 32, 0, 255, 0, 255);
        glBindTexture(0x0DE1, tex);
        glTexImage2D(0x0DE1, 1, 0x8058, 32, 32, 0, 0x1908, 0x1401, green32.data());
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "A: TexImage2D level1 không lỗi");

        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        auto px = ReadPx(fboRead, tex, 1, 16, 16);
        printf("[hazardA] level1(16,16)=(%u,%u,%u,%u)\n", px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(IsGreen(px),
                    "A: upload CPU sau RT-draw thắng (trước fix: đỏ đè mất xanh)");
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    // ---- Ca B (R2): glGenerateMipmap phải thấy draw vừa xong ----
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
        auto green16 = Solid(16, 16, 0, 255, 0, 255);
        glTexImage2D(0x0DE1, 1, 0x8058, 16, 16, 0, 0x1908, 0x1401, green16.data());
        ctx.CommitAndWait();

        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        glUseProgram(progGreen);
        glViewport(0, 0, 32, 32);
        glDrawArrays(0x0004, 0, 3); // xanh vào level0, encoder CÒN MỞ
        TGLMT_CHECK(ctx.pendingEncoder != nullptr,
                    "B: encoder còn mở trước GenerateMipmap (tiền điều kiện)");

        glBindTexture(0x0DE1, tex);
        glGenerateMipmap(0x0DE1);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "B: GenerateMipmap không lỗi");

        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        auto px = ReadPx(fboRead, tex, 1, 8, 8);
        printf("[hazardB] level1(8,8)=(%u,%u,%u,%u)\n", px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(IsGreen(px),
                    "B: mip sinh từ level0 vừa vẽ (trước fix: mipgen chạy trước draw, lod1 đỏ/cũ)");
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    // ---- Ca C (R5): CopyTexImage2D phải xoá levelViews cũ ----
    {
        GLuint tex = 0;
        glCreateTextures(0x0DE1, 1, &tex);
        glTextureStorage2D(tex, 2, 0x8058, 32, 32);
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 1);
        glUseProgram(progRed);
        glViewport(0, 0, 16, 16);
        glDrawArrays(0x0004, 0, 3); // cache level view 1
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        {
            auto it = ctx.textures.find(tex);
            TGLMT_CHECK(it != ctx.textures.end() && !it->second.levelViews.empty(),
                        "C: level view đã cache trước copy (tiền điều kiện)");
        }

        // Nguồn copy: texture xanh lá gắn vào READ framebuffer riêng.
        GLuint srcTex = 0;
        glGenTextures(1, &srcTex);
        glBindTexture(0x0DE1, srcTex);
        auto green32 = Solid(32, 32, 0, 255, 0, 255);
        glTexImage2D(0x0DE1, 0, 0x8058, 32, 32, 0, 0x1908, 0x1401, green32.data());
        GLuint fboSrc = 0;
        glGenFramebuffers(1, &fboSrc);
        glBindFramebuffer(0x8CA8 /*READ*/, fboSrc);
        glFramebufferTexture2D(0x8CA8, 0x8CE0, 0x0DE1, srcTex, 0);
        ctx.CommitAndWait();

        glBindTexture(0x0DE1, tex);
        glCopyTexImage2D(0x0DE1, 0, 0x8058, 0, 0, 32, 32, 0);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "C: CopyTexImage2D không lỗi");
        {
            auto it = ctx.textures.find(tex);
            TGLMT_CHECK(it != ctx.textures.end() && it->second.levelViews.empty() &&
                            it->second.layerViews.empty(),
                        "C: CopyTexImage2D xoá levelViews/layerViews cũ (trước fix: view đời trước còn sót)");
        }
        glDeleteFramebuffers(1, &fboSrc);
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &srcTex);
        glDeleteTextures(1, &tex);
    }

    // ---- Ca D (R6): attach level>0 đặt wasRT ----
    {
        GLuint tex = 0;
        glCreateTextures(0x0DE1, 1, &tex);
        glTextureStorage2D(tex, 2, 0x8058, 64, 64);
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 1); // chỉ level 1
        auto it = ctx.textures.find(tex);
        TGLMT_CHECK(it != ctx.textures.end() && it->second.wasRT,
                    "D: attach level>0 đặt wasRT (trước fix: chỉ level 0 đặt)");
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    glDeleteFramebuffers(1, &fboRead);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
