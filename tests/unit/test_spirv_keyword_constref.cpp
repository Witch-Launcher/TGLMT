// test_spirv_keyword_constref.cpp — Hồi quy Iris/BSL (logTGLMT 2026-12-11):
// BSL_v10.1.9 fail load với 2 lỗi MSL của chính adapter sinh ra:
//   1. `bool new = texCoord.x > 0.5;` → Metal: "expected unqualified-id"
//      (`new` là keyword C++/Metal nhưng hợp lệ làm identifier GLSL;
//       SPIRV-Cross giữ nguyên tên local, adapter chưa đổi tên).
//   2. Helper nhận `thread const int&` nhưng chỗ gọi truyền
//      `tglmt_u.frameCounter` (thành viên constant buffer) →
//      "address space mismatch ('const constant int')".
// Test này khoá cả hai: link PASS, MSL không còn token vi phạm, và (khi có
// toolchain) MSL biên dịch sạch bằng `xcrun metal`. Thiếu toolchain →
// SKIP trung thực (77) thay vì PASS convert-only.
//
// Nhãn: REFERENCE_ONLY (Null) + cổng Metal compiler macOS.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <unistd.h>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

bool HasWord(const std::string& text, const std::string& word) {
    auto ident = [](char c) { return c == '_' || (c >= 'a' && c <= 'z') ||
                                      (c >= 'A' && c <= 'Z') ||
                                      (c >= '0' && c <= '9'); };
    size_t p = 0;
    while ((p = text.find(word, p)) != std::string::npos) {
        size_t e = p + word.size();
        bool leftOk = (p == 0) || !ident(text[p - 1]);
        bool rightOk = (e >= text.size()) || !ident(text[e]);
        if (leftOk && rightOk) return true;
        p = e;
    }
    return false;
}

struct CompileResult { GLuint shader = 0; bool ok = false; std::string log; };

CompileResult Compile(GLenum stage, const char* src) {
    CompileResult r;
    r.shader = glCreateShader(stage);
    glShaderSource(r.shader, 1, &src, nullptr);
    glCompileShader(r.shader);
    GLint ok = 0;
    glGetShaderiv(r.shader, 0x8B81, &ok);
    r.ok = ok != 0;
    if (!r.ok) {
        char buf[2048] = {0};
        GLsizei len = 0;
        glGetShaderInfoLog(r.shader, sizeof(buf), &len, buf);
        r.log = buf;
    }
    return r;
}

GLuint LinkProgram(GLuint vs, GLuint fs, bool* okOut, std::string* logOut) {
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    *okOut = ok != 0;
    if (!*okOut) {
        char buf[4096] = {0};
        GLsizei len = 0;
        glGetProgramInfoLog(p, sizeof(buf), &len, buf);
        *logOut = buf;
    }
    return p;
}

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "out vec2 texCoord;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); texCoord = Position.xy; }\n";

