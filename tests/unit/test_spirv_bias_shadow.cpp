// test_spirv_bias_shadow.cpp — Hồi quy log thiết bị BSL TERRAIN_SOLID:
//   1. Hàm GLSL `float bias()` đụng `metal::bias` → Metal báo
//      "reference to 'bias' is ambiguous". SPIRV-Cross bảo vệ biến tên
//      bias/level/gradient* nhưng KHÔNG bảo vệ hàm; adapter phải đổi tên
//      hàm ở tầng IR và mọi overload (`bias()` + `bias(float)`) phải share
//      MỘT tên mới (cache), không thành bias0/bias00 lệch nhóm.
//   2. `int tglmt_u.blockEntityId = ...` — rewrite fusion plain-uniform
//      (ReplaceIdent ở thân entry) viết lại cả khai báo+use của LOCAL biến
//      shadow uniform cùng tên. Local Function-storage trùng plain uniform
//      (hoặc trùng tên tham số fusion `tglmt_u`) phải đổi tên ở tầng IR
//      TRƯỚC compile; tham số hàm shadow uniform thì KHÔNG đổi (negative
//      control: lời gọi ở entry vẫn truyền `tglmt_u.<name>`).
// Test khoá cả hai bằng assert substring trên MSL + cổng `xcrun metal`
// thật (pattern test_spirv_keyword_constref): thiếu toolchain → SKIP (77).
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
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

bool IsIdentCharT(char c) {
    return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9');
}

size_t CountSubstr(const std::string& text, const std::string& needle) {
    size_t n = 0, p = 0;
    while ((p = text.find(needle, p)) != std::string::npos) {
        ++n;
        p += needle.size();
    }
    return n;
}

