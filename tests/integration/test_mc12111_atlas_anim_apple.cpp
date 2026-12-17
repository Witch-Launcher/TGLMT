// test_mc12111_atlas_anim_apple.cpp — Tái hiện luồng atlas 1.21.11 (khác 26.1.2):
// SpriteContents.AnimatedTexture tạo texture frame với mipLevels =
// byMipLevel.length + 1 (2 level khi Mipmaps=0) nhưng chỉ writeToTexture level
// 0 (frame 16x16, ROW_LENGTH=16, SKIP_ROWS=frameY). Render pass animate_sprite
// blit đọc texture đó bằng textureLod(..., MipMapLevel=0) với sampler
// min=0x2702 mag=0x2600. Trên log A11: frame tex 16x16 lv=2 có gpunz=0/256 và
// nước/kelp biến mất khỏi atlas blocks.
// Thiếu MTL device → SKIP (77). Sai pixel/readback → FAIL thật.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 330 core\n"
    "layout(std140) uniform SpriteAnimationInfo {\n"
    "    mat4 ProjectionMatrix;\n"
    "    mat4 SpriteMatrix;\n"
    "    float UPadding;\n"
    "    float VPadding;\n"
    "    int MipMapLevel;\n"
    "};\n"
    "out float fAnimationProgress;\n"
    "out vec2 texCoord0;\n"
    "const vec2 positions[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1),\n"
    "                                  vec2(0,1), vec2(1,0), vec2(1,1));\n"
    "void main() {\n"
    "    int index = gl_VertexID & 7;\n"
    "    float frameProgress = (gl_VertexID >> 3) / 1000.0;\n"
    "    vec2 padding = vec2(UPadding, VPadding);\n"
    "    gl_Position = ProjectionMatrix * SpriteMatrix * vec4(positions[index], 0.0, 1.0);\n"
    "    vec2 uv = positions[index];\n"
    "    vec2 direction = uv * 2.0 - 1.0;\n"
    "    texCoord0 = uv + (padding * direction);\n"
    "    fAnimationProgress = frameProgress;\n"
    "}\n";

const char* kFSBlit =
    "#version 330 core\n"
    "layout(std140) uniform SpriteAnimationInfo {\n"
    "    mat4 ProjectionMatrix;\n"
    "    mat4 SpriteMatrix;\n"
    "    float UPadding;\n"
    "    float VPadding;\n"
    "    int MipMapLevel;\n"
    "};\n"
    "uniform sampler2D Sprite;\n"
    "in vec2 texCoord0;\n"
    "out vec4 fragColor;\n"
    "void main() {\n"
    "    vec4 color = textureLod(Sprite, texCoord0, MipMapLevel);\n"
    "    fragColor = color;\n"
    "}\n";

const char* kFSInterp =
    "#version 330 core\n"
    "layout(std140) uniform SpriteAnimationInfo {\n"
    "    mat4 ProjectionMatrix;\n"
    "    mat4 SpriteMatrix;\n"
    "    float UPadding;\n"
    "    float VPadding;\n"
    "    int MipMapLevel;\n"
    "};\n"
    "uniform sampler2D CurrentSprite;\n"
    "uniform sampler2D NextSprite;\n"
    "in float fAnimationProgress;\n"
    "in vec2 texCoord0;\n"
    "out vec4 fragColor;\n"
    "void main() {\n"
    "    vec4 currentColor = textureLod(CurrentSprite, texCoord0, MipMapLevel);\n"
    "    vec4 nextColor = textureLod(NextSprite, texCoord0, MipMapLevel);\n"
    "    fragColor = mix(currentColor, nextColor, fAnimationProgress);\n"
    "}\n";

GLuint MakeProg(const char* fsSrc) {
    GLuint vs = glCreateShader(0x8B31), fs = glCreateShader(0x8B30);
    glShaderSource(vs, 1, &kVS, nullptr);
    glShaderSource(fs, 1, &fsSrc, nullptr);
    glCompileShader(vs);
    glCompileShader(fs);
    GLint ok = 0;
    glGetShaderiv(vs, 0x8B81, &ok);
    TGLMT_CHECK(ok != 0, "vs compile");
    glGetShaderiv(fs, 0x8B81, &ok);
    TGLMT_CHECK(ok != 0, "fs compile");
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char buf[2048] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("link fail: %s\n", buf);
    }
    TGLMT_CHECK(ok != 0, "link animate_sprite");
    return p;
}

