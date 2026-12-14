// test_atlas_cpu_repack_apple.cpp — Hồi quy đường CPU-write vào block
// atlas (MC 1.20.1: glTexSubImage2D từng sprite động .mcmeta).
//
// Nhánh P1 của FlushTextureStaging (shadow base đã bỏ trên Apple) gộp
// regions thành 1 bbox upload: điều kiện "phủ kín bbox" đếm TỔNG diện
// tích thô từng region, không trừ phần chồng lấn. Region chồng lấn +
// hở góc trong bbox vẫn đạt điều kiện ⇒ phần hở nhận số 0 trong box
// trung gian và ghi đè lên pixel GPU thật (alpha=0 → sprite biến mất).
//
// Kịch bản hình chữ L: A(0,0,16,32) + B(0,16,32,16) đỏ trên nền xanh lá.
// Tổng diện tích = 512+512 = 1024 = bbox 32x32, nhưng hợp chỉ 768:
// góc hở (16..31, 0..15) phải giữ xanh lá. Trước fix: (0,0,0,0).
//
// Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <array>
#include <cstdio>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

std::array<unsigned char, 4> ReadPx(GLuint fbo, int x, int y) {
    unsigned char px[4] = {0, 0, 0, 0};
    glBindFramebuffer(0x8CA8 /*READ*/, fbo);
    glReadPixels(x, y, 1, 1, 0x1908, 0x1401, px);
    return {px[0], px[1], px[2], px[3]};
}

bool Near(unsigned char v, unsigned char e) { return (int)v >= (int)e - 4 && (int)v <= (int)e + 4; }

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_atlas_cpu_repack_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }

    // Atlas 64x64 nền xanh lá alpha=255 (TexImage có data ⇒ shadow bị drop
    // trên Metal ⇒ FlushTextureStaging đi nhánh P1 payload).
    std::vector<unsigned char> green(64 * 64 * 4);
    for (size_t i = 0; i + 3 < green.size(); i += 4) {
        green[i] = 0; green[i + 1] = 255; green[i + 2] = 0; green[i + 3] = 255;
    }
    std::vector<unsigned char> redA(16 * 32 * 4), redB(32 * 16 * 4);
    for (size_t i = 0; i + 3 < redA.size(); i += 4) {
        redA[i] = 255; redA[i + 1] = 0; redA[i + 2] = 0; redA[i + 3] = 255;
    }
    for (size_t i = 0; i + 3 < redB.size(); i += 4) {
        redB[i] = 255; redB[i + 1] = 0; redB[i + 2] = 0; redB[i + 3] = 255;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexImage2D(0x0DE1, 0, 0x8058, 64, 64, 0, 0x1908, 0x1401, green.data());
    TGLMT_CHECK(glGetError() == GL_NO_ERROR, "TexImage atlas xanh no error");

    glTexSubImage2D(0x0DE1, 0, 0, 0, 16, 32, 0x1908, 0x1401, redA.data());
    glTexSubImage2D(0x0DE1, 0, 0, 16, 32, 16, 0x1908, 0x1401, redB.data());
    TGLMT_CHECK(glGetError() == GL_NO_ERROR, "TexSubImage x2 no error");

    ctx.FlushAllTextureStaging();
    ctx.CommitAndWait();

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(0x8CA9, fbo);
    glFramebufferTexture2D(0x8CA9, 0x8CE0, 0x0DE1, tex, 0);
    TGLMT_CHECK(glCheckFramebufferStatus(0x8CA9) == 0x8CD5, "atlas FBO complete");

    auto gap = ReadPx(fbo, 24, 8);
    printf("[repack] gap(24,8)=(%u,%u,%u,%u)\n", gap[0], gap[1], gap[2], gap[3]);
    TGLMT_CHECK(Near(gap[0], 0) && Near(gap[1], 255) && Near(gap[2], 0) && Near(gap[3], 255),
                "góc hở trong bbox giữ xanh lá (trước fix: (0,0,0,0) do box zero-fill)");

    auto inA = ReadPx(fbo, 8, 8);
    TGLMT_CHECK(Near(inA[0], 255) && Near(inA[3], 255), "vùng A đỏ alpha=255");
    auto inB = ReadPx(fbo, 24, 24);
    TGLMT_CHECK(Near(inB[0], 255) && Near(inB[3], 255), "vùng B đỏ alpha=255");

    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &tex);
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
