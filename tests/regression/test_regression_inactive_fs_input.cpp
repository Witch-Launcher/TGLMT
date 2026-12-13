// test_regression_inactive_fs_input.cpp — Hồi quy crash Minecraft 1.21.11
// (logTGLMT 2026-12-11, iPhone 8 Plus / A11):
//
//   Couldn't compile program for pipeline minecraft:pipeline/text_background:
//   Error encountered when linking program containing VS
//   minecraft:core/rendertype_text_background and FS
//   minecraft:core/rendertype_text_background. Log output:
//   error: fragment input not written by vertex: texCoord0
//   → Failed to load required shader programs: - minecraft:pipeline/text_background
//
// Nguyên nhân: 1.21.11 `rendertype_text_background.fsh` khai
// `in vec2 texCoord0;` nhưng KHÔNG dùng nó trong main (inactive input),
// còn `.vsh` không output `texCoord0`. Desktop GL cho link OK trong trường
// hợp này: chỉ input ACTIVE (được đọc tĩnh trong FS) mới bắt buộc phải có
// VS output khớp tên/kiểu (GL 4.6 spec §7.4 / GLSL 4.60 §4.3.4).
//
// Converter handmade (`glsl_to_msl.cpp`) đã strip FS input không đọc từ
// reflection+struct MSL. Nhưng shader `#version 330` core đi đường
// glslang+SPIRV-Cross (`glsl_to_msl_spirv.cpp`, D-013/D-015: SPIRV-only cho
// VS/FS core ≥330) — reflection `stage_inputs` ở đó KHÔNG lọc inactive
// (chỉ sampled/storage image, uniform/storage buffer, atomic được lọc
// theo active-interface-variables) ⇒ link (gl_program.cpp) từ chối cặp.
//
// Test này khoá cả 3 phía:
//  1. Cặp tối thiểu có FS input inactive không có VS output → link PASS,
//     và MSL fragment không còn field input đó (Metal sẽ từ chối pipeline
//     nếu field còn mà VS không ghi).
//  2. Cặp shader NGUYÊN BẢN 1.21.11 rendertype_text_background (kèm
//     #moj_import inline từ corpus) → link PASS.
//  3. Negative control: FS input ACTIVE (đọc thật trong main) mà VS không
//     ghi → link vẫn FAIL với đúng thông điệp. (Chặn kiểu "fix" nới lỏng
//     mù quáng bỏ qua mọi unmatched input.)
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#ifndef TGLMT_CORPUS_DIR
#define TGLMT_CORPUS_DIR "tests/corpus/mc-26.1.2-shaders"
#endif

using namespace tglmt;
using namespace tglmt::gl;

namespace {

std::string ReadFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Inline `#moj_import <minecraft:name.glsl>` từ corpus include/ như
// Blaze3D/test_mc_corpus làm.
std::string InlineImports(const std::string& src, const std::string& incDir) {
    std::istringstream iss(src);
    std::string line, out;
    while (std::getline(iss, line)) {
        std::string t = line;
        size_t s = t.find_first_not_of(" \t\r");
        if (s != std::string::npos) t = t.substr(s);
        if (t.rfind("#moj_import", 0) == 0) {
            size_t a = t.find('<'), b = t.find('>');
            std::string ref = (a != std::string::npos && b != std::string::npos && b > a)
                                  ? t.substr(a + 1, b - a - 1)
                                  : "";
            size_t colon = ref.find(':');
            std::string name = (colon == std::string::npos) ? ref : ref.substr(colon + 1);
            std::string body = ReadFile(incDir + "/" + name);
            if (body.empty()) {
                printf("test: missing import %s (incDir=%s)\n", ref.c_str(), incDir.c_str());
                out += "\n";
                continue;
            }
            out += body + "\n";
            continue;
        }
        out += line + "\n";
    }
    return out;
}

struct CompileResult {
    GLuint shader = 0;
    bool ok = false;
    std::string log;
};

CompileResult Compile(GLenum stage, const std::string& src) {
    CompileResult r;
    r.shader = glCreateShader(stage);
    const char* p = src.c_str();
    glShaderSource(r.shader, 1, &p, nullptr);
    glCompileShader(r.shader);
    GLint ok = 0;
    glGetShaderiv(r.shader, 0x8B81 /*GL_COMPILE_STATUS*/, &ok);
    r.ok = ok != 0;
    if (!r.ok) {
        char buf[2048] = {0};
        GLsizei len = 0;
        glGetShaderInfoLog(r.shader, sizeof(buf), &len, buf);
        r.log = buf;
    }
    return r;
}

struct LinkResult {
    GLuint program = 0;
    bool ok = false;
    std::string log;
};

LinkResult Link(GLuint vs, GLuint fs) {
    LinkResult r;
    r.program = glCreateProgram();
    glAttachShader(r.program, vs);
    glAttachShader(r.program, fs);
    glLinkProgram(r.program);
    GLint ok = 0;
    glGetProgramiv(r.program, 0x8B82 /*GL_LINK_STATUS*/, &ok);
    r.ok = ok != 0;
    if (!r.ok) {
        char buf[2048] = {0};
        GLsizei len = 0;
        glGetProgramInfoLog(r.program, sizeof(buf), &len, buf);
        r.log = buf;
    }
    return r;
}

} // namespace

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    // ---- 1. Tối thiểu: FS input inactive, VS không output -------------------
    {
        const char* vsSrc = R"(#version 330 core
in vec3 Position;
in vec4 Color;
out vec4 vertexColor;
void main() {
    gl_Position = vec4(Position, 1.0);
    vertexColor = Color;
}
)";
        const char* fsSrc = R"(#version 330 core