// Tạo texture "frame" đúng GlDevice.createTexture 1.21.11: mipLevels=2,
// level0 16x16 NULL + level1 8x8 NULL, rồi writeToTexture level 0 từ strip.
GLuint MakeFrameTexture(int frameX, int frameY, const unsigned char* strip, int stripW) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glActiveTexture(0x84C0);
    glBindTexture(0x0DE1, tex);
    glTexParameteri(0x0DE1, 33085, 1); // TEXTURE_MAX_LEVEL = mipLevels-1
    glTexParameteri(0x0DE1, 33082, 0); // TEXTURE_MIN_LOD
    glTexParameteri(0x0DE1, 33083, 1); // TEXTURE_MAX_LOD
    glTexImage2D(0x0DE1, 0, 0x8058, 16, 16, 0, 0x1908, 0x1401, nullptr);
    glTexImage2D(0x0DE1, 1, 0x8058, 8, 8, 0, 0x1908, 0x1401, nullptr);
    TGLMT_CHECK(glGetError() == 0, "frame tex TexImage2D level 0+1 NULL");
    glPixelStorei(0x0CF2, stripW);       // UNPACK_ROW_LENGTH = source.getWidth()
    glPixelStorei(0x0CF4, frameX * 16);  // UNPACK_SKIP_PIXELS
    glPixelStorei(0x0CF3, frameY * 16);  // UNPACK_SKIP_ROWS
    glPixelStorei(0x0CF5, 4);            // UNPACK_ALIGNMENT = components
    glTexSubImage2D(0x0DE1, 0, 0, 0, 16, 16, 0x1908, 0x1401, strip);
    TGLMT_CHECK(glGetError() == 0, "frame tex SubImage2D level 0 từ strip");
    return tex;
}

struct Probe {
    size_t nz = 0, tot = 0;
    unsigned char p0[4] = {0, 0, 0, 0};
};

Probe ProbeTex(Context& ctx, GLuint tex) {
    Probe r;
    ctx.FlushPendingEncoder();
    ctx.FlushAllBufferStaging();
    ctx.FlushAllTextureStaging();
    ctx.CommitAndWait();
    auto it = ctx.textures.find(tex);
    if (it == ctx.textures.end() || !it->second.gpu) return r;
    auto wt = ctx.device->wrapAsTarget(it->second.gpu.get(), nullptr);
    if (!wt) return r;
    std::vector<unsigned char> px((size_t)it->second.w * it->second.h * 4, 0);
    if (!wt->readback(px.data(), (size_t)it->second.w * 4)) return r;
    memcpy(r.p0, px.data(), 4);
    size_t npx = (size_t)it->second.w * it->second.h;
    for (size_t i = 0; i < npx; ++i) {
        const unsigned char* q = px.data() + i * 4;
        r.nz += (q[0] | q[1] | q[2] | q[3]) ? 1 : 0;
        ++r.tot;
    }
    return r;
}

bool Near(unsigned char v, unsigned char e) { return v + 6 >= e && v <= e + 6; }

} // namespace

