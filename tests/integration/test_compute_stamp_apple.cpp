// test_compute_stamp_apple.cpp — Hồi quy deferred compute không đóng dấu:
// glDispatchCompute (deferred, mặc định) bind SSBO/sampler/image vào
// pendingCompute nhưng không ghi generation stamp và không được
// FlushBufferStaging nhìn thấy. glBufferSubData + flush xen giữa
// dispatch-encode và compute-commit ghi đè TẠI CHỖ dữ liệu mà dispatch
// chưa commit sắp đọc → compute đọc dữ liệu MỚI thay vì dữ liệu tại thời
// điểm dispatch (Voxy smear/blink trên device).
//
// Scenario (xác định, chạy qua PUBLIC GL — không cần internal encoder):
//   1. SSBO in = {100+i}, out = {0}. CommitAndWait → GpuBusy()==false
//      (điều kiện này làm bản chưa fix ghi tại chỗ một cách xác định:
//      pendingCompute chưa commit nên cbCommitted==cbCompleted).
//   2. glDispatchCompute deferred: out[i] = in[i]*2+1, pendingCompute
//      phải còn mở (chưa commit), inBuf phải thuộc
//      pendingComputeUsedBuffers.
//   3. glBufferSubData in = {1000+i} + ctx.FlushBufferStaging(inBuf).
//      Kỳ vọng: flush COMMIT pendingCompute trước, xoay inBuf sang pool
//      slot khác (bo.gpu đổi + bufRotated tăng) thay vì ghi đè tại chỗ.
//   4. CommitAndWait + readback: out phải suy ra từ ORIGINAL
//      (201+2i — nếu bị ghi đè tại chỗ sẽ là 2001+2i), in phải là dữ
//      liệu MỚI (1000+i) trên slot đã xoay.
// Thiếu MTL device → SKIP (77) như test_pool_stamp_texture_guard_apple.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kComputeSrc =
    "#version 460 core\n"
    "layout(local_size_x=8) in;\n"
    "layout(std430,binding=0) buffer B{float v[];};\n"
    "layout(std430,binding=1) buffer W{float w[];};\n"
    "void main(){ uint g=gl_GlobalInvocationID.x; w[g]=v[g]*2.0+1.0; }\n";

GLuint CompileCompute(const char* src) {
    GLuint h = glCreateShader(0x91B9 /*GL_COMPUTE_SHADER*/);
    glShaderSource(h, 1, &src, nullptr);
    glCompileShader(h);
    GLint ok = 0;
    glGetShaderiv(h, 0x8B81 /*GL_COMPILE_STATUS*/, &ok);
    if (!ok) {
        char buf[2048] = {0};
        glGetShaderInfoLog(h, sizeof(buf), nullptr, buf);
        printf("compute compile fail: %s\n", buf);
        return 0;
    }
    return h;
}

} // namespace