in vec4 vertexColor;
in vec2 texCoord0;
out vec4 fragColor;
void main() {
    fragColor = vertexColor;
}
)";
        CompileResult vs = Compile(0x8B31, vsSrc);
        TGLMT_CHECK(vs.ok, "case1: VS compile PASS");
        if (!vs.ok) printf("  VS log: %s\n", vs.log.c_str());
        CompileResult fs = Compile(0x8B30, fsSrc);
        TGLMT_CHECK(fs.ok, "case1: FS compile PASS");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());

        LinkResult lk = Link(vs.shader, fs.shader);
        TGLMT_CHECK(lk.ok, "case1: link PASS với FS input inactive texCoord0");
        if (!lk.ok) printf("  LINK log: %s\n", lk.log.c_str());
        if (lk.ok) {
            const std::string& fmsl = ctx.programs[lk.program].fragmentMSL;
            // Field input còn sót trong MSL struct mà VS không ghi ⇒ Metal
            // `newRenderPipelineState` từ chối ("fragment input not
            // written") dù link GL qua. Phải bị loại khỏi MSL.
            TGLMT_CHECK(fmsl.find("texCoord0") == std::string::npos,
                        "case1: fragment MSL không còn field texCoord0 inactive");
            TGLMT_CHECK(fmsl.find("vertexColor") != std::string::npos,
                        "case1: fragment MSL vẫn giữ varying đang dùng vertexColor");
        }
    }

    // ---- 2. Nguyên bản 1.21.11 rendertype_text_background -------------------
    {
        const char* vsSrc = R"(#version 330

#moj_import <minecraft:fog.glsl>
#moj_import <minecraft:dynamictransforms.glsl>
#moj_import <minecraft:projection.glsl>

in vec3 Position;
in vec4 Color;
in ivec2 UV2;

uniform sampler2D Sampler2;

out float sphericalVertexDistance;
out float cylindricalVertexDistance;
out vec4 vertexColor;

void main() {
    gl_Position = ProjMat * ModelViewMat * vec4(Position, 1.0);

    sphericalVertexDistance = fog_spherical_distance(Position);
    cylindricalVertexDistance = fog_cylindrical_distance(Position);
    vertexColor = Color * texelFetch(Sampler2, UV2 / 16, 0);
}
)";
        const char* fsSrc = R"(#version 330

#moj_import <minecraft:fog.glsl>
#moj_import <minecraft:dynamictransforms.glsl>

uniform sampler2D Sampler0;

in float sphericalVertexDistance;
in float cylindricalVertexDistance;
in vec4 vertexColor;
in vec2 texCoord0;

out vec4 fragColor;

void main() {
    vec4 color = vertexColor * ColorModulator;
    if (color.a < 0.1) {
        discard;
    }
    fragColor = apply_fog(color, sphericalVertexDistance, cylindricalVertexDistance, FogEnvironmentalStart, FogEnvironmentalEnd, FogRenderDistanceStart, FogRenderDistanceEnd, FogColor);
}
)";
        const std::string incDir = std::string(TGLMT_CORPUS_DIR) + "/include";
        CompileResult vs = Compile(0x8B31, InlineImports(vsSrc, incDir));
        TGLMT_CHECK(vs.ok, "case2 (1.21.11 text_background): VS compile PASS");
        if (!vs.ok) printf("  VS log: %s\n", vs.log.c_str());
        CompileResult fs = Compile(0x8B30, InlineImports(fsSrc, incDir));
        TGLMT_CHECK(fs.ok, "case2 (1.21.11 text_background): FS compile PASS");
        if (!fs.ok) printf("  FS log: %s\n", fs.log.c_str());

        LinkResult lk = Link(vs.shader, fs.shader);
        TGLMT_CHECK(lk.ok, "case2 (1.21.11 text_background): link PASS");
        if (!lk.ok) printf("  LINK log: %s\n", lk.log.c_str());
        if (lk.ok) {
            const std::string& fmsl = ctx.programs[lk.program].fragmentMSL;
            TGLMT_CHECK(fmsl.find("texCoord0") == std::string::npos,
                        "case2: fragment MSL không còn field texCoord0 inactive");
        }
    }

    // ---- 3. Negative control: FS input ACTIVE nhưng VS không ghi ------------
    {
        const char* vsSrc = R"(#version 330 core
in vec3 Position;
in vec4 Color;
out vec4 vertexColor;
void main() {
    gl_Position = vec4(Position, 1.0);
    vertexColor = Color;
}
)";
        // texCoord0 được ĐỌC thật trong main ⇒ active ⇒ thiếu VS output là
        // lỗi link đúng spec, không được nới lỏng.
        const char* fsSrc = R"(#version 330 core
uniform sampler2D Sampler0;
in vec4 vertexColor;
in vec2 texCoord0;
out vec4 fragColor;
void main() {
    fragColor = texture(Sampler0, texCoord0) * vertexColor;
}
)";
        CompileResult vs = Compile(0x8B31, vsSrc);
        CompileResult fs = Compile(0x8B30, fsSrc);
        TGLMT_CHECK(vs.ok && fs.ok, "case3: cả VS/FS compile PASS");
        LinkResult lk = Link(vs.shader, fs.shader);
        TGLMT_CHECK(!lk.ok, "case3: link FAIL khi FS input active thiếu VS output");
        TGLMT_CHECK(lk.log.find("texCoord0") != std::string::npos,
                    "case3: infoLog nêu tên varying thiếu texCoord0");
        if (lk.ok) printf("  (link đáng lẽ phải fail nhưng lại PASS)\n");
    }

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
