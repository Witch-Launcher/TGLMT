// test_stride4_pipeline_apple.cpp — Hồi quy flicker nước (logTGLMT
// 2026-12-11): VAO interleaved stride 27 byte (biến thể POSITION_COLOR_TEX_
// NORMAL của MC: 3f+4ub+2f+3b) khiến Metal từ chối tạo pipeline
// ("Vertex buffer stride is not a multiple of 4 bytes") → draw bị drop
// MỌI lần thử (740 lần trong log, noPipe=740) → bề mặt lúc hiện lúc ẩn
// tuỳ đường vẽ thay thế còn sống hay không.
//
// Test: quad indexed stride 27, màu đỏ thuần. Kỳ vọng center pixel đỏ và
// counter noPipeline không tăng. Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec3 Position;\n"
    "layout(location=1) in vec4 Color;\n"
    "layout(location=2) in vec2 UV0;\n"
    "layout(location=3) in vec3 Normal;\n"
    "out vec4 vColor;\n"
    "out vec2 vUv;\n"
    "void main(){\n"
    "    gl_Position = vec4(Position + Normal * 0.0, 1.0);\n"
    "    vColor = Color;\n"
    "    vUv = UV0;\n"
    "}\n";
const char* kFS =
    "#version 330 core\n"
    "in vec4 vColor;\n"
    "in vec2 vUv;\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = vColor + vec4(vUv * 0.0, 0.0, 0.0); }\n";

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

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_stride4_pipeline_apple SKIP: no MTL device\n");
        return 77;
    }

    auto target = ctx.device->makeRenderTarget(64, 64, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được render target 64x64");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    GLuint vs = CompileShader(0x8B31, kVS);
    GLuint fs = CompileShader(0x8B30, kFS);
    TGLMT_CHECK(vs && fs, "VS/FS compile PASS");
    if (!vs || !fs) return TGLMT_RESULT;
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    GLint linked = 0;
    glGetProgramiv(prog, 0x8B82, &linked);
    TGLMT_CHECK(linked == GL_TRUE, "program link PASS");
    if (!linked) {
        char buf[2048] = {0};
        glGetProgramInfoLog(prog, sizeof(buf), nullptr, buf);
        printf("link log: %s\n", buf);
        return TGLMT_RESULT;
    }

    // 4 đỉnh × 27 byte: [pos 3f][color 4ub][uv 2f][normal 3b], quad [-0.9,0.9].
    const float corners[4][2] = {{-0.9f, -0.9f}, {0.9f, -0.9f}, {-0.9f, 0.9f}, {0.9f, 0.9f}};
    const uint32_t kStride = 27;
    std::vector<uint8_t> verts(4 * kStride, 0);
    for (int i = 0; i < 4; ++i) {
        uint8_t* v = verts.data() + i * kStride;
        float pos[3] = {corners[i][0], corners[i][1], 0.0f};
        memcpy(v + 0, pos, sizeof(pos));
        const uint8_t col[4] = {255, 0, 0, 255}; // đỏ thuần, normalized
        memcpy(v + 12, col, 4);
        float uv[2] = {0.25f, 0.75f};
        memcpy(v + 16, uv, sizeof(uv));
        const int8_t nrm[3] = {0, 0, 1};
        memcpy(v + 24, nrm, 3);
    }
    const uint16_t idx[6] = {0, 1, 2, 2, 1, 3};

    GLuint vbo = 0, ibo = 0, vao = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892 /*ARRAY_BUFFER*/, vbo);
    glBufferData(0x8892, (GLsizeiptr)verts.size(), verts.data(), 0x88E4 /*STATIC_DRAW*/);
    glGenBuffers(1, &ibo);
    glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, ibo);
    glBufferData(0x8893, (GLsizeiptr)sizeof(idx), idx, 0x88E4);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glBindBuffer(0x8892, vbo);
    glBindBuffer(0x8893, ibo);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, 0x1406 /*FLOAT*/, GL_FALSE, (GLsizei)kStride, (const void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, 0x1401 /*UNSIGNED_BYTE*/, GL_TRUE, (GLsizei)kStride, (const void*)12);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, 0x1406, GL_FALSE, (GLsizei)kStride, (const void*)16);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, 0x1400 /*BYTE*/, GL_TRUE, (GLsizei)kStride, (const void*)24);

    glUseProgram(prog);
    glViewport(0, 0, 64, 64);
    const uint64_t noPipeBefore = ctx.appleStats.noPipeline;
    const uint64_t expandedBefore = ctx.appleStats.strideExpanded;

    for (int iter = 0; iter < 2; ++iter) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(0x00004000 /*COLOR_BUFFER_BIT*/);
        glDrawElements(0x0004 /*TRIANGLES*/, 6, 0x1403 /*UNSIGNED_SHORT*/, (const void*)0);
        unsigned char px[4] = {0, 0, 0, 0};
        glReadPixels(32, 32, 1, 1, 0x1908 /*RGBA*/, 0x1401 /*UNSIGNED_BYTE*/, px);
        char msg[128];
        snprintf(msg, sizeof(msg),
                 "lần %d: center pixel phải đỏ thuần (được %u,%u,%u,%u)",
                 iter, px[0], px[1], px[2], px[3]);
        TGLMT_CHECK(px[0] == 255 && px[1] == 0 && px[2] == 0 && px[3] == 255, msg);
    }
    char msg2[128];
    snprintf(msg2, sizeof(msg2), "noPipeline delta phải 0 (được +%llu)",
             (unsigned long long)(ctx.appleStats.noPipeline - noPipeBefore));
    TGLMT_CHECK(ctx.appleStats.noPipeline == noPipeBefore, msg2);
    // macOS Metal chấp nhận stride 27 nên pixel ở trên một mình không bắt được
    // lỗi iOS — đường giãn stride phải thực sự chạy (đây là thứ cứu draw trên
    // A11 nơi PSO bị từ chối).
    char msg3[128];
    snprintf(msg3, sizeof(msg3), "stride 27 phải được giãn trước khi tạo pipeline (delta=%llu)",
             (unsigned long long)(ctx.appleStats.strideExpanded - expandedBefore));
    TGLMT_CHECK(ctx.appleStats.strideExpanded > expandedBefore, msg3);

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
