// test_spirv_adapter_docs_fixes.cpp — Đối chiếu docs chính thức
// (glslang README "Programmatic Interfaces", SPIRV-Cross README
// "Clip-space conventions" + spirv_msl.hpp Options):
//  1. Clip-space: SPIRV-Cross có CompilerGLSL::Options.vertex.
//     fixup_clipspace để tự đổi GL [-w,w] → Metal [0,w] trong
//     emit_fixup() (spirv_msl.cpp). Adapter cũ tự chèn text trước mọi
//     `return out;` — đúng ngữ nghĩa nhưng là text-patch không chính thống,
//     và vòng lặp đó dùng lại bodyClose cũ cho biến thứ hai (cùng lớp lỗi
//     với tail-rewrite đã fix ở phiên trước).
//  2. sampler1D: reflection của adapter luôn khai texture2d (approx như
//     converter cũ) nhưng SPIRV-Cross mặc định phát texture1d thật
//     (msl_options.texture_1D_as_2D=false) → MSL type ≠ thứ draw bind.
//     Đúng chuẩn: bật texture_1D_as_2D=true trong MSL options.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <string>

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
    "out vec2 dummy;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); dummy = Position.xy; }\n";

const char* kFS1D =
    "#version 330 core\n"
    "uniform sampler1D sTex;\n"
    "in vec2 dummy;\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = texture(sTex, dummy.x); }\n";

} // namespace

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    GLuint vs = CompileShader(0x8B31, kVS);
    GLuint fs = CompileShader(0x8B30, kFS1D);
    TGLMT_CHECK(vs && fs, "VS/FS(sampler1D) compile PASS");
    if (!vs || !fs) return TGLMT_RESULT;

    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint linked = 0;
    glGetProgramiv(p, 0x8B82, &linked);
    TGLMT_CHECK(linked == GL_TRUE, "link PASS");
    if (!linked) {
        char buf[2048] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("  LINK log: %s\n", buf);
        return TGLMT_RESULT;
    }

    const std::string& vsMSL = ctx.programs[p].vertexMSL;
    const std::string& fsMSL = ctx.programs[p].fragmentMSL;

    // 1. Clip-space qua fixup_clipspace của SPIRV-Cross (emit_fixup chèn
    //    "Adjust clip-space for Metal"), không phải text chèn trước return.
    TGLMT_CHECK(vsMSL.find("Adjust clip-space for Metal") != std::string::npos,
                "VS MSL dùng fixup_clipspace chuẩn của SPIRV-Cross");
    TGLMT_CHECK(vsMSL.find(".gl_Position.z = out.gl_Position.z * 0.5 + "
                           "out.gl_Position.w * 0.5;") == std::string::npos,
                "không còn text-patch clip-z tự chèn trước return");

    // 2. sampler1D → texture2d trong MSL (khớp reflection + vật lý bind).
    TGLMT_CHECK(fsMSL.find("texture1d") == std::string::npos,
                "FS MSL không phát texture1d (đã bật texture_1D_as_2D)");
    TGLMT_CHECK(fsMSL.find("texture2d") != std::string::npos,
                "FS MSL phát texture2d cho sampler1D");

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
