// test_pool_stamp_texture_guard_apple.cpp — Hồi quy texture chớp tắt còn
// lại sau fix stride (logTGLMT latestlog 5653 dòng: noPipe=0 nhưng
// texWait=5, bufRot=2968 trong 1500 frame):
//  A. Pool buffer: phiên 2026-12-11 (3) đã đóng dấu usedGen tại điểm bind
//     cho VERTEX buffer, nhưng đường INDEX fast-path (ibOwned = bo.gpu) và
//     bind SSBO/atomic vẫn không đóng dấu → FlushBufferStaging thấy slot
//     "rảnh" (usedGen cũ) và ghi đè dữ liệu mà CB đang bay còn đọc →
//     draw đọc index rác/nửa cũ nửa mới → hình chớp/xé theo frame.
//     Test: commit 1 CB sau BufferData (đẩy cbCommitted lên, usedGen của
//     flush cũ lệch), draw indexed, usedGen của slot EBO phải bằng
//     cbCommitted+1 tại thời điểm bind.
//  B. Texture: guard in-flight (lastReadGen==waitGen → FlushPendingEncoder
//     + CommitAndWait) chỉ có ở FlushTextureStaging (level 0 staged).
//     Đường tức thì level>0 (glTexSubImage2D ghi thẳng GPU) bỏ qua guard
//     → replaceRegion đổi nội dung texture mà CB đã commit còn đang
//     sample → chớp. Test: sample texture (đặt lastReadGen), commit
//     encoder, TexSubImage level 1 — texWaitStall phải tăng.
//     (2026-12-13: guard chuyển sang so CB-gen thật lastReadGen>cbCompleted
//     + chờ có mục tiêu; test ép cbCompleted=0 để mô phỏng đang bay.)
//  A2. Gen dự đoán lúc bind lệch khi có commit xen giữa bind và encoder
//     commit → slot bị tái dùng sớm. Test: bind, commit compute CB xen,
//     flush encoder — usedGen phải bằng gen thật của encoder CB.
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

