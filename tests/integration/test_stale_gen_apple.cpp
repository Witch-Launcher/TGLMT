// test_stale_gen_apple.cpp — Hồi quy các đường ghi làm thay đổi nội dung
// buffer/texture nhưng không tăng contentGen / không đóng dấu restamp,
// khiến cache theo gen (expanded/index-rewrite/TexBuffer) trả dữ liệu cũ:
//
//  A. glClearBufferData không tăng contentGen (trước fix: gen đứng yên).
//  B. glClearNamedBufferData không tăng contentGen.
//  C. Persistent-map + glFlushMappedBufferRange không tăng contentGen —
//     ghi qua con trỏ map sau đó không bao giờ hết hạn cache theo gen.
//  D. FlushBufferStaging xoay pool slot: slot mới nhận usedGen dự đoán
//     nhưng KHÔNG vào pendingPoolStamps → batch commit không restamp nổi,
//     guard tái dùng slot có thể tưởng slot đã xong sớm (R3).
//     Assert: sau khi xoay, pendingPoolStamps có entry trỏ đúng slot gpu
//     hiện tại của buffer.
//  F. glInvalidateTexImage(level 1) không được biến nội dung level 0 thành
//     undefined: draw nhỏ vào level 0 (encoder load) không được DontCare
//     hoá cả level 0 — pixel xa vùng vẽ giữ nguyên màu cũ.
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

