// test_ring_rebind_apple.cpp — Lỗ hổng lifetime ring còn sót sau fix
// guard "<" (phiên 11): đường gen-hit/memcmp-hit của plain-uniform bind
// lại region ring CŨ mà không đóng dấu lại ringUsedGen. Guard reset ở
// NextFrame chỉ biết mốc lúc RingAlloc đầu tiên; nếu có commit xen giữa
// alloc và batch chứa lần bind sau (gen-hit), reader gen thật >= mốc+2
// trong khi guard cho reset khi completed == mốc+1 ⇒ upload sau ghi đè
// vùng mà CB chưa chạy xong vẫn đọc ⇒ FS đọc dữ liệu của draw khác
// (triệu chứng: nhân màu lạ toàn khung trên A11, Mac nhanh thì khó dính).
//
// Kịch bản xác định (không phụ thuộc tốc độ GPU):
//  A1: draw prog A (tint trắng) vào FBO_A — alloc ring slot0, commit CB1.
//  A2: draw A lần nữa KHÔNG set uniform (gen-hit, bind lại region cũ
//      vào batch2 chưa commit).
//  Ép cbCompleted = mốc_alloc + 1 (CB1 xong, CB2 chưa xong theo counter).
//  NextFrame ×16 quay vòng slot: guard không được reset cursor.
//  B:  draw prog B (tint đỏ, cùng cỡ uniform) vào FBO_B — nếu cursor bị
//      reset sớm, upload của B ghi đè region FS của A.
//  Assert: FBO_A vẫn trắng (trước fix: đỏ do đọc phải bytes của B).
//
// Cần MTL device → SKIP (77) ở Null.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <array>
#include <cstdio>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 460 core\n"
    "layout(location=0) in vec2 p;\n"
    "uniform mat4 ModelViewMatrix;\n"
    "uniform mat4 ProjectionMatrix;\n"
    "void main(){gl_Position = ProjectionMatrix * ModelViewMatrix * vec4(p,0,1);}\n";
const char* kFSWhite =
    "#version 460 core\n"
    "uniform vec4 Tint;\n"
    "layout(location=0) out vec4 c;\n"
    "void main(){c = Tint;}\n";
const char* kFSRed =
    "#version 460 core\n"
    "uniform vec4 Tint;\n"
    "layout(location=0) out vec4 c;\n"
    "void main(){c = Tint;}\n";

GLuint MakeProg(const char* fsSrc, const float tint[4]) {
    GLuint v = glCreateShader(0x8B31), f = glCreateShader(0x8B30);
    glShaderSource(v, 1, &kVS, nullptr);
    glShaderSource(f, 1, &fsSrc, nullptr);
    glCompileShader(v);
    glCompileShader(f);
    GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "p");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char buf[1024] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("link fail: %s\n", buf);
        return 0;
    }
    glUseProgram(p);
    const float I[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    glUniformMatrix4fv(glGetUniformLocation(p, "ModelViewMatrix"), 1, GL_FALSE, I);
    glUniformMatrix4fv(glGetUniformLocation(p, "ProjectionMatrix"), 1, GL_FALSE, I);
    GLint tintLoc = glGetUniformLocation(p, "Tint");
    glUniform4f(tintLoc, tint[0], tint[1], tint[2], tint[3]);
    return p;
}

GLuint MakeFBO() {
    GLuint tex = 0, fbo = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexImage2D(0x0DE1, 0, 0x8058, 64, 64, 0, 0x1908, 0x1401, nullptr);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8CA9, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
    return fbo;
}

