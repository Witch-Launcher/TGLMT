// test_mipchain_clamp_apple.cpp — Hồi quy crash Metal validation khi app
// định nghĩa mip level VƯỢT chain tối đa của kích thước (MC 1.21.11 thật:
// texture 16x16 với TexImage2D level 0..5 — level 5 dims clamp 1x1, GL
// hợp lệ). Trước fix: PromoteGpuMipChain truyền levels=6 xuống
// newTextureLevels(16,16,6) → MTLTextureDescriptor validation abort cả
// process ("requests 6 mipmap levels, but dimensions (16,16,1) can only
// support a maximum of 5") ngay khi tạo blocks atlas trên Mac Intel.
//
// Ca A: TexImage2D 16x16 levels 0..5 (lv4 = xanh dương 1x1, lv5 = vàng 1x1
//       "thừa" theo GL). Assert: không abort, glGetError sạch, GPU chain
//       clamp ở 5 level; sample textureLod(...,4.0) ra xanh dương của lv4.
// Ca B: attach FBO vào level 4 (level cuối của chain đã clamp), vẽ trắng,
//       readback level 4 = trắng.
// Ca C: glTexStorage2D vẫn phải từ chối levels=6 cho 16x16 (spec §8.1) —
//       clamp ở bridge không được nới validation của storage.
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
const char* kFSWhite =
    "#version 460 core\nin vec2 uv; out vec4 c;\nvoid main(){c=vec4(1.0);}\n";
const char* kFSLod4 =
    "#version 460 core\nuniform sampler2D s; in vec2 uv; out vec4 c;\n"
    "void main(){c=textureLod(s, uv, 4.0);}\n";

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

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_mipchain_clamp_apple SKIP: no MTL device\n");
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

    GLuint progWhite = MakeProg(kFSWhite);
    GLuint progLod = MakeProg(kFSLod4);
    TGLMT_CHECK(progWhite && progLod, "link prog trắng/lod");
    if (!progWhite || !progLod) return 1;

    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);

    // ---- Ca A: 16x16, TexImage2D levels 0..5 (pattern MC thật) ----
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexParameteri(0x0DE1, 0x2801 /*MIN_FILTER*/, 0x2703 /*LINEAR_MIPMAP_LINEAR*/);
    glTexParameteri(0x0DE1, 0x2800 /*MAG_FILTER*/, 0x2601 /*LINEAR*/);
    glTexParameteri(0x0DE1, 0x2802 /*WRAP_S*/, 0x812F /*CLAMP_TO_EDGE*/);
    glTexParameteri(0x0DE1, 0x2803 /*WRAP_T*/, 0x812F /*CLAMP_TO_EDGE*/);

    auto red16 = Solid(16, 16, 255, 0, 0, 255);
    auto green8 = Solid(8, 8, 0, 255, 0, 255);
    auto green42 = Solid(4, 4, 0, 255, 0, 255);
    auto green2 = Solid(2, 2, 0, 255, 0, 255);
    auto blue1 = Solid(1, 1, 0, 0, 255, 255);
    auto yellow1 = Solid(1, 1, 255, 255, 0, 255);
    glTexImage2D(0x0DE1, 0, 0x8058, 16, 16, 0, 0x1908, 0x1401, red16.data());
    glTexImage2D(0x0DE1, 1, 0x8058, 8, 8, 0, 0x1908, 0x1401, green8.data());
    glTexImage2D(0x0DE1, 2, 0x8058, 4, 4, 0, 0x1908, 0x1401, green42.data());
    glTexImage2D(0x0DE1, 3, 0x8058, 2, 2, 0, 0x1908, 0x1401, green2.data());
    glTexImage2D(0x0DE1, 4, 0x8058, 1, 1, 0, 0x1908, 0x1401, blue1.data());
    // Level 5 "thừa" (dims clamp 1x1 như GL): trước fix abort tại đây.
    glTexImage2D(0x0DE1, 5, 0x8058, 1, 1, 0, 0x1908, 0x1401, yellow1.data());
    TGLMT_CHECK(glGetError() == GL_NO_ERROR,
                "TexImage2D level 5 của texture 16x16 không sinh lỗi GL (GL hợp lệ)");

    {
        auto it = ctx.textures.find(tex);
        TGLMT_CHECK(it != ctx.textures.end() && it->second.gpu &&
                        it->second.gpu->levelCount() == 5,
                    "GPU mip chain clamp ở 5 level cho texture 16x16 (Metal max)");
    }

    // Sample lod 4 → phải ra xanh dương của level 4 (không abort, không rơi
    // về level 0 đỏ / level 5 vàng).
    glUseProgram(progLod);
    glActiveTexture(0x84C0 /*TEXTURE0*/);
    glBindTexture(0x0DE1, tex);
    glViewport(0, 0, 64, 64);
    glDrawArrays(0x0004, 0, 3);
    ctx.FlushPendingEncoder();
    ctx.CommitAndWait();
    {
        std::vector<unsigned char> px(64 * 64 * 4, 0);
        glReadPixels(0, 0, 64, 64, 0x1908, 0x1401, px.data());
        unsigned char* mid = px.data() + (32 * 64 + 32) * 4;
        printf("[clamp] lod4 center=(%u,%u,%u,%u)\n", mid[0], mid[1], mid[2], mid[3]);
        TGLMT_CHECK(Near(mid[0], 0) && Near(mid[1], 0) && Near(mid[2], 255) && Near(mid[3], 255),
                    "textureLod(4.0) ra xanh dương của level 4 (không abort, không rơi level 0/5)");
    }

    // ---- Ca B: FBO attach level 4 (cuối chain đã clamp) + vẽ + readback ----
    {
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 4);
        TGLMT_CHECK(glCheckFramebufferStatus(0x8CA9) == 0x8CD5,
                    "FBO attach level 4 complete");
        glUseProgram(progWhite);
        glViewport(0, 0, 1, 1);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        glBindFramebuffer(0x8CA8, fbo);
        unsigned char px[4] = {0, 0, 0, 0};
        glReadPixels(0, 0, 1, 1, 0x1908, 0x1401, px);
        printf("[clamp] level4 after draw=(%u,%u,%u,%u)\n", px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(Near(px[0], 255) && Near(px[1], 255) && Near(px[2], 255) && Near(px[3], 255),
                    "level 4 của chain đã clamp nhận pixel trắng từ FBO draw");
        glDeleteFramebuffers(1, &fbo);
    }

    // ---- Ca C: TexStorage2D vẫn từ chối 6 levels cho 16x16 ----
    {
        GLuint tex2 = 0;
        glGenTextures(1, &tex2);
        glBindTexture(0x0DE1, tex2);
        while (glGetError() != GL_NO_ERROR) {
        }
        glTexStorage2D(0x0DE1, 6, 0x8058, 16, 16);
        GLenum err = glGetError();
        TGLMT_CHECK(err == 0x0501, "glTexStorage2D(16x16, 6 levels) → GL_INVALID_VALUE như spec");
        while (glGetError() != GL_NO_ERROR) {
        }
        glTexStorage2D(0x0DE1, 5, 0x8058, 16, 16);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "glTexStorage2D(16x16, 5 levels) hợp lệ");
        glDeleteTextures(1, &tex2);
    }

    glDeleteTextures(1, &tex);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
