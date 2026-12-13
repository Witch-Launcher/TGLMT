// test_cube_orientation_apple.cpp — Ánh xạ hướng→(mặt,cột,hàng) của
// samplerCube GL→Metal phải khớp GL spec Table 8.19 (major axis + sc/tc).
// Mỗi mặt 4×4 được mã hoá: R=cột*85, G=hàng*85 (hàng theo thứ tự upload),
// B=mặt*43. Test in bảng thực tế vs kỳ vọng GL cho 6 hướng trục + 24 hướng
// chéo (4 quadrant/mặt) và assert toàn bộ. Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kVS =
    "#version 330 core\n"
    "layout(location=0) in vec2 Pos;\n"
    "uniform vec3 uDir;\n"
    "out vec3 vDir;\n"
    "void main(){ gl_Position = vec4(Pos, 0.0, 1.0); vDir = uDir; }\n";
const char* kFS =
    "#version 330 core\n"
    "uniform samplerCube Sampler0;\n"
    "in vec3 vDir;\n"
    "out vec4 fragColor;\n"
    "void main(){ fragColor = texture(Sampler0, vDir); }\n";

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

// Kỳ vọng theo GL spec Table 8.19: trả {face 0..5, col 0..3, row 0..3}.
// row theo thứ tự upload của glTex(Sub)Image2D (hàng dữ liệu đầu = t nhỏ).
void GlExpected(float x, float y, float z, int* face, int* col, int* row) {
    float ax = std::fabs(x), ay = std::fabs(y), az = std::fabs(z);
    float sc = 0, tc = 0, ma = 1;
    if (ax >= ay && ax >= az) {
        *face = (x >= 0) ? 0 : 1;
        sc = (x >= 0) ? -z : z; tc = -y; ma = ax;
    } else if (ay >= az) {
        *face = (y >= 0) ? 2 : 3;
        sc = x; tc = (y >= 0) ? z : -z; ma = ay;
    } else {
        *face = (z >= 0) ? 4 : 5;
        sc = (z >= 0) ? x : -x; tc = -y; ma = az;
    }
    float u = 0.5f * (sc / ma + 1.0f);
    float v = 0.5f * (tc / ma + 1.0f);
    *col = (int)(u * 4.0f); if (*col > 3) *col = 3;
    *row = (int)(v * 4.0f); if (*row > 3) *row = 3;
}

