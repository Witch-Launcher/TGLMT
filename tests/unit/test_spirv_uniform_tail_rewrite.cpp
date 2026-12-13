// test_spirv_uniform_tail_rewrite.cpp — Hồi quy lỗi fusion uniform ở đuôi
// thân entry (log thiết bị 2026-12-11, sau fix keyword/const-ref):
//   MakeUp-UltraFast deferred VS: `... tglmt_u.dayMixer, nightMixer, ...`
//     → "use of undeclared identifier 'nightMixer'"
//   BSL composite5 FS: `float2(viewWidth, viewHeight)` trần
//     → "use of undeclared identifier 'viewWidth'/'viewHeight'"
// Nguyên nhân: vòng rewrite uniform dùng lại bodyClose tính MỘT lần trước
// vòng lặp; mỗi lần thay tên bằng "tglmt_u.<name>" (+8 ký tự/lần) làm text
// dài ra và cửa sổ [bodyOpen, bodyClose) cũ bị ngắn lại ở đuôi — uniform
// được dùng ở cuối thân main (sau nhiều lần thay trước đó) không được
// rewrite. Test này dựng đúng hình đó: uA dùng 80 lần ở đầu thân, uB chỉ
// dùng ở dòng cuối.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <string>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

// Token `word` xuất hiện dạng BARE (không phải member access `.word` và
// không phải một phần của identifier dài hơn)?
bool HasBareWord(const std::string& text, const std::string& word) {
    auto ident = [](char c) {
        return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
               (c >= '0' && c <= '9');
    };
    size_t p = 0;
    while ((p = text.find(word, p)) != std::string::npos) {
        size_t e = p + word.size();
        bool leftOk = (p == 0) || (!ident(text[p - 1]) && text[p - 1] != '.');
        bool rightOk = (e >= text.size()) || !ident(text[e]);
        if (leftOk && rightOk) return true;
        p = e;
    }
    return false;
}

std::string MakeFS() {
    std::string s =
        "#version 330 core\n"
        "uniform float uA;\n"
        "uniform float uB;\n"
        "in vec2 texCoord;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "    float acc = 0.0;\n";
    for (int i = 0; i < 80; ++i) s += "    acc += uA * 0.001;\n";
    s += "    fragColor = vec4(acc + uB + texCoord.x * 0.0);\n"
         "}\n";
    return s;
}

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "out vec2 texCoord;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); texCoord = Position.xy; }\n";

} // namespace

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    std::string fsSrc = MakeFS();
    GLuint vs = glCreateShader(0x8B31);
    glShaderSource(vs, 1, &kVS, nullptr);
    glCompileShader(vs);
    GLuint fs = glCreateShader(0x8B30);
    const char* pf = fsSrc.c_str();
    glShaderSource(fs, 1, &pf, nullptr);
    glCompileShader(fs);
    GLint ok = 0;
    glGetShaderiv(fs, 0x8B81, &ok);
    TGLMT_CHECK(ok == GL_TRUE, "FS compile PASS");
    if (!ok) {
        char buf[2048] = {0};
        glGetShaderInfoLog(fs, sizeof(buf), nullptr, buf);
        printf("  FS log: %s\n", buf);
        return TGLMT_RESULT;
    }

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glGetProgramiv(p, 0x8B82, &ok);
    TGLMT_CHECK(ok == GL_TRUE, "link PASS");
    if (!ok) {
        char buf[2048] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("  LINK log: %s\n", buf);
        return TGLMT_RESULT;
    }

    const std::string& mslFull = ctx.programs[p].fragmentMSL;
    // Loại khai báo struct TGLMTUniforms (field `float uA;` trần là hợp lệ).
    std::string msl = mslFull;
    {
        size_t a = msl.find("struct TGLMTUniforms");
        size_t b = (a == std::string::npos) ? std::string::npos : msl.find("};", a);
        if (a != std::string::npos && b != std::string::npos) msl.erase(a, b + 2 - a);
    }
    TGLMT_CHECK(!HasBareWord(msl, "uA"), "fragment MSL không còn uA trần (đã rewrite thành tglmt_u.uA)");
    TGLMT_CHECK(!HasBareWord(msl, "uB"),
                "fragment MSL không còn uB trần ở cuối thân main (tail-rewrite)");
    TGLMT_CHECK(mslFull.find("tglmt_u.uB") != std::string::npos,
                "uB ở dòng cuối được rewrite thành tglmt_u.uB");

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