int main() {
    // Tái hiện đường iOS/A11 (Shared storage) trên macOS: CPU replaceRegion
    // không xếp hàng sau CB GPU đang bay (promote mip chain).
    setenv("TGLMT_APPLE_STORAGE_SHARED", "1", 1);
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_mc12111_atlas_anim_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }

    auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "default render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    GLuint progBlit = MakeProg(kFSBlit);
    GLuint progInterp = MakeProg(kFSInterp);
    if (TGLMT_RESULT != 0) return 1;

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Atlas 64x64 1 level (Mipmaps=0: mipLevels=1) như log "Created: ...x0".
    GLuint atlas = 0;
    glGenTextures(1, &atlas);
    glBindTexture(0x0DE1, atlas);
    glTexParameteri(0x0DE1, 33085, 0);
    glTexParameteri(0x0DE1, 33082, 0);
    glTexParameteri(0x0DE1, 33083, 0);
    glTexImage2D(0x0DE1, 0, 0x8058, 64, 64, 0, 0x1908, 0x1401, nullptr);
    TGLMT_CHECK(glGetError() == 0, "atlas TexImage NULL");
    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8CA9, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, atlas, 0);
    TGLMT_CHECK(glCheckFramebufferStatus(0x8CA9) == 0x8CD5, "atlas FBO complete");

    // Strip 16x64 = 4 frame 16x16: frame0 đỏ, frame1 xanh lá, frame2 xanh dương, frame3 trắng.
    unsigned char strip[16 * 64 * 4];
    const unsigned char cols[4][4] = {{255, 0, 0, 255}, {0, 255, 0, 255},
                                      {0, 0, 255, 255}, {255, 255, 255, 255}};
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 16; ++x)
            memcpy(strip + ((size_t)y * 16 + x) * 4, cols[y / 16], 4);

    // GPU backlog: nhiều blit 1024x1024 NoWait xếp hàng trên queue trước blit
    // promote mip chain (2 level NULL) → CPU upload Shared chạy trước khi blit
    // promote thực thi (đúng tình huống queue bận lúc resource reload trên A11).
    GLuint blA = 0, blB = 0, blFA = 0, blFB = 0;
    glGenTextures(1, &blA);
    glGenTextures(1, &blB);
    glBindTexture(0x0DE1, blA);
    glTexImage2D(0x0DE1, 0, 0x8058, 1024, 1024, 0, 0x1908, 0x1401, nullptr);
    glBindTexture(0x0DE1, blB);
    glTexImage2D(0x0DE1, 0, 0x8058, 1024, 1024, 0, 0x1908, 0x1401, nullptr);
    glGenFramebuffers(1, &blFA);
    glGenFramebuffers(1, &blFB);
    glBindFramebuffer(0x8CA9, blFA);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, blA, 0);
    glBindFramebuffer(0x8CA9, blFB);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, blB, 0);
    glBindFramebuffer(0x8CA9, blFA);
    glClearColor(1, 1, 1, 1);
    glClear(0x00004000);
    glBindFramebuffer(0x8CA8, blFA);
    glBindFramebuffer(0x8CA9, blFB);
    for (int i = 0; i < 600; ++i)
        glBlitFramebuffer(0, 0, 1024, 1024, 0, 0, 1024, 1024, 0x00004000, 0x2600);
    glBindFramebuffer(0x8CA8, 0);
    glBindFramebuffer(0x8CA9, 0);

    // Frame 1: nằm ở sourceY=16 (dùng SKIP_ROWS).
    GLuint frameTex = MakeFrameTexture(0, 1, strip, 16);
    // Đẩy vùng staged lên GPU ngay (giống lần flush stretch trước draw).
    ctx.FlushAllTextureStaging();

    // Sampler object đúng MC render pass: min NEAREST_MIPMAP_LINEAR (0x2702),
    // mag NEAREST (0x2600), clamp-to-edge.
    GLuint sampler = 0;
    glGenSamplers(1, &sampler);
    glSamplerParameteri(sampler, 0x2801, 0x2702);
    glSamplerParameteri(sampler, 0x2800, 0x2600);
    glSamplerParameteri(sampler, 0x2802, 0x812F);
    glSamplerParameteri(sampler, 0x2803, 0x812F);

    // UBO: identity Projection, SpriteMatrix phủ [0,1]→[-1,1], padding 0, MipMapLevel 0.
    float ubo[36] = {0};
    // ProjectionMatrix (column-major identity)
    ubo[0] = 1; ubo[5] = 1; ubo[10] = 1; ubo[15] = 1;
    // SpriteMatrix: scale 2, translate -1 (column-major)
    ubo[16] = 2; ubo[21] = 2; ubo[26] = 1; ubo[31] = 1;
    ubo[28] = -1; ubo[29] = -1;
    // UPadding=0, VPadding=0, MipMapLevel=0
    GLuint uboBuf = 0;
    glGenBuffers(1, &uboBuf);
    glBindBuffer(0x8A11 /*UNIFORM_BUFFER*/, uboBuf);
    glBufferData(0x8A11, sizeof(ubo), ubo, 0x88E4);

    // ---- Draw blit CurrentSprite=frameTex vào atlas, đọc pixel atlas ----
    auto drawBlit = [&](GLuint spriteTex, GLuint prog) {
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, atlas, 0);
        glViewport(0, 0, 64, 64);
        glDisable(0x0B71);
        glDisable(0x0BE2);
        glClearColor(0, 0, 0, 0);
        glClear(0x00004000);
        glUseProgram(prog);
        GLuint bi = glGetUniformBlockIndex(prog, "SpriteAnimationInfo");
        glUniformBlockBinding(prog, bi, 0);
        glBindBufferBase(0x8A11, 0, uboBuf);
        glActiveTexture(0x84C0);
        glBindTexture(0x0DE1, spriteTex);
        glBindSampler(0, sampler);
        glDrawArrays(0x0004, 0, 6);
        glBindSampler(0, 0);
        glBindFramebuffer(0x8CA8, fbo);
        unsigned char px[4] = {0, 0, 0, 0};
        glReadPixels(32, 32, 1, 1, 0x1908, 0x1401, px);
        return std::vector<unsigned char>(px, px + 4);
    };

    // 1. Probe GPU frame texture SAU upload (stage flush khi draw blit bắt đầu).
    {
        auto px = drawBlit(frameTex, progBlit);
        auto pr = ProbeTex(ctx, frameTex);
        printf("[blit] atlas=(%u,%u,%u,%u) frameTex gpunz=%zu/%zu px0=(%u,%u,%u,%u) err=%d\n",
               px[0], px[1], px[2], px[3], pr.nz, pr.tot, pr.p0[0], pr.p0[1], pr.p0[2],
               pr.p0[3], glGetError());
        TGLMT_CHECK(pr.tot && pr.nz == pr.tot, "frameTex GPU có data (không zero)");
        TGLMT_CHECK(Near(px[0], 0) && Near(px[1], 255) && Near(px[2], 0),
                    "blit đọc frame1 xanh lá vào atlas");
    }

    // 2. Probe khi ép flush trước khi tạo sampler/draw (không phụ thuộc flush trong draw).
    {
        ctx.FlushAllTextureStaging();
        auto pr = ProbeTex(ctx, frameTex);
        printf("[preflush] frameTex gpunz=%zu/%zu px0=(%u,%u,%u,%u)\n", pr.nz, pr.tot,
               pr.p0[0], pr.p0[1], pr.p0[2], pr.p0[3]);
        TGLMT_CHECK(pr.tot && pr.nz == pr.tot, "frameTex có data sau FlushAllTextureStaging");
    }

    // 3. Interpolate: CurrentSprite=frame1 (xanh lá), NextSprite=frame2 (xanh dương).
    {
        GLuint frameTex2 = MakeFrameTexture(0, 2, strip, 16);
        auto pr2 = ProbeTex(ctx, frameTex2);
        printf("[frame2] gpunz=%zu/%zu\n", pr2.nz, pr2.tot);
        TGLMT_CHECK(pr2.tot && pr2.nz == pr2.tot, "frameTex2 có data");
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, atlas, 0);
        glViewport(0, 0, 64, 64);
        glDisable(0x0B71);
        glDisable(0x0BE2);
        glClearColor(0, 0, 0, 0);
        glClear(0x00004000);
        glUseProgram(progInterp);
        GLuint bi = glGetUniformBlockIndex(progInterp, "SpriteAnimationInfo");
        glUniformBlockBinding(progInterp, bi, 0);
        glBindBufferBase(0x8A11, 0, uboBuf);
        glActiveTexture(0x84C0);
        glBindTexture(0x0DE1, frameTex);
        glActiveTexture(0x84C1);
        glBindTexture(0x0DE1, frameTex2);
        // fAnimationProgress = (gl_VertexID>>3)/1000 = 0 cho 6 đỉnh đầu → màu current.
        glBindSampler(0, sampler);
        glBindSampler(1, sampler);
        glDrawArrays(0x0004, 0, 6);
        glBindSampler(0, 0);
        glBindSampler(1, 0);
        glBindFramebuffer(0x8CA8, fbo);
        unsigned char px[4] = {0, 0, 0, 0};
        glReadPixels(32, 32, 1, 1, 0x1908, 0x1401, px);
        printf("[interp] atlas=(%u,%u,%u,%u) err=%d\n", px[0], px[1], px[2], px[3],
               glGetError());
        TGLMT_CHECK(Near(px[1], 255) && Near(px[0], 0) && Near(px[2], 0),
                    "interpolate đọc CurrentSprite/NextSprite đúng");
        glDeleteTextures(1, &frameTex2);
    }

    // 4. Đọc lại GPU atlas vùng pixel vừa blit (tex 1 level, RT).
    {
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        auto pa = ProbeTex(ctx, atlas);
        printf("[atlas-probe] gpunz=%zu/%zu\n", pa.nz, pa.tot);
        TGLMT_CHECK(pa.nz > 0, "atlas GPU có nội dung sau blit");
    }

    glDeleteBuffers(1, &uboBuf);
    glDeleteSamplers(1, &sampler);
    glDeleteTextures(1, &frameTex);
    glDeleteTextures(1, &atlas);
    glDeleteFramebuffers(1, &fbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteFramebuffers(1, &blFA);
    glDeleteFramebuffers(1, &blFB);
    glDeleteTextures(1, &blA);
    glDeleteTextures(1, &blB);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
