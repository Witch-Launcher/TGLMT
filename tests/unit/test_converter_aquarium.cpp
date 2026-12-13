// test_converter_aquarium.cpp — Converter phủ toàn bộ shader app (14 stages).
// Không cần GPU: assert convert ok + metal -c biên dịch được + varyings 2 stage
// khớp nhau (tên/location/type) + uniform layout sanity. Thiếu tool → SKIP phần đó.
#include "tglmt/GLSLConverter.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

static std::string ShaderDir() {
    const char* cands[] = {"apps/aquarium/shaders", "../apps/aquarium/shaders",
                           "../../apps/aquarium/shaders"};
    if (const char* root = std::getenv("TGLMT_ROOT")) {
        std::string p = std::string(root) + "/apps/aquarium/shaders";
        if (std::ifstream(p + "/fish.vert").good()) return p;
    }
    for (auto c : cands)
        if (std::ifstream(std::string(c) + "/fish.vert").good()) return c;
    return "";
}
static std::string Read(const std::string& p) {
    std::ifstream f(p);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
static bool Run(const std::string& cmd) { return system(cmd.c_str()) == 0; }

int main() {
    using namespace tglmt;
    std::string dir = ShaderDir();
    if (dir.empty()) { printf("test_converter_aquarium SKIP: shaders not found\n"); return 77; }
    const char* pairs[7][2] = {{"fish.vert", "fish.frag"}, {"water.vert", "water.frag"},
                               {"sand.vert", "sand.frag"}, {"plant.vert", "plant.frag"},
                               {"bubble.vert", "bubble.frag"}, {"bg.vert", "bg.frag"},
                               {"hud.vert", "hud.frag"}};
    bool haveMetal = (system("xcrun --sdk macosx --find metal >/dev/null 2>&1") == 0);
    if (haveMetal) {
        // Toolchain có thể thiếu component (xcodebuild -downloadComponent MetalToolchain):
        // `metal -c` khi đó fail MỌI input (kể cả MSL đúng) → FAIL oan.
        // Probe bằng snippet tầm thường; fail → SKIP phần metal -c (trung thực).
        // (Gặp 2026-10-15: metal Analyses fail, runtime compileLibrary vẫn OK.)
        const std::string tcBase = "/tmp/tglmt-conv-toolchain-check-" + std::to_string((long)getpid());
        { std::ofstream f(tcBase + ".metal");
          f << "#include <metal_stdlib>\nusing namespace metal;\nkernel void tglmt_toolchain_probe(){}\n"; }
        if (!Run("xcrun -sdk macosx metal -c " + tcBase + ".metal -o " + tcBase + ".air >/dev/null 2>&1"))
            haveMetal = false;
    }
    for (auto& pr : pairs) {
        std::string vs = Read(dir + "/" + pr[0]), fs = Read(dir + "/" + pr[1]);
        GLSLConvertResult vr = ConvertGLSLtoMSL(vs, 0x8B31);
        GLSLConvertResult fr = ConvertGLSLtoMSL(fs, 0x8B30);
        if (!vr.ok) { printf("FAIL convert %s: %s\n", pr[0], vr.log.c_str()); return 1; }
        if (!fr.ok) { printf("FAIL convert %s: %s\n", pr[1], fr.log.c_str()); return 1; }
        // varying khớp (tên, location, kiểu): mọi FS input PHẢI có VS output
        // (đúng luật link GL); VS output thừa được phép — FS `in` khai mà không
        // đọc là inactive và bị strip (vd water.frag khai vWorld không dùng).
        for (auto& i : fr.inputs) {
            bool found = false;
            for (auto& o : vr.outputs)
                if (i.name == o.name && i.location == o.location && i.mslType == o.mslType)
                    found = true;
            if (!found) { printf("FAIL varying mismatch %s:%s\n", pr[1], i.name.c_str()); return 1; }
        }
        // uniform layout sanity: offsets tăng dần, trong buffer
        for (auto& u : vr.uniforms) {
            if (u.glslType == "sampler2D") continue;
            if (u.uniformOffset + u.uniformSize > vr.uniformBufferSize) {
                printf("FAIL uniform layout %s: offset %zu + size %zu > buffer %zu\n",
                       u.name.c_str(), u.uniformOffset, u.uniformSize, vr.uniformBufferSize);
                return 1;
            }
        }
        if (haveMetal) {
            // Ghi và biên dịch CÙNG một đường dẫn. Trước đây file ghi là
            // ".metal" nhưng lệnh biên dịch lại trỏ ".msl" ⇒ `metal -c` coi
            // .msl là linker input, exit 0, KHÔNG sinh .air ⇒ gate "Metal
            // compiler chấp nhận MSL" KHÔNG BAO GIỜ chạy (và trên máy sạch
            // thì `metal -c file.msl` trả về 1 ⇒ test fail ngẫu nhiên).
            std::string base = "/tmp/tglmt-conv-" + std::to_string((long)getpid()) + "-" + pr[0];
            { std::ofstream f(base + ".metal"); f << vr.msl; }
            { std::ofstream f(base + ".frag.metal"); f << fr.msl; }
            auto compileCheck = [&](const std::string& src, const std::string& air,
                                    const char* what) -> bool {
                if (!Run("xcrun -sdk macosx metal -c " + src + " -o " + air +
                         " >/dev/null 2>&1")) {
                    printf("FAIL metal -c %s\n", what);
                    return false;
                }
                // metal -c có thể exit 0 mà không sinh file (vd input bị coi là
                // linker input) → phải kiểm tra .air thực sự tồn tại.
                std::ifstream probe(air, std::ios::binary);
                if (!probe.good()) {
                    printf("FAIL metal -c %s (không sinh %s)\n", what, air.c_str());
                    return false;
                }
                return true;
            };
            if (!compileCheck(base + ".metal", base + ".air", pr[0])) return 1;
            if (!compileCheck(base + ".frag.metal", base + ".frag.air", pr[1])) return 1;
        }
        printf("ok %s + %s (vsUB=%zu fsUB=%zu)\n", pr[0], pr[1], vr.uniformBufferSize,
               fr.uniformBufferSize);
    }
    if (!haveMetal) {
        printf("test_converter_aquarium SKIP: thiếu Metal toolchain (convert-only chưa đủ chuẩn test này)\n");
        return 77;
    }
    printf("test_converter_aquarium PASS (%d/14 stages)\n", (int)(sizeof(pairs) / sizeof(pairs[0])) * 2);
    return 0;
}
