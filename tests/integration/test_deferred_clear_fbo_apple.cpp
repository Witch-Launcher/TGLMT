// test_deferred_clear_fbo_apple.cpp — Hai lỗ hổng clear liên quan triệu
// chứng "nước/tảo ẩn hiện + ám màu theo clear gần nhất":
//
//  D2 (chạy trước, chỉ cần FBO): glClear bỏ qua glColorMask.
//     Spec: clear màu tôn trọng color mask từng kênh. Code cũ: loadAction
//     Clear ghi cả 4 kênh bất kể mask → mask tắt kênh R mà vẫn clear ⇒
//     đỏ bị xoá thành 0 (chữ trắng → cyan; vùng clear mất đỏ). Assert:
//     mask=(0,1,1,1) thì R được giữ nguyên; mask=(0,0,0,0) thì toàn bộ
//     pixel giữ nguyên (spec-exact). Với mask từng phần, bản sửa bảo thủ
//     bỏ qua clear màu thay vì phá kênh đã tắt — test chỉ khẳng định kênh
//     tắt được bảo toàn.
//  D1: deferred clear (fallback khi immediate fail) bị áp lên draw của
//     FBO KHÁC. Ép deferred bằng glClear trên default FB khi chưa có
//     default target (AppleClearNowCore trả false ⇒ deferred FBO=0).
//     Draw kế tiếp vào atlas FBO phải KHÔNG bị clear tím hồng; deferred
//     chỉ được tiêu thụ khi draw vào đúng FBO đích, và phải dùng màu đã
//     snapshot lúc gọi glClear (không phải clearColor hiện tại).
//
// Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 460 core\nlayout(location=0) in vec2 p;\n"
    "void main(){gl_Position=vec4(p,0,1);}\n";
const char* kFSWhite =
    "#version 460 core\nout vec4 c;\nvoid main(){c=vec4(1.0,1.0,1.0,1.0);}\n";

// FBO 64x64 color RGBA8 với data nền (mặc định xanh lá nếu data != null).
GLuint MakeFBO(GLuint& texOut, const unsigned char* data) {
    GLuint tex = 0, fbo = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    // data==nullptr → zeros (buffer tĩnh dùng chung cho mọi lần gọi).
    static thread_local std::vector<unsigned char> zeros(64 * 64 * 4, 0);
    glTexImage2D(0x0DE1, 0, 0x8058, 64, 64, 0, 0x1908, 0x1401, data ? data : zeros.data());
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8CA9 /*DRAW*/, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
    texOut = tex;
    return fbo;
}

std::array<unsigned char, 4> ReadPx(GLuint fbo, int x, int y) {
    unsigned char px[4] = {0, 0, 0, 0};
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

GLuint MakeWhiteProg(GLuint& vaoOut) {
    GLuint v = glCreateShader(0x8B31), f = glCreateShader(0x8B30);
    glShaderSource(v, 1, &kVS, nullptr);
    glShaderSource(f, 1, &kFSWhite, nullptr);
    glCompileShader(v);
    glCompileShader(f);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glLinkProgram(p);
    // Tam giác nhỏ ở góc dưới-trái NDC (để lộ pixel nền phía đối diện).
    float tri[6] = {-1, -1, -0.75f, -1, -1, -0.75f};
    glGenVertexArrays(1, &vaoOut);
    glBindVertexArray(vaoOut);
    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(tri), tri, 0x88E4);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406, GL_FALSE, 8, (const void*)0);
    return p;
}