std::array<unsigned char, 4> ReadPx(GLuint fbo, GLuint tex, GLint level, int x, int y) {
    glBindFramebuffer(0x8CA9 /*DRAW*/, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, level);
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    unsigned char px[4] = {0, 0, 0, 0};
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

uint64_t BufGen(Context& c, GLuint id) {
    auto it = c.buffers.find(id);
    return it == c.buffers.end() ? UINT64_MAX : it->second.contentGen;
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_stale_gen_apple SKIP: no MTL device\n");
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

    // ---- Ca A/B: ClearBufferData(+) tăng contentGen ----
    {
        GLuint buf = 0;
        glGenBuffers(1, &buf);
        glBindBuffer(0x8892, buf);
        std::vector<unsigned char> data(256, 0x11);
        glBufferData(0x8892, (GLsizeiptr)data.size(), data.data(), 0x88E4);
        ctx.CommitAndWait();

        uint32_t pattern = 0xAABBCCDDu;
        uint64_t g0 = BufGen(ctx, buf);
        glClearBufferData(0x8892, 0x8236 /*R32UI*/, 0x1908, 0x1405, &pattern);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "A: ClearBufferData không lỗi");
        uint64_t g1 = BufGen(ctx, buf);
        printf("[staleA] gen %llu -> %llu\n", (unsigned long long)g0,
               (unsigned long long)g1);
        TGLMT_CHECK(g1 > g0, "A: ClearBufferData tăng contentGen (trước fix: đứng yên)");

        g0 = BufGen(ctx, buf);
        glClearNamedBufferData(buf, 0x8236, 0x1908, 0x1405, &pattern);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "B: ClearNamedBufferData không lỗi");
        g1 = BufGen(ctx, buf);
        printf("[staleB] gen %llu -> %llu\n", (unsigned long long)g0,
               (unsigned long long)g1);
        TGLMT_CHECK(g1 > g0, "B: ClearNamedBufferData tăng contentGen (trước fix: đứng yên)");
        glDeleteBuffers(1, &buf);
    }

    // ---- Ca C: persistent map + FlushMappedBufferRange tăng contentGen ----
    {
        GLuint buf = 0;
        glGenBuffers(1, &buf);
        glBindBuffer(0x8892, buf);
        // DYNAMIC_STORAGE 0x0100 | MAP_WRITE 0x0002 | PERSISTENT 0x0040 | COHERENT 0x0080
        glBufferStorage(0x8892, 256, nullptr, 0x0100 | 0x0002 | 0x0040 | 0x0080);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "C: BufferStorage persistent không lỗi");
        void* p = glMapBufferRange(0x8892, 0, 256,
                                   0x0002 | 0x0040 | 0x0010 /*FLUSH_EXPLICIT*/);
        TGLMT_CHECK(p != nullptr, "C: MapBufferRange persistent lấy được con trỏ");
        if (p) {
            memset(p, 0x5A, 256);
            uint64_t g0 = BufGen(ctx, buf);
            glFlushMappedBufferRange(0x8892, 0, 256);
            TGLMT_CHECK(glGetError() == GL_NO_ERROR, "C: FlushMappedBufferRange không lỗi");
            uint64_t g1 = BufGen(ctx, buf);
            printf("[staleC] gen %llu -> %llu\n", (unsigned long long)g0,
                   (unsigned long long)g1);
            TGLMT_CHECK(g1 > g0,
                        "C: FlushMappedBufferRange tăng contentGen (trước fix: đứng yên)");
            glUnmapBuffer(0x8892);
        }
        glDeleteBuffers(1, &buf);
    }

    // ---- Ca D: slot xoay phải có pending stamp để batch-commit restamp ----
    {
        // Draw đỏ dùng vbo (encoder mở, vbo vào pendingUsedBuffers).
        GLuint tex = 0;
        glCreateTextures(0x0DE1, 1, &tex);
        glTextureStorage2D(tex, 1, 0x8058, 64, 64);
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        glUseProgram(progRed);
        glViewport(0, 0, 64, 64);
        glBindVertexArray(vao);
        glDrawArrays(0x0004, 0, 3);
        TGLMT_CHECK(ctx.pendingEncoder != nullptr,
                    "D: encoder còn mở sau draw dùng vbo (tiền điều kiện)");

        // Ghi staged vào vbo rồi flush tay → phải xoay slot (buffer đang bay).
        float tri2[6] = {-1, -1, 3, -1, -1, 3};
        glBindBuffer(0x8892, vbo); // ca C đã xoá buffer đang bound → binding về 0
        glBufferSubData(0x8892, 0, sizeof(tri2), tri2);
        auto before = ctx.buffers.find(vbo);
        metal::IBuffer* oldGpu = (before != ctx.buffers.end() && before->second.gpu)
                                     ? before->second.gpu.get()
                                     : nullptr;
        ctx.FlushBufferStaging(vbo);
        auto after = ctx.buffers.find(vbo);
        TGLMT_CHECK(after != ctx.buffers.end() && after->second.gpu &&
                        after->second.gpu.get() != oldGpu,
                    "D: flush xoay sang pool slot mới (tiền điều kiện)");
        bool stamped = false;
        metal::IBuffer* curGpu =
            (after != ctx.buffers.end() && after->second.gpu) ? after->second.gpu.get() : nullptr;
        for (auto& pr : ctx.pendingPoolStamps)
            if (pr.first == vbo && pr.second && pr.second.get() == curGpu) stamped = true;
        printf("[staleD] rotated-stamp pending=%d\n", stamped ? 1 : 0);
        TGLMT_CHECK(stamped,
                    "D: slot xoay vào pendingPoolStamps (trước fix: chỉ usedGen dự đoán, không restamp)");

        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    // ---- Ca F (R4): invalidate level 1 không đốt level 0 ----
    {
        GLuint tex = 0;
        glCreateTextures(0x0DE1, 1, &tex);
        glTextureStorage2D(tex, 2, 0x8058, 64, 64);
        GLuint fbo = 0;
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(0x8CA9, fbo);
        glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
        glUseProgram(progGreen);
        glViewport(0, 0, 64, 64);
        glDrawArrays(0x0004, 0, 3); // level0 xanh lá toàn bộ
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();

        while (glGetError() != GL_NO_ERROR) {
        }
        glInvalidateTexImage(tex, 1);
        TGLMT_CHECK(glGetError() == GL_NO_ERROR, "F: InvalidateTexImage(level1) không lỗi");

        // Draw nhỏ vào góc level0: load phải là Load (không DontCare cả level0).
        glBindFramebuffer(0x8CA9, fbo);
        glUseProgram(progRed);
        glViewport(0, 56, 8, 8);
        glDrawArrays(0x0004, 0, 3);
        ctx.FlushPendingEncoder();
        ctx.CommitAndWait();

        auto far = ReadPx(fboRead, tex, 0, 8, 8); // xa vùng vẽ 8x8 ở góc trên-trái GL²
        printf("[staleF] level0(8,8)=(%u,%u,%u,%u)\n", far[0], far[1], far[2], far[3]);
        TGLMT_CHECK(Near(far[0], 0) && Near(far[1], 255) && Near(far[2], 0),
                    "F: level0 giữ xanh lá sau invalidate level1 + draw nhỏ (trước fix R4: DontCare cả texture khi chạy TBDR)");
        glDeleteFramebuffers(1, &fbo);
        glDeleteTextures(1, &tex);
    }

    glDeleteFramebuffers(1, &fboRead);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