// Ca A (keyword): biến local tên `new` trong helper (đúng mẫu BSL deferred).
const char* kFSKeyword =
    "#version 330 core\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "vec4 pick(vec2 tc) {\n"
    "    bool new = tc.x > 0.5;\n"
    "    return new ? vec4(1.0, 0.0, 0.0, 1.0) : vec4(0.0, 0.0, 1.0, 1.0);\n"
    "}\n"
    "void main(){ fragColor = pick(texCoord); }\n";

// Ca B (const-ref): helper nhận const-ref scalar/matrix, chỗ gọi truyền
// plain uniform (adapter gom vào constant TGLMTUniforms). Tham số inout
// phải giữ nguyên dạng mutable.
const char* kFSConstRef =
    "#version 330 core\n"
    "uniform int frameCounter;\n"
    "uniform mat4 proj;\n"
    "out vec4 fragColor;\n"
    "float combine(in float z, in int fc, in mat4 p, inout float d) {\n"
    "    d += 1.0;\n"
    "    return z + float(fc) * 0.0 + p[0][0] * 0.0 + d * 0.0;\n"
    "}\n"
    "void main(){\n"
    "    float d = 2.0;\n"
    "    fragColor = vec4(combine(1.0, frameCounter, proj, d));\n"
    "}\n";

} // namespace

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    // ---- Ca A: keyword `new` ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        TGLMT_CHECK(vs.ok, "A: VS compile PASS");
        if (!vs.ok) printf("  VS log: %s\n", vs.log.c_str());
        CompileResult fs = Compile(0x8B30, kFSKeyword);
        TGLMT_CHECK(fs.ok, "A: FS (biến local tên `new`) compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "A: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(!HasWord(msl, "new"),
                        "A: fragment MSL không còn identifier `new` (keyword Metal)");
            TGLMT_CHECK(msl.find("pick") != std::string::npos,
                        "A: helper vẫn còn trong MSL (rename không làm mất hàm)");
        }
    }

    // ---- Ca B: const-ref helper param <- plain uniform ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSConstRef);
        TGLMT_CHECK(vs.ok && fs.ok, "B: VS/FS compile PASS");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "B: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(msl.find("thread const int&") == std::string::npos,
                        "B: MSL không còn `thread const int&` (constant lvalue không bind được)");
            TGLMT_CHECK(msl.find("thread const float4x4&") == std::string::npos,
                        "B: MSL không còn `thread const float4x4&`");
            TGLMT_CHECK(msl.find("thread float& d") != std::string::npos,
                        "B: tham số inout vẫn là `thread float&` (mutable giữ nguyên)");
        }
    }

    if (tglmt_test::Failures() != 0) return TGLMT_RESULT;

    // ---- Cổng Metal compile thật (macOS). Thiếu toolchain = SKIP thật. ----
    if (system("xcrun --find metal >/dev/null 2>&1") != 0) {
        printf("test_spirv_keyword_constref SKIP: thiếu xcrun metal (chỉ kiểm chứng được link/text)\n");
        return 77;
    }
    {
        // Biên dịch lại ca A + B qua program ta vừa link? Đơn giản và trung
        // thực hơn: lấy MSL từ compile lại 2 cặp trên (đã link ở trên nhưng
        // program id nằm trong scopeblock) — dùng lại bằng cách compile lại
        // nhanh tại đây qua cùng đường API.
        const char* fss[2] = {kFSKeyword, kFSConstRef};
        const char* names[2] = {"kw", "cr"};
        std::string base = "/tmp/tglmt-kwcr-" + std::to_string((long long)getpid());
        for (int c = 0; c < 2; ++c) {
            CompileResult vs = Compile(0x8B31, kVS);
            CompileResult fs = Compile(0x8B30, fss[c]);
            bool ok = false;
            std::string log;
            GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
            TGLMT_CHECK(ok, "metal-gate: link PASS để lấy MSL");
            if (!ok) continue;
            std::string vpath = base + names[c] + "_vs.metal";
            std::string fpath = base + names[c] + "_fs.metal";
            { std::ofstream f(vpath); f << ctx.programs[p].vertexMSL; }
            { std::ofstream f(fpath); f << ctx.programs[p].fragmentMSL; }
            std::string cmd = "xcrun -sdk macosx metal -c " + fpath + " -o " + base + names[c] + "_fs.air 2>&1";
            int rc = system(cmd.c_str());
            TGLMT_CHECK(rc == 0, "metal-gate: FS MSL biên dịch sạch bằng xcrun metal");
            if (rc != 0) printf("  (lệnh: %s)\n", cmd.c_str());
            std::string cmdv = "xcrun -sdk macosx metal -c " + vpath + " -o " + base + names[c] + "_vs.air 2>&1";
            rc = system(cmdv.c_str());
            TGLMT_CHECK(rc == 0, "metal-gate: VS MSL biên dịch sạch bằng xcrun metal");
        }
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