bool Near(unsigned char v, unsigned char e) { return v + 4 >= e && v >= 0 && (int)v <= (int)e + 4; }

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_deferred_clear_fbo_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }
    // LƯU Ý: chưa đặt default render target — D1 dựa vào điều này để ép
    // đường deferred. Không gọi setDefaultRenderTarget trước D2/D1-glClear.

    // ---------- D2: glClear tôn trọng glColorMask ----------
    {
        GLuint tex = 0;
        GLuint fbo = MakeFBO(tex, nullptr);
        TGLMT_CHECK(glCheckFramebufferStatus(0x8CA9) == 0x8CD5, "D2 fbo complete");
        glBindFramebuffer(0x8CA9, fbo);
        glClearColor(1, 0, 0, 1);
        glClear(0x00004000u /*COLOR*/);
        auto px = ReadPx(fbo, 32, 32);
        TGLMT_CHECK(px[0] > 250 && px[1] < 5 && px[2] < 5, "D2 nền đỏ sau clear mask đủ");

        // Mask tắt R: clear (0,1,1,1) KHÔNG được xoá kênh R.
        glColorMask(GL_FALSE, GL_TRUE, GL_TRUE, GL_TRUE);
        glClearColor(0, 1, 1, 1);
        glClear(0x00004000u);
        px = ReadPx(fbo, 32, 32);
        printf("[D2] mask R-off clear cyan: px=(%u,%u,%u,%u)\n", px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(px[0] > 250,
                    "glClear tôn trọng ColorMask: kênh R tắt phải giữ 255 (trước fix: R=0)");

        // Mask tắt toàn bộ: pixel giữ nguyên tuyệt đối (spec-exact).
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glClearColor(0, 1, 0, 1);
        glClear(0x00004000u);
        px = ReadPx(fbo, 32, 32);
        printf("[D2] mask all-off clear green: px=(%u,%u,%u,%u)\n", px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(px[0] > 250 && px[1] < 5 && px[2] < 5,
                    "ColorMask all-off: glClear không ghi kênh nào (trước fix: thành xanh lá)");
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    // ---------- D1: deferred clear không áp lên FBO khác ----------
    {
        // Ép deferred: default FB chưa có target ⇒ AppleClearNow fail.
        glBindFramebuffer(0x8CA9 /*DRAW*/, 0);
        glClearColor(1, 0, 1, 1); // tím hồng: màu "độc" để nhận diện
        glClear(0x00004000u);
        TGLMT_CHECK(ctx.applePendingClear && ctx.appleClearFBO == 0,
                    "D1 đã vào deferred với đích FBO=0 (tiền điều kiện; nếu sai, immediate đã chạy)");
        TGLMT_CHECK(ctx.device->defaultRenderTarget() == nullptr,
                    "D1 default target đang null (tiền điều kiện ép deferred)");

        auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
        TGLMT_CHECK(target != nullptr, "D1 tạo default target 64x64");
        if (!target) return TGLMT_RESULT;
        ctx.device->setDefaultRenderTarget(target);

        // Atlas FBO nền xanh lá; draw 1 tam giác trắng nhỏ ở góc.
        std::vector<unsigned char> green(64 * 64 * 4);
        for (size_t i = 0; i + 3 < green.size(); i += 4) {
            green[i] = 0; green[i + 1] = 255; green[i + 2] = 0; green[i + 3] = 255;
        }
        GLuint atlasTex = 0;
        GLuint atlasFbo = MakeFBO(atlasTex, green.data());
        GLuint vao = 0;
        GLuint prog = MakeWhiteProg(vao);
        GLint linked = 0;
        glGetProgramiv(prog, 0x8B82, &linked);
        TGLMT_CHECK(linked != 0, "D1 link prog trắng");

        glBindFramebuffer(0x8CA9, atlasFbo);
        glUseProgram(prog);
        glViewport(0, 0, 64, 64);
        glDisable(0x0B71 /*DEPTH_TEST*/);
        glDrawArrays(0x0004, 0, 3); // encoder đầu tiên tiêu thụ deferred (nếu sai đích)
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();

        auto px = ReadPx(atlasFbo, 60, 60);
        printf("[D1] atlas(60,60) px=(%u,%u,%u,%u) pending=%d clearFbo=%u\n", px[0], px[1],
               px[2], px[3], (int)ctx.applePendingClear, ctx.appleClearFBO);
        TGLMT_CHECK(Near(px[1], 255) && Near(px[0], 0) && Near(px[2], 0),
                    "deferred clear FBO khác KHÔNG wipe atlas (trước fix: (255,0,255) tím hồng)");

        // Đổi clearColor SAU khi deferred đã ghi; draw vào đúng FBO=0 phải
        // dùng màu snapshot lúc glClear (tím hồng), không phải xanh lá hiện tại.
        glClearColor(0, 1, 0, 1);
        glBindFramebuffer(0x8CA9, 0);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        TGLMT_CHECK(!ctx.applePendingClear, "deferred được tiêu thụ ở đúng FBO đích");

        glBindFramebuffer(0x8CA8 /*READ*/, 0);
        unsigned char dpx[4] = {0, 0, 0, 0};
        glReadPixels(60, 60, 1, 1, 0x1908, 0x1401, dpx);
        printf("[D1] default(60,60) px=(%u,%u,%u,%u)\n", dpx[0], dpx[1], dpx[2], dpx[3]);
        TGLMT_CHECK(Near(dpx[0], 255) && Near(dpx[2], 255) && Near(dpx[1], 0),
                    "deferred dùng clearColor snapshot lúc glClear (tím hồng, không phải xanh hiện tại)");

        glDeleteFramebuffers(1, &atlasFbo);
        glDeleteTextures(1, &atlasTex);
        glDeleteProgram(prog);
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
