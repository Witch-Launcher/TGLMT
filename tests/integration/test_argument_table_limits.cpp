// test_argument_table_limits.cpp — D14.8 preflight cho Metal argument table.
// Metal A11: 16 sampler + 96 texture entry mỗi stage. Shader vượt limit phải
// fail LINK với infoLog rõ (không để Metal compiler fail khó hiểu).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "tglmt/ResourceLimits.h"
#include "test_util.h"
#include <cstdio>
#include <string>

using namespace tglmt;
using namespace tglmt::gl;

static GLuint Compile(GLenum type, const std::string& src, const char* nm) {
    GLuint s = glCreateShader(type);
    const char* p = src.c_str();
    glShaderSource(s, 1, &p, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096] = {};
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        printf("FAIL %s compile: %s\n", nm, log);
        return 0;
    }
    return s;
}

static std::string MakeFS(int samplers) {
    std::string s = "#version 460 core\nout vec4 c;\n";
    for (int i = 0; i < samplers; ++i)
        s += "uniform sampler2D u" + std::to_string(i) + ";\n";
    s += "void main() {\n  vec2 uv = vec2(0.5);\n  vec4 v = vec4(0.0);\n";
    for (int i = 0; i < samplers; ++i)
        s += "  v += texture(u" + std::to_string(i) + ", uv);\n";
    s += "  c = v;\n}\n";
    return s;
}

static const char* kVS =
    "#version 460 core\n"
    "layout(location = 0) in vec2 p;\n"
    "void main() { gl_Position = vec4(p, 0.0, 1.0); }\n";

static bool Link(int samplerCount, std::string* log) {
    GLuint vs = Compile(GL_VERTEX_SHADER, kVS, "vs");
    GLuint fs = Compile(GL_FRAGMENT_SHADER, MakeFS(samplerCount), "fs");
    if (!vs || !fs) return false;
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (log) {
        char buf[4096] = {};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        *log = buf;
    }
    glDeleteProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return ok != 0;
}

static void Run(Context& ctx, const char* backend) {
    Context::MakeCurrent(&ctx);
    printf("[%s]\n", backend);

    // Boundary: 16 sampler vẫn link được (Metal compile nếu có device).
    std::string log;
    TGLMT_CHECK(Link(16, &log), "16 sampler phải link được");
    if (!log.empty()) printf("16 sampler infoLog: %s\n", log.c_str());

    // 17 sampler phải fail sớm ở preflight, không phải lỗi MSL.
    log.clear();
    TGLMT_CHECK(!Link(17, &log), "17 sampler phải fail link");
    TGLMT_CHECK(log.find("sampler") != std::string::npos,
                "infoLog 17 sampler phải nêu sampler");
    TGLMT_CHECK(log.find("16") != std::string::npos,
                "infoLog 17 sampler phải nêu limit 16");
    TGLMT_CHECK(log.find("HARDWARE_LIMITED") != std::string::npos,
                "infoLog phải đánh dấu HARDWARE_LIMITED");
    if (!log.empty()) printf("17 sampler infoLog: %s\n", log.c_str());

    // Texture table: 96 image OK, 97 image vượt; đếm bằng helper dùng chung
    // với link (không cần tạo 97 image thật để test biên).
    GLSLConvertResult conv;
    for (int i = 0; i < 96; ++i) {
        GLSLVar im;
        im.name = "img" + std::to_string(i);
        im.mslTextureSlot = i;
        conv.images.push_back(im);
    }
    StageTableUse use = CountStageTableUse(conv);
    TGLMT_CHECK(use.textures == 96, "96 image phải đếm đúng 96 texture");
    TGLMT_CHECK(use.samplers == 0, "image không được tính là sampler");

    GLSLVar extra;
    extra.name = "img96";
    extra.mslTextureSlot = 96;
    conv.images.push_back(extra);
    use = CountStageTableUse(conv);
    TGLMT_CHECK(use.textures == 97, "97 image phải đếm 97 texture");

    std::string terr;
    TGLMT_CHECK(!ValidateStageTableUse({0, 97}, "fragment", &terr),
                "97 texture phải fail preflight");
    TGLMT_CHECK(terr.find("96") != std::string::npos &&
                    terr.find("HARDWARE_LIMITED") != std::string::npos,
                "infoLog 97 texture phải nêu limit 96/HARDWARE_LIMITED");
    TGLMT_CHECK(ValidateStageTableUse({16, 96}, "fragment", &terr),
                "đúng biên 16 sampler/96 texture phải hợp lệ");

    GLint maxTex = 0;
    glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &maxTex);
    TGLMT_CHECK(maxTex == kMetalMaxSamplersPerStage,
                "MAX_TEXTURE_IMAGE_UNITS phải phản ánh sampler table 16");
}

int main() {
    {
        Context ctx("null");
        Run(ctx, "null");
    }
    {
        Context ctx("apple");
        if (!ctx.device || ctx.device->isNull()) {
            printf("[apple] SKIP: no MTL device\n");
        } else {
            Run(ctx, "apple");
        }
    }
    return TGLMT_RESULT;
}
