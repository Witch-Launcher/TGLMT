// test_spirv_struct_io.cpp — Hồi quy Photon prepare.vsh: `flat out
// CloudsParameters clouds_params` (struct-typed VS output / FS input).
// Trước fix: adapter từ chối "SPIR-V adapter: output kiểu lạ" khiến cả
// shaderpack fail load (Iris tắt pack). Sau fix: compile+link OK và MSL
// qua cổng `xcrun metal` thật (thiếu toolchain → SKIP phần cổng).
//
// Nhãn: REFERENCE_ONLY (Null) + cổng Metal compiler macOS.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "struct Params { float a; vec2 b; float c; };\n"
    "flat out Params params;\n"
    "out vec2 uv;\n"
    "void main(){\n"
    "    gl_Position = vec4(Position, 1.0);\n"
    "    uv = Position.xy;\n"
    "    params.a = 1.0;\n"
    "    params.b = uv;\n"
    "    params.c = 2.0;\n"
    "}\n";

const char* kFS =
    "#version 330 core\n"
    "struct Params { float a; vec2 b; float c; };\n"
    "flat in Params params;\n"
    "in vec2 uv;\n"
    "out vec4 fragColor;\n"
    "void main(){\n"
    "    fragColor = vec4(params.a, params.b.x, params.b.y, params.c) + vec4(uv, 0.0, 0.0);\n"
    "}\n";

bool CompileOk(GLenum stage, const char* src, std::string* logOut) {
    GLuint s = glCreateShader(stage);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, 0x8B81, &ok);
    if (!ok) {
        char buf[4096] = {0};
        GLsizei len = 0;
        glGetShaderInfoLog(s, sizeof(buf), &len, buf);
        *logOut = buf;
    }
    glDeleteShader(s);
    return ok != 0;
}

} // namespace

const char* kFSVec3Out =
    "#version 330 core\n"
    "layout(location=0) out vec3 col;\n"
    "layout(location=1) out float lum;\n"
    "in vec2 uv;\n"
    "void main(){\n"
    "    col = vec3(uv.x, uv.y, 0.5);\n"
    "    lum = uv.x * 2.0;\n"
    "}\n";

const char* kVSPlain =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "out vec2 uv;\n"
    "void main(){ gl_Position = vec4(Position, 1.0); uv = Position.xy; }\n";

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    // ---- Ca B (probe): FS output vec3/float vào color attachment ----
    {
        std::string log2;
        bool okB = CompileOk(0x8B30, kFSVec3Out, &log2);
        if (!okB) printf("CaB FS log: %s\n", log2.c_str());
        TGLMT_CHECK(okB, "B: FS vec3/float output compile OK ở glslang");
        if (okB) {
            GLuint v = glCreateShader(0x8B31), f = glCreateShader(0x8B30);
            glShaderSource(v, 1, &kVSPlain, nullptr);
            glShaderSource(f, 1, &kFSVec3Out, nullptr);
            glCompileShader(v);
            glCompileShader(f);
            GLuint p = glCreateProgram();
            glAttachShader(p, v);
            glAttachShader(p, f);
            glLinkProgram(p);
            GLint lok = 0;
            glGetProgramiv(p, 0x8B82, &lok);
            TGLMT_CHECK(lok != 0, "B: link PASS");
            auto it = ctx.programs.find(p);
            if (it != ctx.programs.end()) {
                const std::string& fm = it->second.fragmentMSL;
                printf("CaB FS MSL:\n%s\n", fm.c_str());
                if (system("xcrun --find metal >/dev/null 2>&1") == 0) {
                    std::string path = "/tmp/tglmt_vec3out_fs.metal";
                    { std::ofstream o(path); o << fm; }
                    int rc = system(("xcrun -sdk macosx metal -c " + path + " -o " + path + ".air 2>/tmp/tglmt_vec3out_err.txt").c_str());
                    TGLMT_CHECK(rc == 0, "B: FS MSL (vec3 out đã pad vec4) biên dịch sạch bằng xcrun metal");
                }
            }
            glDeleteProgram(p);
            glDeleteShader(v);
            glDeleteShader(f);
        }
    }

    std::string log;
    bool vsOk = CompileOk(0x8B31, kVS, &log);
    if (!vsOk) printf("VS log: %s\n", log.c_str());
    TGLMT_CHECK(vsOk, "VS với struct output compile OK (trước fix: 'output kiểu lạ')");
    log.clear();
    bool fsOk = CompileOk(0x8B30, kFS, &log);
    if (!fsOk) printf("FS log: %s\n", log.c_str());
    TGLMT_CHECK(fsOk, "FS với struct input compile OK");

    // Link + dump MSL để cổng metal kiểm chứng (nếu cả hai compile OK).
    if (vsOk && fsOk) {
        GLuint v = glCreateShader(0x8B31), f = glCreateShader(0x8B30);
        glShaderSource(v, 1, &kVS, nullptr);
        glShaderSource(f, 1, &kFS, nullptr);
        glCompileShader(v);
        glCompileShader(f);
        GLuint p = glCreateProgram();
        glAttachShader(p, v);
        glAttachShader(p, f);
        glLinkProgram(p);
        GLint lok = 0;
        glGetProgramiv(p, 0x8B82, &lok);
        if (!lok) {
            char buf[4096] = {0};
            GLsizei len = 0;
            glGetProgramInfoLog(p, sizeof(buf), &len, buf);
            printf("link log: %s\n", buf);
        }
        TGLMT_CHECK(lok != 0, "link program struct IO OK");
        if (lok) {
            auto it = ctx.programs.find(p);
            TGLMT_CHECK(it != ctx.programs.end(), "program có trong Context");
            if (it != ctx.programs.end()) {
                printf("VS MSL (đoạn struct):\n");
                const std::string& vm = it->second.vertexMSL;
                size_t pos = vm.find("Params");
                if (pos != std::string::npos)
                    printf("%s\n", vm.substr(pos > 200 ? pos - 200 : 0, 900).c_str());
                if (system("xcrun --find metal >/dev/null 2>&1") != 0) {
                    printf("SKIP cổng xcrun metal (thiếu toolchain)\n");
                } else {
                    auto gate = [](const char* tag, const std::string& msl) {
                        std::string path = std::string("/tmp/tglmt_structio_") + tag + ".metal";
                        { std::ofstream o(path); o << msl; }
                        std::string cmd = "xcrun -sdk macosx metal -c " + path + " -o " + path + ".air 2>/tmp/tglmt_structio_err.txt";
                        int rc = system(cmd.c_str());
                        if (rc != 0) {
                            std::ifstream e("/tmp/tglmt_structio_err.txt");
                            std::string err((std::istreambuf_iterator<char>(e)), std::istreambuf_iterator<char>());
                            printf("metal %s lỗi:\n%s\n", tag, err.c_str());
                        }
                        return rc == 0;
                    };
                    TGLMT_CHECK(gate("vs", it->second.vertexMSL), "VS MSL biên dịch sạch bằng xcrun metal");
                    TGLMT_CHECK(gate("fs", it->second.fragmentMSL), "FS MSL biên dịch sạch bằng xcrun metal");
                }
            }
        }
        glDeleteProgram(p);
        glDeleteShader(v);
        glDeleteShader(f);
    }
    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