int main() {
    Context ctx("apple");
    ctx.opt.computeSync = false; // deferred bắt buộc — env không chi phối test
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_compute_stamp_apple SKIP: no MTL device\n");
        return 77;
    }

    GLuint sh = CompileCompute(kComputeSrc);
    TGLMT_CHECK(sh != 0, "compute shader compile PASS");
    if (!sh) return TGLMT_RESULT;
    GLuint prog = glCreateProgram();
    glAttachShader(prog, sh);
    glLinkProgram(prog);
    GLint linked = 0;
    glGetProgramiv(prog, 0x8B82 /*GL_LINK_STATUS*/, &linked);
    TGLMT_CHECK(linked == GL_TRUE, "compute program link PASS");
    if (linked != GL_TRUE) return TGLMT_RESULT;

    constexpr int kN = 64;
    float orig[kN], newVals[kN], zeros[kN] = {0};
    for (int i = 0; i < kN; ++i) {
        orig[i] = 100.0f + (float)i;
        newVals[i] = 1000.0f + (float)i;
    }
    GLuint inBuf = 0, outBuf = 0;
    glGenBuffers(1, &inBuf);
    glBindBuffer(0x90D2 /*SHADER_STORAGE_BUFFER*/, inBuf);
    glBufferData(0x90D2, sizeof(orig), orig, 0x88E4 /*STATIC_DRAW*/);
    glGenBuffers(1, &outBuf);
    glBindBuffer(0x90D2, outBuf);
    glBufferData(0x90D2, sizeof(zeros), zeros, 0x88E4);
    glBindBufferBase(0x90D2, 0, inBuf);
    glBindBufferBase(0x90D2, 1, outBuf);

    // Quiesce GPU: GpuBusy()==false tại thời điểm dispatch → đường cũ
    // (không thấy pendingCompute) sẽ ghi tại chỗ một cách xác định.
    while (glGetError() != 0) {}
    ctx.CommitAndWait();
    TGLMT_CHECK(!ctx.GpuBusy(), "GPU quiesce sau CommitAndWait (GpuBusy==false)");

    auto iit0 = ctx.buffers.find(inBuf);
    TGLMT_CHECK(iit0 != ctx.buffers.end() && iit0->second.gpu,
                "inBuf có GPU buffer trước dispatch");
    if (iit0 == ctx.buffers.end() || !iit0->second.gpu) return TGLMT_RESULT;
    metal::IBuffer* gpuBefore = iit0->second.gpu.get();
    const uint64_t rotBefore = ctx.appleStats.bufRotated;

    // Deferred dispatch: encode vào pendingCompute, CHƯA commit.
    glUseProgram(prog);
    glDispatchCompute(8, 1, 1); // 8 group x 8 thread = 64 phần tử
    TGLMT_CHECK(glGetError() == 0, "glDispatchCompute không sinh GL error");
    TGLMT_CHECK(ctx.pendingCompute != nullptr,
                "deferred dispatch giữ pendingCompute chưa commit");
    TGLMT_CHECK(ctx.pendingComputeDispatches == 1,
                "pendingComputeDispatches==1 sau 1 dispatch deferred");
    TGLMT_CHECK(Context::UsedHas(ctx.pendingComputeUsedBuffers, inBuf),
                "inBuf thuộc pendingComputeUsedBuffers sau dispatch");
    TGLMT_CHECK(Context::UsedHas(ctx.pendingComputeUsedBuffers, outBuf),
                "outBuf thuộc pendingComputeUsedBuffers sau dispatch");
    if (!ctx.pendingCompute) return TGLMT_RESULT; // không còn scenario để test

    // Ghi đè inBuf trong lúc compute còn pending + flush staging thủ công.
    glBindBuffer(0x90D2, inBuf);
    glBufferSubData(0x90D2, 0, (GLsizeiptr)sizeof(newVals), newVals);
    ctx.FlushBufferStaging(inBuf);

    TGLMT_CHECK(ctx.pendingCompute == nullptr,
                "FlushBufferStaging commit pendingCompute trước khi ghi");
    TGLMT_CHECK(ctx.pendingComputeUsedBuffers.empty(),
                "pendingComputeUsedBuffers được xóa tại compute commit");
    {
        auto iit = ctx.buffers.find(inBuf);
        const bool have = iit != ctx.buffers.end() && iit->second.gpu;
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "inBuf xoay pool slot thay vì ghi đè tại chỗ (gpu trước=%p sau=%p bufRotated delta=%llu)",
                 (void*)gpuBefore, have ? (void*)iit->second.gpu.get() : nullptr,
                 (unsigned long long)(ctx.appleStats.bufRotated - rotBefore));
        TGLMT_CHECK(have && iit->second.gpu.get() != gpuBefore, msg);
    }

    // Execute compute CB đã commit + readback cả 2 buffer.
    ctx.CommitAndWait();
    float outVals[kN] = {0};
    glBindBuffer(0x90D2, outBuf);
    glGetBufferSubData(0x90D2, 0, (GLsizeiptr)sizeof(outVals), outVals);
    int badOut = 0;
    for (int i = 0; i < kN; ++i)
        if (outVals[i] != 201.0f + 2.0f * (float)i) ++badOut; // từ ORIGINAL 100+i
    {
        char msg[256];
        snprintf(msg, sizeof(msg),
                 "compute đọc ORIGINAL (out[i]=201+2i): %d/64 sai (out0=%f out63=%f, ghi đè tại chỗ sẽ cho ~2001+2i)",
                 badOut, (double)outVals[0], (double)outVals[kN - 1]);
        TGLMT_CHECK(badOut == 0, msg);
    }

    float inAfter[kN] = {0};
    glBindBuffer(0x90D2, inBuf);
    glGetBufferSubData(0x90D2, 0, (GLsizeiptr)sizeof(inAfter), inAfter);
    int badIn = 0;
    for (int i = 0; i < kN; ++i)
        if (inAfter[i] != 1000.0f + (float)i) ++badIn;
    {
        char msg[192];
        snprintf(msg, sizeof(msg),
                 "dữ liệu MỚI nằm trên slot đã xoay (in[i]=1000+i): %d/64 sai", badIn);
        TGLMT_CHECK(badIn == 0, msg);
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