std::array<unsigned char, 4> ReadPx(GLuint fbo, int x, int y) {
    unsigned char px[4] = {0, 0, 0, 0};
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_ring_rebind_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }
    // Tiền điều kiện: frameSeq=0 ⇒ slot ring đầu = slot 0, cursor chưa dùng.
    TGLMT_CHECK(ctx.frameSeq % Context::kRingFrames == 0, "bắt đầu ở slot 0");

    const float white[4] = {1, 1, 1, 1};
    const float red[4] = {1, 0, 0, 1};
    GLuint progA = MakeProg(kFSWhite, white);
    GLuint progB = MakeProg(kFSRed, red);
    TGLMT_CHECK(progA && progB, "link prog A/B");
    if (!progA || !progB) return TGLMT_RESULT;

    GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    float tri[6] = {-1, -1, 3, -1, -1, 3};
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(tri), tri, 0x88E4);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406, GL_FALSE, 8, (const void*)0);

    GLuint fboA = MakeFBO();
    GLuint fboB = MakeFBO();
    glDisable(0x0B71 /*DEPTH_TEST*/);
    glDisable(0x0BD0 /*BLEND*/);

    // A1: alloc + upload, commit CB1.
    glBindFramebuffer(0x8CA9, fboA);
    glViewport(0, 0, 64, 64);
    glUseProgram(progA);
    glDrawArrays(0x0004, 0, 3);
    ctx.FlushPendingEncoder();
    const uint64_t recorded = ctx.ringUsedGen[0];
    const uint64_t committed1 = ctx.cbCommitted->load(std::memory_order_relaxed);
    printf("[rebind] recorded=%llu committed1=%llu\n", (unsigned long long)recorded,
           (unsigned long long)committed1);
    TGLMT_CHECK(ctx.uniformCache.valid && ctx.uniformCache.prog == progA,
                "gen-cache đã chứa prog A sau A1 (tiền điều kiện gen-hit)");

    // A2: gen-hit bind lại region cũ (không set uniform, không flush trước).
    // Chuyển FBO đích qua BindFramebuffer không flush encoder đang mở ở
    // đường này? (Flush diễn ra trong draw khi target đổi — encoder mới vẫn
    // dùng gen-cache.) Ta vẽ lại vào FBO_A để xác định vùng đọc.
    glDrawArrays(0x0004, 0, 3);
    TGLMT_CHECK(ctx.pendingEncoder != nullptr, "batch2 đang mở sau A2 (tiền điều kiện)");

    // Commit xen giữa: compute CB commit + "hoàn tất" (completed đuổi kịp
    // mọi mốc đã restamp) trong khi batch chứa A2 vẫn chưa commit. Đây là
    // cửa sổ mà cả mốc-alloc lẫn restamp-at-commit đều không cứu được —
    // chỉ rào pendingRingRefs (slot đang có batch chưa commit tham chiếu)
    // mới chặn reset đúng.
    {
        auto ce = ctx.device->makeComputeEncoder();
        TGLMT_CHECK(ce != nullptr, "tạo được compute encoder xen");
        if (ce) ce->endAndCommit();
    }
    const uint64_t committedX = ctx.cbCommitted->load(std::memory_order_relaxed);
    ctx.cbCompleted->store(committedX); // mọi CB đã commit đều "xong"
    printf("[rebind] sau commit xen committed=%llu\n", (unsigned long long)committedX);

    // Quay vòng slot: điểm reset cursor bị xét đúng 1 lần cho slot 0.
    for (size_t i = 0; i < Context::kRingFrames; ++i) ctx.NextFrame();
    ctx.cbCompleted->store(committedX); // NextFrame không đổi counter; giữ tường minh

    // B: cùng cỡ uniform — nếu cursor bị reset oan, upload B bắt đầu ở
    // offset 0 và ghi đè region FS của A (offset 256).
    glBindFramebuffer(0x8CA9, fboB);
    glUseProgram(progB);
    glDrawArrays(0x0004, 0, 3);

    ctx.FlushPendingEncoder();
    ctx.CommitAndWait();
    ctx.cbCompleted->store(ctx.cbCommitted->load(std::memory_order_relaxed));

    auto pxA = ReadPx(fboA, 32, 32);
    printf("[rebind] A=(%u,%u,%u,%u) kỳ vọng trắng (255,255,255,255)\n", pxA[0], pxA[1], pxA[2],
           pxA[3]);
    TGLMT_CHECK(pxA[0] > 250 && pxA[1] > 250 && pxA[2] > 250,
                "A2 đọc đúng region của A (trước fix: bị B ghi đè thành đỏ)");
    auto pxB = ReadPx(fboB, 32, 32);
    TGLMT_CHECK(pxB[0] > 250 && pxB[1] < 5 && pxB[2] < 5, "B vẽ đỏ đúng (đối chứng)");

    glDeleteFramebuffers(1, &fboA);
    glDeleteFramebuffers(1, &fboB);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