struct Resolved { int face, col, row; };
Resolved Decode(unsigned char r, unsigned char g, unsigned char b) {
    auto nearest = [](int v, const int* table, int n) {
        int best = 0, bd = 1 << 30;
        for (int i = 0; i < n; ++i) { int d = std::abs(v - table[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    };
    static const int kColRow[4] = {0, 85, 170, 255};
    static const int kFace[6] = {0, 43, 86, 129, 172, 215};
    return {nearest(b, kFace, 6), nearest(r, kColRow, 4), nearest(g, kColRow, 4)};
}

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_cube_orientation_apple SKIP: no MTL device\n");
        return 77;
    }

    auto target = ctx.device->makeRenderTarget(16, 16, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    // Cube 4x4: texel(row,col) mặt f = (col*85, row*85, f*43, 255).
    GLuint cube = 0;
    glGenTextures(1, &cube);
    glBindTexture(0x8513 /*CUBE_MAP*/, cube);
    glTexParameteri(0x8513, 0x2801 /*MIN_FILTER*/, 0x2600 /*NEAREST*/);
    glTexParameteri(0x8513, 0x2800 /*MAG_FILTER*/, 0x2600);
    glTexParameteri(0x8513, 0x2802 /*WRAP_S*/, 0x2901 /*CLAMP_TO_EDGE*/);
    glTexParameteri(0x8513, 0x2803 /*WRAP_T*/, 0x2901);
    glTexParameteri(0x8513, 0x2804 /*WRAP_R*/, 0x2901);
    for (int f = 0; f < 6; ++f) {
        std::vector<unsigned char> data(4 * 4 * 4);
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col) {
                unsigned char* p = &data[(row * 4 + col) * 4];
                p[0] = (unsigned char)(col * 85);
                p[1] = (unsigned char)(row * 85);
                p[2] = (unsigned char)(f * 43);
                p[3] = 255;
            }
        glTexImage2D(0x8515 + (GLenum)f, 0, 0x8058 /*RGBA8*/, 4, 4, 0,
                     0x1908 /*RGBA*/, 0x1401 /*UNSIGNED_BYTE*/, data.data());
    }
    TGLMT_CHECK(glGetError() == 0, "cube upload không lỗi");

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
    TGLMT_CHECK(linked == GL_TRUE, "link PASS (samplerCube)");
    if (!linked) {
        char buf[2048] = {0};
        glGetProgramInfoLog(prog, sizeof(buf), nullptr, buf);
        printf("link log: %s\n", buf);
        return TGLMT_RESULT;
    }

    // Fullscreen triangle strip qua 2 tam giác (Pos trong NDC).
    const float quad[12] = {-1,-1, 1,-1, -1,1, -1,1, 1,-1, 1,1};
    GLuint vbo = 0, vao = 0;
    glGenBuffers(1, &vbo);
    glBindBuffer(0x8892, vbo);
    glBufferData(0x8892, sizeof(quad), quad, 0x88E4);
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, 0x1406, GL_FALSE, 0, nullptr);
    glUseProgram(prog);
    glActiveTexture(0x84C0);
    glBindTexture(0x8513, cube);
    GLint locDir = glGetUniformLocation(prog, "uDir");
    GLint locSamp = glGetUniformLocation(prog, "Sampler0");
    glUniform1i(locSamp, 0);
    glViewport(0, 0, 16, 16);
    glDisable(0x0B71); glDisable(0x0BE2); glDisable(0x0B90);

    struct DirCase { float x, y, z; const char* tag; };
    std::vector<DirCase> cases;
    // 6 hướng trục (chỉ kiểm mặt).
    cases.push_back({1,0,0,"+X"}); cases.push_back({-1,0,0,"-X"});
    cases.push_back({0,1,0,"+Y"}); cases.push_back({0,-1,0,"-Y"});
    cases.push_back({0,0,1,"+Z"}); cases.push_back({0,0,-1,"-Z"});
    // 24 hướng chéo: major 1.0 theo từng trục có dấu × (±0.6,±0.6).
    const float axes[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    const float signs[2] = {-0.6f, 0.6f};
    for (auto& a : axes) {
        int majorIdx = (a[0] != 0) ? 0 : (a[1] != 0) ? 1 : 2;
        int minors[2], mi = 0;
        for (int k = 0; k < 3; ++k) if (k != majorIdx) minors[mi++] = k;
        for (float s1 : signs) for (float s2 : signs) {
            float d[3] = {a[0], a[1], a[2]};
            d[minors[0]] = s1; d[minors[1]] = s2;
            cases.push_back({d[0], d[1], d[2], "diag"});
        }
    }

    auto runPass = [&](GLuint cubeTex, const char* tag, bool exact) {
        glBindTexture(0x8513, cubeTex);
        for (auto& dc : cases) {
            glUniform3f(locDir, dc.x, dc.y, dc.z);
            glClearColor(0, 0, 0, 1);
            glClear(0x00004000);
            glDrawArrays(0x0004 /*TRIANGLES*/, 0, 6);
            unsigned char px[4] = {0,0,0,0};
            glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, px);
            Resolved got = Decode(px[0], px[1], px[2]);
            int ef, ec, er;
            GlExpected(dc.x, dc.y, dc.z, &ef, &ec, &er);
            bool isAxis = (dc.tag[0] != 'd');
            bool faceOk = got.face == ef;
            bool cellOk = faceOk && (isAxis || (got.col == ec && got.row == er));
            printf("[%s] dir(%+.1f,%+.1f,%+.1f) %-4s expect f%d c%d r%d | got f%d c%d r%d pixel(%u,%u,%u) %s\n",
                   tag, dc.x, dc.y, dc.z, dc.tag, ef, ec, er, got.face, got.col, got.row,
                   px[0], px[1], px[2], cellOk ? "OK" : "MISMATCH");
            TGLMT_CHECK(faceOk, "cube: chọn đúng mặt theo hướng trục");
            if (!isAxis) TGLMT_CHECK(got.col == ec && got.row == er, "cube: đúng (cột,hàng) trong mặt theo Table 8.19");
            if (exact) {
                // NEAREST + uv của hướng chéo nằm gọn trong 1 texel → byte phải khớp
                // tuyệt đối (không dung sai nearest-decode như pass 1).
                TGLMT_CHECK(px[2] == (unsigned char)(ef * 43), "cube-exact: kênh mặt khớp tuyệt đối");
                if (!isAxis)
                    TGLMT_CHECK(px[0] == (unsigned char)(ec * 85) && px[1] == (unsigned char)(er * 85),
                                "cube-exact: texel (cột,hàng) khớp tuyệt đối");
            }
        }
    };
    runPass(cube, "teximage", false);

    // Pass 2: chuỗi đúng như Minecraft 1.21 — TexImage NULL x6 mặt rồi
    // TexSubImage2D từng mặt (đường này chưa test nào phủ trước đây).
    GLuint cube2 = 0;
    glGenTextures(1, &cube2);
    glBindTexture(0x8513, cube2);
    glTexParameteri(0x8513, 0x2801, 0x2600);
    glTexParameteri(0x8513, 0x2800, 0x2600);
    glTexParameteri(0x8513, 0x2802, 0x2901);
    glTexParameteri(0x8513, 0x2803, 0x2901);
    glTexParameteri(0x8513, 0x2804, 0x2901);
    for (int f = 0; f < 6; ++f)
        glTexImage2D(0x8515 + (GLenum)f, 0, 0x8058, 4, 4, 0, 0x1908, 0x1401, nullptr);
    TGLMT_CHECK(glGetError() == 0, "cube2: TexImage NULL x6 không lỗi");
    for (int f = 0; f < 6; ++f) {
        std::vector<unsigned char> data(4 * 4 * 4);
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 4; ++col) {
                unsigned char* p = &data[(row * 4 + col) * 4];
                p[0] = (unsigned char)(col * 85);
                p[1] = (unsigned char)(row * 85);
                p[2] = (unsigned char)(f * 43);
                p[3] = 255;
            }
        glTexSubImage2D(0x8515 + (GLenum)f, 0, 0, 0, 4, 4, 0x1908, 0x1401, data.data());
    }
    TGLMT_CHECK(glGetError() == 0, "cube2: TexSubImage2D x6 mặt không lỗi");
    runPass(cube2, "null+texsub", true);

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
