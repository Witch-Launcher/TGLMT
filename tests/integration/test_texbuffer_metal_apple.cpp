// test_texbuffer_metal_apple.cpp — E2E Metal: upload rồi read()/sample()
// trên texture buffer nguyên (R8Sint/R8Uint/R32Sint) qua bridge.
// CloudFaces của MC 1.21.11 là isamplerBuffer R8I: byte 0xFF đọc theo
// int8 là -1 (âm) nên pattern dùng 127 (dương tối đa) cho ca R8Sint;
// R8Uint/R32Sint dùng 255. Bắt hồi quy đường newTextureWithBytes →
// shader đọc được dữ liệu đã upload.
#include "tglmt/MetalInterface.h"
#include "test_util.h"
#include <cstdio>
#include <cstring>

static const char* kMSL = R"MSL(
#include <metal_stdlib>
using namespace metal;
struct VOut { float4 pos [[position]]; float2 uv; };
vertex VOut vs(uint vid [[vertex_id]]) {
    float2 p[6] = { float2(-1.0,-1.0), float2(1.0,-1.0), float2(1.0,1.0),
                    float2(-1.0,-1.0), float2(1.0,1.0), float2(-1.0,1.0) };
    VOut o; o.pos = float4(p[vid], 0.0, 1.0); o.uv = p[vid] * 0.5 + 0.5; return o;
}
fragment float4 fsReadI(VOut in [[stage_in]], texture2d<int> tx [[texture(0)]]) {
    int4 v = tx.read(uint2(0, 0));
    return float4(float(v.x) / 255.0, 0.0, 0.0, 1.0);
}
fragment float4 fsReadU(VOut in [[stage_in]], texture2d<uint> tx [[texture(0)]]) {
    uint4 v = tx.read(uint2(0, 0));
    return float4(float(v.x) / 255.0, 0.0, 0.0, 1.0);
}
fragment float4 fsSampI(VOut in [[stage_in]], texture2d<int> tx [[texture(0)]],
                        sampler smp [[sampler(0)]]) {
    int4 v = tx.sample(smp, float2(0.05, 0.5));
    return float4(float(v.x) / 255.0, 0.0, 0.0, 1.0);
}
)MSL";

using namespace tglmt::metal;

int main() {
    auto dev = CreateDevice("apple");
    if (!dev || dev->isNull()) { printf("SKIP no device\n"); return 77; }
    std::string err;
    auto lib = dev->compileLibrary(kMSL, err);
    if (!lib) { printf("FAIL compile: %s\n", err.c_str()); return 1; }

    SamplerDesc sd;
    sd.minFilter = 0x2601; sd.magFilter = 0x2601;
    sd.sWrap = 0x812F; sd.tWrap = 0x812F; sd.maxAniso = 1.0f; sd.noMip = true;
    auto smp = dev->makeSampler(sd);

    Viewport vp{0, 0, 16, 16, 0, 1};
    ClearColor black{0, 0, 0, 1};
    unsigned char px[16 * 16 * 4];

    auto run = [&](ITexture* tex, const char* fsName, bool withSamp,
                   int expectR, const char* tag) {
        auto pso = dev->makeRenderPipeline(lib.get(), "vs", lib.get(), fsName,
                                           PixelFormat::RGBA8Unorm, false);
        TGLMT_CHECK(pso != nullptr, tag);
        if (!pso) return;
        auto out = dev->newTexture(16, 16, PixelFormat::RGBA8Unorm);
        auto rt = dev->wrapAsTarget(out.get(), nullptr);
        auto enc = dev->makeRenderEncoder(rt.get(), pso.get(), black);
        enc->setViewport(vp);
        enc->setFragmentTexture(tex, 0);
        if (withSamp) enc->setFragmentSamplerState(smp.get(), 0);
        enc->drawPrimitives(PrimitiveType::Triangle, 0, 6);
        enc->endAndCommit();
        rt->readback(px, 16 * 4);
        const unsigned char* c = px + (8 * 16 + 8) * 4;
        printf("[%s] center=(%u,%u,%u,%u) expectR~%d\n", tag, c[0], c[1], c[2], c[3], expectR);
        TGLMT_CHECK(std::abs((int)c[0] - expectR) <= 4, tag);
    };

    {   // R8Sint: 127 → ~127
        const unsigned char b[3] = {127, 0, 0};
        auto tex = dev->newTextureWithBytes(3, 1, PixelFormat::R8Sint, b, 3);
        TGLMT_CHECK(tex != nullptr, "tạo R8Sint 3x1");
        if (tex) {
            run(tex.get(), "fsReadI", false, 127, "R8Sint read()");
            run(tex.get(), "fsSampI", true, 127, "R8Sint sample()");
        }
    }
    {   // R8Uint: 255 → 255
        const unsigned char b[3] = {255, 0, 0};
        auto tex = dev->newTextureWithBytes(3, 1, PixelFormat::R8Uint, b, 3);
        TGLMT_CHECK(tex != nullptr, "tạo R8Uint 3x1");
        if (tex) run(tex.get(), "fsReadU", false, 255, "R8Uint read()");
    }
    {   // R32Sint: 255 → 255
        const unsigned char b[4] = {255, 0, 0, 0};
        auto tex = dev->newTextureWithBytes(1, 1, PixelFormat::R32Sint, b, 4);
        TGLMT_CHECK(tex != nullptr, "tạo R32Sint 1x1");
        if (tex) run(tex.get(), "fsReadI", false, 255, "R32Sint read()");
    }
    return TGLMT_RESULT;
}