// Có khai báo `int <name>` dạng bare (ký tự ngay sau tên không phải ký tự
// định danh — `int tglmt_u0` chứa chuỗi con `int tglmt_u` nhưng không tính)?
bool HasBareIntDecl(const std::string& text, const std::string& name) {
    const std::string key = "int " + name;
    size_t p = 0;
    while ((p = text.find(key, p)) != std::string::npos) {
        size_t e = p + key.size();
        if (e >= text.size() || !IsIdentCharT(text[e])) return true;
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

// Ca A: overload `bias()`/`bias(float)` + lời gọi texture(..., bias).
const char* kFSBias =
    "#version 330 core\n"
    "uniform sampler2D tex;\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "float bias(){ return 0.25; }\n"
    "float bias(float l){ return l * 0.5; }\n"
    "void main(){\n"
    "    fragColor = texture(tex, texCoord, bias(0.5)) + vec4(bias());\n"
    "}\n";

// Ca B: hàm `level()` (đối xứng bias với intrinsic metal::level).
const char* kFSLevel =
    "#version 330 core\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "float level(){ return 1.0; }\n"
    "void main(){ fragColor = vec4(level() + texCoord.x * 0.0); }\n";

// Ca C: local trong main shadow plain uniform cùng tên; use thật của
// uniform nằm TRƯỚC khai báo local, use sau khai báo là của local.
const char* kFSShadow =
    "#version 330 core\n"
    "uniform int blockEntityId;\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "void main(){\n"
    "    float acc = float(blockEntityId) * 0.001;\n"
    "    int blockEntityId = 7;\n"
    "    acc += float(blockEntityId) * 0.01;\n"
    "    fragColor = vec4(acc + texCoord.x * 0.0);\n"
    "}\n";

// Ca D (negative control): THAM SỐ hàm phụ shadow uniform — không đổi tên
// tham số; lời gọi ở entry vẫn phải truyền tglmt_u.<name>.
const char* kFSParamShadow =
    "#version 330 core\n"
    "uniform int blockEntityId;\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "float helper(int blockEntityId){ return float(blockEntityId) * 0.001; }\n"
    "void main(){ fragColor = vec4(helper(blockEntityId) + texCoord.x * 0.0); }\n";

// Ca E: local tên `tglmt_u` trong main — trùng tên tham số fusion.
const char* kFSTglmtU =
    "#version 330 core\n"
    "uniform int frameCounter;\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "void main(){\n"
    "    float acc = float(frameCounter) * 0.001;\n"
    "    int tglmt_u = 3;\n"
    "    acc += float(tglmt_u) * 0.01 + texCoord.x * 0.0;\n"
    "    fragColor = vec4(acc);\n"
    "}\n";

// Ca F: hàm helper `length_squared` tự định nghĩa (Photon global.glsl) đụng
// metal::length_squared → "call to 'length_squared' is ambiguous" ở MSL.
const char* kFSLengthSq =
    "#version 330 core\n"
    "in vec2 texCoord;\n"
    "out vec4 fragColor;\n"
    "float length_squared(vec2 v) { return dot(v, v); }\n"
    "float length_squared(vec3 v) { return dot(v, v); }\n"
    "void main(){\n"
    "    vec3 p = vec3(texCoord, 1.0);\n"
    "    fragColor = vec4(length_squared(p) + length_squared(texCoord));\n"
    "}\n";

struct GateCase { const char* name; std::string vs; std::string fs; };

} // namespace

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);
    std::vector<GateCase> gates;

    // ---- Ca A: hàm/overload `bias` ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSBias);
        TGLMT_CHECK(vs.ok && fs.ok, "A: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "A: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(msl.find("float bias(") == std::string::npos,
                        "A: MSL không còn khai báo hàm trần `float bias(`");
            TGLMT_CHECK(msl.find("bias0") != std::string::npos,
                        "A: overload bias được đổi tên thành bias0");
            TGLMT_CHECK(msl.find("bias00") == std::string::npos,
                        "A: mọi overload share một tên mới (không có bias00)");
            gates.push_back({"bias", ctx.programs[p].vertexMSL, msl});
        }
    }

    // ---- Ca B: hàm `level` ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSLevel);
        TGLMT_CHECK(vs.ok && fs.ok, "B: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "B: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(msl.find("float level(") == std::string::npos,
                        "B: MSL không còn khai báo hàm trần `float level(`");
            TGLMT_CHECK(msl.find("level0") != std::string::npos,
                        "B: hàm level được đổi tên thành level0");
            gates.push_back({"level", ctx.programs[p].vertexMSL, msl});
        }
    }

    // ---- Ca C: local shadow plain uniform trong main ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSShadow);
        TGLMT_CHECK(vs.ok && fs.ok, "C: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "C: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(msl.find("int tglmt_u.blockEntityId") == std::string::npos,
                        "C: khai báo local không bị rewrite thành `int tglmt_u.blockEntityId`");
            TGLMT_CHECK(msl.find("tglmt_u.blockEntityId") != std::string::npos,
                        "C: use thật của uniform trước khai báo local vẫn thành tglmt_u.blockEntityId");
            TGLMT_CHECK(msl.find("tglmt_u.blockEntityId0") == std::string::npos,
                        "C: use của local không bị rewrite thành tglmt_u.blockEntityId0");
            TGLMT_CHECK(msl.find("int blockEntityId0") != std::string::npos,
                        "C: local shadow được đổi tên thành blockEntityId0 ở khai báo");
            TGLMT_CHECK(CountSubstr(msl, "blockEntityId0") >= 2,
                        "C: use sau khai báo vẫn là blockEntityId0 trần (khai báo + use)");
            gates.push_back({"shadow", ctx.programs[p].vertexMSL, msl});
        }
    }

    // ---- Ca D (negative control): tham số hàm shadow uniform ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSParamShadow);
        TGLMT_CHECK(vs.ok && fs.ok, "D: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "D: link PASS (tham số shadow uniform không phá link)");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            // SPIRV-Cross có thể inline helper (tham số tự thành blockEntityId0):
            // điều cốt yếu là giá trị uniform vẫn tới được logic helper qua
            // tglmt_u.blockEntityId (dạng lời gọi hoặc thân đã inline ở entry).
            TGLMT_CHECK(msl.find("tglmt_u.blockEntityId") != std::string::npos,
                        "D: uniform vẫn truyền vào helper qua tglmt_u.blockEntityId");
            TGLMT_CHECK(msl.find("tglmt_u.blockEntityId0") == std::string::npos,
                        "D: không có tglmt_u.blockEntityId0 (tham số không bị đổi tên/rewrite sai)");
            gates.push_back({"paramshadow", ctx.programs[p].vertexMSL, msl});
        }
    }

    // ---- Ca E: local tên `tglmt_u` ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSTglmtU);
        TGLMT_CHECK(vs.ok && fs.ok, "E: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "E: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(!HasBareIntDecl(msl, "tglmt_u"),
                        "E: MSL không còn khai báo local trần `int tglmt_u`");
            TGLMT_CHECK(msl.find("int tglmt_u0") != std::string::npos,
                        "E: local tglmt_u được đổi tên thành tglmt_u0");
            TGLMT_CHECK(msl.find("tglmt_u.frameCounter") != std::string::npos,
                        "E: use thật của uniform vẫn thành tglmt_u.frameCounter");
            gates.push_back({"tglmtu", ctx.programs[p].vertexMSL, msl});
        }
    }

    // ---- Ca F: hàm `length_squared` tự định nghĩa (Photon) ----
    {
        CompileResult vs = Compile(0x8B31, kVS);
        CompileResult fs = Compile(0x8B30, kFSLengthSq);
        TGLMT_CHECK(vs.ok && fs.ok, "F: VS/FS compile PASS ở glslang");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());
        bool ok = false;
        std::string log;
        GLuint p = LinkProgram(vs.shader, fs.shader, &ok, &log);
        TGLMT_CHECK(ok, "F: link PASS");
        if (!ok) printf("  LINK log: %s\n", log.c_str());
        if (ok) {
            const std::string& msl = ctx.programs[p].fragmentMSL;
            TGLMT_CHECK(msl.find("float length_squared(") == std::string::npos,
                        "F: MSL không còn khai báo hàm trần `float length_squared(`");
            TGLMT_CHECK(msl.find("length_squared0") != std::string::npos,
                        "F: hàm length_squared được đổi tên (length_squared0)");
            gates.push_back({"lengthsq", ctx.programs[p].vertexMSL, msl});
        }
    }

    if (tglmt_test::Failures() != 0) return TGLMT_RESULT;

    // ---- Cổng Metal compile thật (macOS). Thiếu toolchain = SKIP thật. ----
    if (system("xcrun --find metal >/dev/null 2>&1") != 0) {
        printf("test_spirv_bias_shadow SKIP: thiếu xcrun metal (chỉ kiểm chứng được link/text)\n");
        return 77;
    }
    {
        std::string base = "/tmp/tglmt-bias-shadow-" + std::to_string((long long)getpid());
        for (auto& g : gates) {
            std::string vpath = base + "-" + g.name + "_vs.metal";
            std::string fpath = base + "-" + g.name + "_fs.metal";
            { std::ofstream f(vpath); f << g.vs; }
            { std::ofstream f(fpath); f << g.fs; }
            std::string cmdf = "xcrun -sdk macosx metal -c " + fpath + " -o " +
                               base + "-" + g.name + "_fs.air 2>&1";
            int rcf = system(cmdf.c_str());
            TGLMT_CHECK(rcf == 0, "metal-gate: FS MSL biên dịch sạch bằng xcrun metal");
            if (rcf != 0) printf("  (lệnh: %s)\n", cmdf.c_str());
            std::string cmdv = "xcrun -sdk macosx metal -c " + vpath + " -o " +
                               base + "-" + g.name + "_vs.air 2>&1";
            int rcv = system(cmdv.c_str());
            TGLMT_CHECK(rcv == 0, "metal-gate: VS MSL biên dịch sạch bằng xcrun metal");
        }
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