GLuint CompileShader(GLenum t, const char* s) {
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

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "out vec2 vUv;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); vUv = Position.xy * 0.5 + 0.5; }\n";
const char* kFSRed =
    "#version 330 core\n"
    "in vec2 vUv;\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = vec4(1.0, 0.0, 0.0, 1.0) + vec4(vUv * 0.0, 0.0, 0.0); }\n";
const char* kFSSamp =
    "#version 330 core\n"
    "uniform sampler2D sTex;\n"
    "in vec2 vUv;\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = texture(sTex, vUv); }\n";

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_pool_stamp_texture_guard_apple SKIP: no MTL device\n");
        return 77;
    }

    auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được render target 64x64");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    GLuint vs = CompileShader(0x8B31, kVS);
    GLuint fsRed = CompileShader(0x8B30, kFSRed);
    GLuint fsSamp = CompileShader(0x8B30, kFSSamp);
    TGLMT_CHECK(vs && fsRed && fsSamp, "shader compile PASS");
    if (!vs || !fsRed || !fsSamp) return TGLMT_RESULT;

    auto linkProg = [&](GLuint fs) -> GLuint {
        GLuint p = glCreateProgram();
        glAttachShader(p, vs);
        glAttachShader(p, fs);
        glLinkProgram(p);
        GLint linked = 0;
        glGetProgramiv(p, 0x8B82, &linked);
        if (linked != GL_TRUE) {
            char buf[2048] = {0};
            glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
            printf("link fail: %s\n", buf);
            return 0;
        }
        return p;
    };
    GLuint progRed = linkProg(fsRed);
    GLuint progSamp = linkProg(fsSamp);
    TGLMT_CHECK(progRed && progSamp, "link PASS");
    if (!progRed || !progSamp) return TGLMT_RESULT;

    // Quad: pos 3f, stride 12.
    const float verts[4][3] = {{-0.9f, -0.9f, 0}, {0.9f, -0.9f, 0}, {-0.9f, 0.9f, 0}, {0.9f, 0.9f, 0}};
    const uint16_t idx[6] = {0, 1, 2, 2, 1, 3};
    GLuint vbo = 0, ebo = 0, vao = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(verts), verts, 0x88E4);
    glGenBuffers(1, &ebo);
    glBindBuffer(0x8893, ebo);
    glBufferData(0x8893, sizeof(idx), idx, 0x88E4);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glBindBuffer(0x8892, vbo);
    glBindBuffer(0x8893, ebo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, 0x1406, GL_FALSE, 12, (const void*)0);

    glUseProgram(progRed);
    glViewport(0, 0, 64, 64);
    glClearColor(0, 0, 0, 1);

    // Ép nhánh xoay pool một cách xác định: giả lập "GPU còn CB đang bay"
    // bằng cách giữ cbCompleted=0 trong khi cbCommitted>=1 (không phụ thuộc
    // tốc độ GPU thật của máy test). Ghi EBO mới → flush xoay sang pool slot
    // và đóng dấu usedGen theo mốc flush; sau đó commit thêm CB, indexed
    // draw bind phải đóng dấu lại theo mốc bind.
    glClear(0x4000);
    glDrawArrays(0x0004, 0, 3);
    ctx.FlushPendingEncoder(); // commit NoWait: cbCommitted++, waitGen giữ nguyên
    ctx.cbCompleted->store(0); // ép GpuBusy() = true cho nhánh pool
    glBufferSubData(0x8893, (GLsizeiptr)0, (GLsizeiptr)sizeof(idx), idx); // staged, flush ở draw kế

    // ---- A: indexed draw phải đóng dấu pool slot EBO ----
    glDrawArrays(0x0004, 0, 3); // kích hoạt FlushBufferStaging → EBO xoay vào pool
    ctx.FlushPendingEncoder();  // thêm 1 CB đã commit sau mốc flush
    glDrawElements(0x0004, 6, 0x1403, (const void*)0);
    {
        auto bit = ctx.buffers.find(ebo);
        TGLMT_CHECK(bit != ctx.buffers.end() && bit->second.gpu,
                    "EBO có GPU buffer sau indexed draw (fast-path)");
        uint64_t slotGen = 0;
        bool found = false;
        if (bit != ctx.buffers.end()) {
            for (auto& sl : bit->second.pool) {
                if (sl.buf && sl.buf == bit->second.gpu) {
                    slotGen = sl.usedGen;
                    found = true;
                }
            }
        }
        const uint64_t expect = ctx.cbCommitted->load(std::memory_order_relaxed) + 1;
        char msg[192];
        snprintf(msg, sizeof(msg),
                 "slot EBO đóng dấu usedGen==cbCommitted+1 tại bind (slot=%llu kỳ vọng=%llu found=%d)",
                 (unsigned long long)slotGen, (unsigned long long)expect, (int)found);
        TGLMT_CHECK(found && slotGen == expect, msg);
    }
    ctx.cbCompleted->store(ctx.cbCommitted->load(std::memory_order_relaxed)); // khôi phục
    ctx.FlushPendingEncoder();

    // ---- A2: commit xen giữa bind và encoder-commit phải được đóng lại
    // bằng gen THẬT ở FlushPendingEncoder (gen dự đoán lúc bind lệch 1) ----
    {
        glDrawElements(0x0004, 6, 0x1403, (const void*)0); // bind: stamp dự đoán
        auto ce = ctx.device->makeComputeEncoder();        // commit xen (CB khác)
        TGLMT_CHECK(ce != nullptr, "tạo được compute encoder xen");
        if (ce) ce->endAndCommit();
        ctx.FlushPendingEncoder(); // encoder commit SAU compute CB
        auto bit = ctx.buffers.find(ebo);
        uint64_t slotGen = 0;
        bool found = false;
        if (bit != ctx.buffers.end()) {
            for (auto& sl : bit->second.pool) {
                if (sl.buf && sl.buf == bit->second.gpu) {
                    slotGen = sl.usedGen;
                    found = true;
                }
            }
        }
        const uint64_t actual = ctx.cbCommitted->load(std::memory_order_relaxed);
        char msg[192];
        snprintf(msg, sizeof(msg),
                 "slot EBO đóng lại bằng gen CB thật sau commit xen (slot=%llu thật=%llu found=%d)",
                 (unsigned long long)slotGen, (unsigned long long)actual, (int)found);
        TGLMT_CHECK(found && slotGen == actual, msg);
    }

    // ---- B: TexSubImage level>0 lên texture đang bay phải qua guard ----
    // Texture 64x64 RGBA8 + level 1 (GPU mip chain).
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    std::vector<uint8_t> px(64 * 64 * 4, 200);
    glTexImage2D(0x0DE1, 0, 0x8058 /*RGBA8*/, 64, 64, 0, 0x1908, 0x1401, px.data());
    std::vector<uint8_t> px1(32 * 32 * 4, 120);
    glTexImage2D(0x0DE1, 1, 0x8058, 32, 32, 0, 0x1908, 0x1401, px1.data());
    glTexParameteri(0x0DE1, 0x2801, 0x2601);
    glTexParameteri(0x0DE1, 0x2800, 0x2601);

    glUseProgram(progSamp);
    glDrawElements(0x0004, 6, 0x1403, (const void*)0); // sample: đóng dấu CB-gen đọc
    ctx.FlushPendingEncoder();                        // CB đã commit (restamp gen thật)
    // Ép trạng thái "CB đọc chưa execute xong" xác định (GPU Mac nhanh có
    // thể đã chạy xong CB thật): guard so lastReadGen > cbCompleted.
    ctx.cbCompleted->store(0);

    const uint64_t stallBefore = ctx.appleStats.texWaitStall;
    std::vector<uint8_t> patch(32 * 32 * 4, 55);
    glBindTexture(0x0DE1, tex);
    glTexSubImage2D(0x0DE1, 1, 0, 0, 32, 32, 0x1908, 0x1401, patch.data()); // level>0 tức thì
    {
        char msg[160];
        snprintf(msg, sizeof(msg),
                 "TexSubImage level>0 lên texture in-flight qua guard chờ GPU (delta=%llu)",
                 (unsigned long long)(ctx.appleStats.texWaitStall - stallBefore));
        TGLMT_CHECK(ctx.appleStats.texWaitStall > stallBefore, msg);
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
