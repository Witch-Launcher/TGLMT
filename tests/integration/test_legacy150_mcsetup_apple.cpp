// test_legacy150_mcsetup_apple.cpp — E2E đường #version 150 với shader THẬT
// của Minecraft 1.20.1 + chuỗi setup attribute ĐÚNG của Blaze3D 1.20.1
// (decompile CFR 0.152 từ client-1.20.1.jar; mojmap -> obf):
//
//   GlStateManager (không obfuscate):
//     _glBindAttribLocation(prog,loc,name) -> GL20.glBindAttribLocation
//       GlStateManager.java:302-305
//     _vertexAttribPointer(i,size,type,norm,stride,off) -> GL20.glVertexAttribPointer
//       GlStateManager.java:700-703
//     _vertexAttribIPointer -> GL30.glVertexAttribIPointer :705-708
//     _enableVertexAttribArray(i) -> GL20 :710-713
//     _disableVertexAttribArray(i) -> GL20 :715-718
//   ShaderInstance (fki) ctor: fki.java:173-180 — vòng lặp BindAttribLocation
//     chạy trên VERTEX FORMAT (eio.d() = getElementAttributeNames(), thứ tự
//     ImmutableMap), KHÔNG chạy trên danh sách "attributes" của JSON
//     (rendertype_gui.json chỉ liệt kê ["Color"] nhưng Position vẫn được bind
//     loc 0 vì format POSITION_COLOR = {Position, Color}).
//     eia.a(prog,idx,name) = Uniform.glBindAttribLocation (eia.java:83-85)
//       -> GlStateManager._glBindAttribLocation.
//     Sau vòng bind: ehy.b(this) (ProgramManager.link, ehy.java:41-50):
//     attach VS/FS (fki.e(), fki.java:434-437) rồi glLinkProgram (:44).
//   VertexBuffer (eim) uploadVertexBuffer: eim.java:49-65; private a() :67-84:
//     nếu format đổi so với cache của VB này: format cũ clearBufferState() (:71),
//     _glBindBuffer(ARRAY_BUFFER=34962, vb) (:73),
//     format mới setupBufferState() (:74 — TRƯỚC glBufferData :81).
//     VAO của VB đã được bind trước upload (BufferUploader eif: bindImmediateBuffer
//     eif.java:67-72 -> eim.a() bind VAO eim.java:100-103, rồi d() upload :50-59).
//   VertexFormat (eio): ctor :30-39 tính offsets tích luỹ + vertexSize (stride);
//     _setupBufferState h() :87-93 vòng loc i=0..n-1:
//       element.setupBufferState(loc=i, offset=offsets[i], stride=vertexSize)
//       -> eip.a(count,type.glType,stride,offset,elemIndex,loc) eip.java:86-88
//       -> Usage lambda (eip$b): _enableVertexAttribArray(loc) TRƯỚC
//          _vertexAttribPointer(loc,count,glType,normalized,stride,offset).
//     Các Usage (eip$b.java): Position norm=false (:13-16), Normal norm=true
//     (:17-20), Color norm=true (:21-24), UV: FLOAT->Pointer norm=false /
//     khác->IPointer (:25-32), Padding no-op (:33), Generic norm=false (:34-37).
//     clearBufferState: disable từng loc cũ (eio.i() :103-109).
//   DefaultVertexFormat (eih): ELEMENT_POSITION=float3 (:12), ELEMENT_COLOR=
//     ubyte4 (:13), ELEMENT_UV0=float2 (:14); POSITION_COLOR={Position,Color}
//     (:25, stride 16, Color@12), POSITION_TEX_COLOR={Position,UV0,Color}
//     (:30, stride 24, UV0@12, Color@20 — pos12+uv8).
//   => MC dùng DUY NHẤT đường classic interleaved 1 buffer: stride = format
//      stride (không phải 0/tight), offset tích luỹ, loc = chỉ số vòng lặp
//      theo thứ tự phần tử của format. Không bao giờ dùng buffer riêng.
//
// Shader thật inline nguyên văn từ jar (assets/minecraft/shaders/core/):
//   rendertype_gui.vsh/.fsh (bản 1.20.1 của "gui"): VS uniform mat4
//     ModelViewMat, mat4 ProjMat; FS uniform vec4 ColorModulator; in vec3
//     Position, in vec4 Color -> out vec4 vertexColor; FS discard a==0,
//     fragColor = color * ColorModulator. Format: POSITION_COLOR.
//   position_tex_color.vsh/.fsh: VS uniform mat4 ModelViewMat, mat4 ProjMat;
//     in vec3 Position, in vec2 UV0, in vec4 Color -> texCoord0, vertexColor;
//     FS uniform sampler2D Sampler0, vec4 ColorModulator; discard a<0.1,
//     fragColor = tex*vertexColor*ColorModulator. Format POSITION_TEX_COLOR.
//
// Ca C (VAO reuse): cùng VAO, clearBufferState format cũ (disable loc 0,1)
// rồi setup format mới (POSITION_TEX_COLOR) trên buffer mới — đúng nhánh
// đổi-format của eim.a() :69-75. Mục tiêu: phân biệt bug binding/settle-state
// ở đường interleaved của MC với bug separate-buffer của test tint.
//
// Thiếu MTL device -> SKIP 77. Render target 16x16 như cube_orientation test.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace tglmt;
using namespace tglmt::gl;

namespace {

const char* kGuiVS =
    "#version 150\n"
    "\n"
    "in vec3 Position;\n"
    "in vec4 Color;\n"
    "\n"
    "uniform mat4 ModelViewMat;\n"
    "uniform mat4 ProjMat;\n"
    "\n"
    "out vec4 vertexColor;\n"
    "\n"
    "void main() {\n"
    "    gl_Position = ProjMat * ModelViewMat * vec4(Position, 1.0);\n"
    "\n"
    "    vertexColor = Color;\n"
    "}\n";
const char* kGuiFS =
    "#version 150\n"
    "\n"
    "in vec4 vertexColor;\n"
    "\n"
    "uniform vec4 ColorModulator;\n"
    "\n"
    "out vec4 fragColor;\n"
    "\n"
    "void main() {\n"
    "    vec4 color = vertexColor;\n"
    "    if (color.a == 0.0) {\n"
    "        discard;\n"
    "    }\n"
    "    fragColor = color * ColorModulator;\n"
    "}\n";

const char* kPtcVS =
    "#version 150\n"
    "\n"
    "in vec3 Position;\n"
    "in vec2 UV0;\n"
    "in vec4 Color;\n"
    "\n"
    "uniform mat4 ModelViewMat;\n"
    "uniform mat4 ProjMat;\n"
    "\n"
    "out vec2 texCoord0;\n"
    "out vec4 vertexColor;\n"
    "\n"
    "void main() {\n"
    "    gl_Position = ProjMat * ModelViewMat * vec4(Position, 1.0);\n"
    "\n"
    "    texCoord0 = UV0;\n"
    "    vertexColor = Color;\n"
    "}\n";
const char* kPtcFS =
    "#version 150\n"
    "\n"
    "uniform sampler2D Sampler0;\n"
    "\n"
    "uniform vec4 ColorModulator;\n"
    "\n"
    "in vec2 texCoord0;\n"
    "in vec4 vertexColor;\n"
    "\n"
    "out vec4 fragColor;\n"
    "\n"
    "void main() {\n"
    "    vec4 color = texture(Sampler0, texCoord0) * vertexColor;\n"
    "    if (color.a < 0.1) {\n"
    "        discard;\n"
    "    }\n"
    "    fragColor = color * ColorModulator;\n"
    "}\n";

GLuint Compile(GLenum t, const char* s) {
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

// Link đúng như ShaderInstance: BindAttribLocation (theo thứ tự VERTEX FORMAT)
// TRƯỚC attach+link (fki.java:173-182, ehy.java:41-50).
GLuint LinkMC(const char* vsSrc, const char* fsSrc,
              const std::vector<std::pair<GLuint, const char*>>& binds,
              const char* tag) {
    GLuint vs = Compile(0x8B31, vsSrc);
    GLuint fs = Compile(0x8B30, fsSrc);
    if (!vs || !fs) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    for (auto& b : binds) glBindAttribLocation(p, b.first, b.second);
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, 0x8B82, &ok);
    if (!ok) {
        char buf[2048] = {0};
        glGetProgramInfoLog(p, sizeof(buf), nullptr, buf);
        printf("link fail (%s): %s\n", tag, buf);
        return 0;
    }
    for (auto& b : binds) {
        GLint got = glGetAttribLocation(p, b.second);
        printf("  [%s] attrib %s -> loc %d (bind %u)\n", tag, b.second, (int)got, b.first);
        TGLMT_CHECK(got == (GLint)b.first, "BindAttribLocation theo format được tôn trọng sau link");
    }
    return p;
}

struct Elem {
    GLuint loc;
    GLint size;
    GLenum type;
    GLboolean norm;
    GLsizei stride;
    uintptr_t offset;
};

// Đúng VertexBuffer.uploadVertexBuffer (eim.java:67-84) + _setupBufferState
// (eio.java:87-93): VAO đã bind (caller), bind ARRAY_BUFFER, theo loc tăng:
// EnableVertexArray rồi VertexAttribPointer(stride=format stride, offset),
// SAU ĐÓ mới glBufferData. Index buffer riêng (eim.java:95-96 nhánh không
// sequential; ở đây nạp sẵn 1 lần).
void McUpload(GLuint vao, GLuint vbo, GLuint ibo,
              const void* verts, size_t vertsBytes,
              const unsigned short* idx, size_t idxBytes,
              const std::vector<Elem>& elems) {
    glBindVertexArray(vao);
    glBindBuffer(0x8892 /*ARRAY_BUFFER*/, vbo);
    for (auto& e : elems) {
        glEnableVertexAttribArray(e.loc);
        glVertexAttribPointer(e.loc, e.size, e.type, e.norm, e.stride,
                              (const void*)e.offset);
    }
    glBufferData(0x8892, (GLsizeiptr)vertsBytes, verts, 0x88E4 /*STATIC_DRAW*/);
    glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, ibo);
    glBufferData(0x8893, (GLsizeiptr)idxBytes, idx, 0x88E4);
}

void Ident4(float* m) { for (int i = 0; i < 16; ++i) m[i] = (i % 5 == 0) ? 1.0f : 0.0f; }

bool PxNear(const unsigned char* px, int r, int g, int b) {
    auto near1 = [](int a, int e) { return std::abs(a - e) <= 1; };
    printf("  pixel=(%u,%u,%u,%u) expect≈(%d,%d,%d)\n", px[0], px[1], px[2], px[3], r, g, b);
    return near1(px[0], r) && near1(px[1], g) && near1(px[2], b);
}

void DrainErrors() { while (glGetError() != 0) {} }

void Append(std::vector<unsigned char>& v, const void* p, size_t n) {
    const unsigned char* c = (const unsigned char*)p;
    v.insert(v.end(), c, c + n);
}

// Quad 4 đỉnh: (-1,-1),(1,-1),(1,1),(-1,1) z=0. MC Mode.QUADS qua
// drawElements; ở đây index hoá thành 2 tam giác (0,1,2, 0,2,3) — cùng dữ
// liệu đỉnh Builder sinh cho 1 quad, khác mỗi cách lập chỉ mục prim.
const float kPos[4][3] = {{-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, {-1, 1, 0}};
const float kUV[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
const unsigned short kIdx[6] = {0, 1, 2, 0, 2, 3};

} // namespace

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_legacy150_mcsetup_apple SKIP: no MTL device\n");
        return 77;
    }
    // MC desktop chạy Compatibility Profile (QUADS/blend legacy hợp lệ ở đó);
    // context mặc định của Context("apple") là 4.6 Core — chuyển sang
    // Compatibility để các ca D (đặc biệt GL_QUADS) được xét đúng profile MC dùng.
    {
        bool okProf = ctx.SetVersionProfile(4, 6, GlProfile::Compatibility, 0);
        TGLMT_CHECK(okProf, "SetVersionProfile(4.6 Compatibility) hợp lệ");
        const GLubyte* vs = glGetString(0x1F02 /*GL_VERSION*/);
        std::string vsCopy = vs ? (const char*)vs : "(null)";
        printf("context: %s\n", vsCopy.c_str());
    }

    auto target = ctx.device->makeRenderTarget(16, 16, metal::PixelFormat::RGBA8Unorm);
    TGLMT_CHECK(target != nullptr, "tạo được render target");
    if (!target) return 1;
    ctx.device->setDefaultRenderTarget(target);

    DrainErrors();

    // --- Programs: shader thật 1.20.1, bind theo VERTEX FORMAT trước link ---
    // rendertype_gui: format POSITION_COLOR = {Position@0, Color@1}.
    GLuint progGui = LinkMC(kGuiVS, kGuiFS, {{0, "Position"}, {1, "Color"}}, "gui");
    // position_tex_color: format POSITION_TEX_COLOR = {Position@0, UV0@1, Color@2}.
    GLuint progPtc = LinkMC(kPtcVS, kPtcFS,
                            {{0, "Position"}, {1, "UV0"}, {2, "Color"}}, "ptc");
    TGLMT_CHECK(progGui != 0 && progPtc != 0, "link shader thật 1.20.1 PASS");
    if (!progGui || !progPtc) return TGLMT_RESULT;

    // Dump reflection để đối chiếu khi FAIL (attribute loc + uniform layout).
    for (GLuint p : {progGui, progPtc}) {
        auto& pr = ctx.programs[p];
        printf("=== prog %u attribLoc ===\n", p);
        for (auto& kv : pr.attribLoc) printf("  %s -> loc %d\n", kv.first.c_str(), (int)kv.second);
        printf("=== prog %u uniformLayout (vsUB=%zu fsUB=%zu) ===\n", p, pr.vsUBSize, pr.fsUBSize);
        for (auto& e : pr.uniformLayout)
            printf("  %s %s off=%zu size=%zu loc=%d isVS=%d arr=%d\n", e.glslType.c_str(),
                   e.name.c_str(), e.offset, e.size, (int)e.loc, (int)e.isVS, e.arraySize);
    }

    // --- Texture 1x1 texel (128,64,255,255) cho position_tex_color ---
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(0x0DE1, tex);
    glTexParameteri(0x0DE1, 0x2801, 0x2600);
    glTexParameteri(0x0DE1, 0x2800, 0x2600);
    const unsigned char texel[4] = {128, 64, 255, 255};
    glTexImage2D(0x0DE1, 0, 0x8058, 1, 1, 0, 0x1908, 0x1401, texel);
    DrainErrors();

    glViewport(0, 0, 16, 16);
    glDisable(0x0B71); // DEPTH_TEST
    glDisable(0x0BE2); // BLEND (test attrib/uniform, không phải blend state)
    glDisable(0x0B90); // CULL_FACE

    float ident[16];
    Ident4(ident);

    auto setUniformsGui = [&](GLuint p, float r, float gg, float b, float a) {
        glUseProgram(p);
        GLint lMV = glGetUniformLocation(p, "ModelViewMat");
        GLint lP = glGetUniformLocation(p, "ProjMat");
        GLint lCM = glGetUniformLocation(p, "ColorModulator");
        TGLMT_CHECK(lMV >= 0 && lP >= 0 && lCM >= 0, "gui: loc ModelViewMat/ProjMat/ColorModulator hợp lệ");
        glUniformMatrix4fv(lMV, 1, GL_FALSE, ident);
        glUniformMatrix4fv(lP, 1, GL_FALSE, ident);
        glUniform4f(lCM, r, gg, b, a);
    };
    auto setUniformsPtc = [&](GLuint p, float r, float gg, float b, float a) {
        glUseProgram(p);
        GLint lMV = glGetUniformLocation(p, "ModelViewMat");
        GLint lP = glGetUniformLocation(p, "ProjMat");
        GLint lCM = glGetUniformLocation(p, "ColorModulator");
        GLint lS = glGetUniformLocation(p, "Sampler0");
        TGLMT_CHECK(lMV >= 0 && lP >= 0 && lCM >= 0 && lS >= 0,
                    "ptc: loc ModelViewMat/ProjMat/ColorModulator/Sampler0 hợp lệ");
        glUniformMatrix4fv(lMV, 1, GL_FALSE, ident);
        glUniformMatrix4fv(lP, 1, GL_FALSE, ident);
        glUniform4f(lCM, r, gg, b, a);
        glActiveTexture(0x84C0);
        glBindTexture(0x0DE1, tex);
        glUniform1i(lS, 0);
    };

    unsigned char px[4] = {0, 0, 0, 0};
    auto drawRead = [&]() {
        glClearColor(0, 0, 0, 1);
        glClear(0x00004000);
        glDrawElements(0x0004 /*TRIANGLES*/, 6, 0x1403 /*UNSIGNED_SHORT*/, nullptr);
        glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, px);
    };

    // ================= Ca A: rendertype_gui / POSITION_COLOR (stride 16) =====
    // Phần tử: Position float3 loc0 off0 norm=false; Color ubyte4 loc1 off12
    // norm=true. Màu đỉnh (255,128,64,255) mọi đỉnh.
    std::vector<unsigned char> guiVerts;
    for (int i = 0; i < 4; ++i) {
        Append(guiVerts, kPos[i], sizeof(kPos[i]));
        const unsigned char c[4] = {255, 128, 64, 255};
        Append(guiVerts, c, sizeof(c));
    }
    GLuint vaoA = 0, vboA = 0, iboA = 0;
    glGenVertexArrays(1, &vaoA);
    glGenBuffers(1, &vboA);
    glGenBuffers(1, &iboA);
    McUpload(vaoA, vboA, iboA, guiVerts.data(), guiVerts.size(), kIdx, sizeof(kIdx),
             {{0, 3, 0x1406, GL_FALSE, 16, 0}, {1, 4, 0x1401, GL_TRUE, 16, 12}});
    DrainErrors();
    TGLMT_CHECK(glGetError() == 0, "caA: setup POSITION_COLOR không lỗi");

    printf("caA1 gui modulator=(1,1,1,1) expect (255,128,64):\n");
    setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
    drawRead();
    TGLMT_CHECK(PxNear(px, 255, 128, 64), "caA1: gui identity giữ nguyên vertexColor");

    // R: 1.0*0.5*255=127.5 -> ±1 quanh 128. G: (128/255)*1.0*255=128. B: (64/255)*0.25*255=16.
    printf("caA2 gui modulator=(0.5,1,0.25,1) expect (128,128,16):\n");
    setUniformsGui(progGui, 0.5f, 1.0f, 0.25f, 1.0f);
    drawRead();
    TGLMT_CHECK(PxNear(px, 128, 128, 16), "caA2: gui pixel = vertexColor*ColorModulator đúng kênh");

    // ================= Ca B: position_tex_color / POSITION_TEX_COLOR =========
    // stride 24: Position float3 loc0 off0; UV0 float2 loc1 off12;
    // Color ubyte4 loc2 off20 norm=true. Màu đỉnh (255,128,255,255).
    std::vector<unsigned char> ptcVerts;
    for (int i = 0; i < 4; ++i) {
        Append(ptcVerts, kPos[i], sizeof(kPos[i]));
        Append(ptcVerts, kUV[i], sizeof(kUV[i]));
        const unsigned char c[4] = {255, 128, 255, 255};
        Append(ptcVerts, c, sizeof(c));
    }
    GLuint vaoB = 0, vboB = 0, iboB = 0;
    glGenVertexArrays(1, &vaoB);
    glGenBuffers(1, &vboB);
    glGenBuffers(1, &iboB);
    McUpload(vaoB, vboB, iboB, ptcVerts.data(), ptcVerts.size(), kIdx, sizeof(kIdx),
             {{0, 3, 0x1406, GL_FALSE, 24, 0},
              {1, 2, 0x1406, GL_FALSE, 24, 12},
              {2, 4, 0x1401, GL_TRUE, 24, 20}});
    DrainErrors();
    TGLMT_CHECK(glGetError() == 0, "caB: setup POSITION_TEX_COLOR không lỗi");

    // Chẩn đoán: VAO lưu gì cho loc 0/1/2 + MSL của progPtc (attribute idx).
    {
        glBindVertexArray(vaoB);
        for (GLuint loc = 0; loc < 3; ++loc) {
            GLint en = 0, sz = 0, ty = 0, norm = 0, stride = 0, buf = 0;
            void* offPtr = nullptr;
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &en);
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_SIZE, &sz);
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_TYPE, &ty);
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &norm);
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &stride);
            glGetVertexAttribiv(loc, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &buf);
            glGetVertexAttribPointerv(loc, GL_VERTEX_ATTRIB_ARRAY_POINTER, &offPtr);
            printf("  VAO-B loc%u enabled=%d size=%d type=0x%x norm=%d stride=%d offset=%lld buf=%d err=0x%x\n",
                   loc, en, sz, ty, norm, stride, (long long)(uintptr_t)offPtr, buf, glGetError());
        }
        auto& pr = ctx.programs[progPtc];
        printf("=== ptc vertexMSL ===\n%s\n=== ptc fragmentMSL ===\n%s\n",
               pr.vertexMSL.c_str(), pr.fragmentMSL.c_str());
        auto& prg = ctx.programs[progGui];
        printf("=== gui vertexMSL ===\n%s\n", prg.vertexMSL.c_str());
    }

    // Dump internals VAO-B ngay trước draw (draw dùng relativeOffset trực tiếp).
    {
        auto& v = ctx.vaos[vaoB];
        for (int i = 0; i < 3; ++i) {
            auto& a = v.attribs[i];
            printf("  VAO-B(internal) loc%d en=%d buf=%u size=%d type=0x%x norm=%d stride=%d "
                   "relOff=%zu off=%zu binding=%u bindBuf=%u bindOff=%lld bindStride=%d\n",
                   i, (int)a.enabled, a.buffer, a.size, a.type, (int)a.normalized, a.stride,
                   a.relativeOffset, a.offset, a.binding, v.bindings[a.binding].buffer,
                   (long long)v.bindings[a.binding].offset, v.bindings[a.binding].stride);
        }
    }

    // tex*color = (128/255, (64/255)*(128/255), 1) -> bytes (128, 32, 255).
    printf("caB1 ptc modulator=(1,1,1,1) expect (128,32,255):\n");
    setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
    drawRead();
    TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB1: ptc pixel = texel*vertexColor đúng kênh");

    // *(0.5,1,0.25): R 128*0.5=64, G 32.13*1=32, B 255*0.25=63.75.
    printf("caB2 ptc modulator=(0.5,1,0.25,1) expect (64,32,64):\n");
    setUniformsPtc(progPtc, 0.5f, 1.0f, 0.25f, 1.0f);
    drawRead();
    TGLMT_CHECK(PxNear(px, 64, 32, 64), "caB2: ptc pixel = texel*vertexColor*ColorModulator đúng kênh");

    // Ca chẩn đoán B3: cùng setup interleaved nhưng DrawArrays (6 đỉnh mở
    // rộng, không index) — cô lập index path của DrawElements.
    {
        const int order[6] = {0, 1, 2, 0, 2, 3};
        std::vector<unsigned char> expVerts;
        for (int i = 0; i < 6; ++i) {
            Append(expVerts, kPos[order[i]], sizeof(kPos[0]));
            Append(expVerts, kUV[order[i]], sizeof(kUV[0]));
            const unsigned char c[4] = {255, 128, 255, 255};
            Append(expVerts, c, sizeof(c));
        }
        GLuint vaoD = 0, vboD = 0, iboD = 0;
        glGenVertexArrays(1, &vaoD);
        glGenBuffers(1, &vboD);
        glGenBuffers(1, &iboD);
        McUpload(vaoD, vboD, iboD, expVerts.data(), expVerts.size(), kIdx, sizeof(kIdx),
                 {{0, 3, 0x1406, GL_FALSE, 24, 0},
                  {1, 2, 0x1406, GL_FALSE, 24, 12},
                  {2, 4, 0x1401, GL_TRUE, 24, 20}});
        printf("caB3 DrawArrays interleaved modulator=(1,1,1,1) expect (128,32,255):\n");
        setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
        glClearColor(0, 0, 0, 1);
        glClear(0x00004000);
        glDrawArrays(0x0004, 0, 6);
        glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, px);
        TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB3(chẩn đoán): DrawArrays interleaved đúng pixel");
    }

    // Ca chẩn đoán B4: cùng shader/loc nhưng buffer RIÊNG từng attrib
    // (stride 0 tight) — cô lập đường interleaved offset vs binding.
    {
        GLuint pb = 0, ub = 0, cb = 0, vaoS = 0;
        glGenBuffers(1, &pb); glBindBuffer(0x8892, pb);
        glBufferData(0x8892, sizeof(kPos), kPos, 0x88E4);
        glGenBuffers(1, &ub); glBindBuffer(0x8892, ub);
        glBufferData(0x8892, sizeof(kUV), kUV, 0x88E4);
        unsigned char cols[16];
        for (int i = 0; i < 4; ++i) { cols[i*4]=255; cols[i*4+1]=128; cols[i*4+2]=255; cols[i*4+3]=255; }
        glGenBuffers(1, &cb); glBindBuffer(0x8892, cb);
        glBufferData(0x8892, sizeof(cols), cols, 0x88E4);
        glGenVertexArrays(1, &vaoS);
        glBindVertexArray(vaoS);
        auto attribS = [&](GLuint loc, GLuint buf, GLint sz, GLenum ty, GLboolean norm) {
            glBindBuffer(0x8892, buf);
            glEnableVertexAttribArray(loc);
            glVertexAttribPointer(loc, sz, ty, norm, 0, nullptr);
        };
        attribS(0, pb, 3, 0x1406, GL_FALSE);
        attribS(1, ub, 2, 0x1406, GL_FALSE);
        attribS(2, cb, 4, 0x1401, GL_TRUE);
        GLuint iboS = 0;
        glGenBuffers(1, &iboS);
        glBindBuffer(0x8893, iboS);
        glBufferData(0x8893, sizeof(kIdx), kIdx, 0x88E4);
        printf("caB4 separate-buffer modulator=(1,1,1,1) expect (128,32,255):\n");
        setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
        drawRead();
        TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB4(chẩn đoán): separate-buffer đúng pixel");
    }

    // Ca chẩn đoán B5: cùng interleaved như B nhưng BufferData TRƯỚC
    // VertexAttribPointer (thứ tự của test tint) thay vì sau (thứ tự MC
    // eim.java:74->81) — cô lập yếu tố thứ tự upload.
    {
        GLuint vaoE = 0, vboE = 0, iboE = 0;
        glGenVertexArrays(1, &vaoE);
        glGenBuffers(1, &vboE);
        glGenBuffers(1, &iboE);
        glBindVertexArray(vaoE);
        glBindBuffer(0x8892, vboE);
        glBufferData(0x8892, (GLsizeiptr)ptcVerts.size(), ptcVerts.data(), 0x88E4);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, 0x1406, GL_FALSE, 24, nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, 0x1406, GL_FALSE, 24, (const void*)(uintptr_t)12);
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 4, 0x1401, GL_TRUE, 24, (const void*)(uintptr_t)20);
        glBindBuffer(0x8893, iboE);
        glBufferData(0x8893, sizeof(kIdx), kIdx, 0x88E4);
        printf("caB5 data-trước-pointer modulator=(1,1,1,1) expect (128,32,255):\n");
        setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
        drawRead();
        TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB5(chẩn đoán): data-trước-pointer đúng pixel");
    }

    // Ca chẩn đoán B6: packed pos|color|uv (Color@12 loc2, UV@16 loc1).
    // Phân biệt: nếu loc2 đọc offset của loc1 (16) thì pixel vẫn (0,0,68,33)
    // (bytes UV của v0/v2); nếu loc2 đọc offset của chính nó (12) thì PASS.
    {
        std::vector<unsigned char> swapped;
        for (int i = 0; i < 4; ++i) {
            Append(swapped, kPos[i], sizeof(kPos[i]));
            const unsigned char c[4] = {255, 128, 255, 255};
            Append(swapped, c, sizeof(c));
            Append(swapped, kUV[i], sizeof(kUV[i]));
        }
        GLuint vaoF = 0, vboF = 0, iboF = 0;
        glGenVertexArrays(1, &vaoF);
        glGenBuffers(1, &vboF);
        glGenBuffers(1, &iboF);
        McUpload(vaoF, vboF, iboF, swapped.data(), swapped.size(), kIdx, sizeof(kIdx),
                 {{0, 3, 0x1406, GL_FALSE, 24, 0},
                  {1, 2, 0x1406, GL_FALSE, 24, 16},
                  {2, 4, 0x1401, GL_TRUE, 24, 12}});
        printf("caB6 swapped-packed (Color@12 loc2, UV@16 loc1) expect (128,32,255):\n");
        setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
        drawRead();
        TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB6(chẩn đoán): swapped-packed đúng pixel");
    }

    // Ca chẩn đoán B7: stride 28, Color@24 loc2, UV@12 loc1 với UV v2=(1,0)
    // bất đối xứng theo byte. Đọc @12 -> (0,0,68,33); đọc @16/@20 ->
    // (0,0,0,0) discard -> clear (0,0,0,255); đọc đúng @24 -> PASS.
    {
        const float uvA[4][2] = {{0, 0}, {1, 0}, {1, 0}, {0, 1}};
        std::vector<unsigned char> wide;
        for (int i = 0; i < 4; ++i) {
            Append(wide, kPos[i], sizeof(kPos[i]));
            Append(wide, uvA[i], sizeof(uvA[i]));
            const unsigned char pad[4] = {0, 0, 0, 0};
            Append(wide, pad, sizeof(pad));
            const unsigned char c[4] = {255, 128, 255, 255};
            Append(wide, c, sizeof(c));
        }
        GLuint vaoG = 0, vboG = 0, iboG = 0;
        glGenVertexArrays(1, &vaoG);
        glGenBuffers(1, &vboG);
        glGenBuffers(1, &iboG);
        McUpload(vaoG, vboG, iboG, wide.data(), wide.size(), kIdx, sizeof(kIdx),
                 {{0, 3, 0x1406, GL_FALSE, 28, 0},
                  {1, 2, 0x1406, GL_FALSE, 28, 12},
                  {2, 4, 0x1401, GL_TRUE, 28, 24}});
        printf("caB7 wide-stride28 (Color@24 loc2) expect (128,32,255):\n");
        setUniformsPtc(progPtc, 1.0f, 1.0f, 1.0f, 1.0f);
        drawRead();
        TGLMT_CHECK(PxNear(px, 128, 32, 255), "caB7(chẩn đoán): Color@24 đúng pixel");
    }

    // ================= Ca C: VAO reuse + đổi format (nhánh eim :69-75) =======
    // Cùng VAO A: clearBufferState POSITION_COLOR (disable loc 0,1), rồi
    // setup POSITION_TEX_COLOR trên buffer MỚI (đúng thứ tự upload của MC:
    // clear cũ -> bind buffer -> setup mới -> BufferData).
    printf("caC reuse VAO A đổi format POSITION_COLOR -> POSITION_TEX_COLOR:\n");
    glBindVertexArray(vaoA);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    GLuint vboC = 0;
    glGenBuffers(1, &vboC);
    McUpload(vaoA, vboC, iboA, ptcVerts.data(), ptcVerts.size(), kIdx, sizeof(kIdx),
             {{0, 3, 0x1406, GL_FALSE, 24, 0},
              {1, 2, 0x1406, GL_FALSE, 24, 12},
              {2, 4, 0x1401, GL_TRUE, 24, 20}});
    DrainErrors();
    TGLMT_CHECK(glGetError() == 0, "caC: setup lại sau clear không lỗi");

    // *(0.25,0.5,1): R 128*0.25=32, G 32.13*0.5≈16, B 255.
    printf("caC ptc modulator=(0.25,0.5,1,1) expect (32,16,255):\n");
    setUniformsPtc(progPtc, 0.25f, 0.5f, 1.0f, 1.0f);
    drawRead();
    TGLMT_CHECK(PxNear(px, 32, 16, 255), "caC: sau clear+setup lại trên cùng VAO vẫn đúng kênh");

    // ================= Ca D: QUADS + EBO sequential + blend (rendertype_gui) =
    // Đường MC thật: RenderType GUI dùng Mode.QUADS (eio$b.h) + AutoStorage-
    // IndexBuffer sequential (mỗi quad 0,1,2,3 / 4,5,6,7...) + glDrawElements
    // GL_QUADS (eim.java:110-112 qua RenderSystem.drawElements), blend theo
    // JSON rendertype_gui: srcalpha / 1-srcalpha.
    {
        // 2 quad cạnh nhau: trái x[-1,0], phải x[0,1], y[-1,1]; màu hằng mỗi quad.
        const float qpos[8][3] = {{-1,-1,0},{0,-1,0},{0,1,0},{-1,1,0},
                                  { 0,-1,0},{1,-1,0},{1,1,0},{ 0,1,0}};
        const unsigned char qcolL[4] = {255, 128, 64, 255};
        const unsigned char qcolR[4] = {64, 128, 255, 255};
        std::vector<unsigned char> qverts;
        for (int i = 0; i < 8; ++i) {
            Append(qverts, qpos[i], sizeof(qpos[i]));
            Append(qverts, i < 4 ? qcolL : qcolR, 4);
        }
        const unsigned short qidx16[8] = {0, 1, 2, 3, 4, 5, 6, 7};
        GLuint vaoQ = 0, vboQ = 0, iboQ16 = 0;
        glGenVertexArrays(1, &vaoQ);
        glGenBuffers(1, &vboQ);
        glGenBuffers(1, &iboQ16);
        McUpload(vaoQ, vboQ, iboQ16, qverts.data(), qverts.size(),
                 qidx16, sizeof(qidx16),
                 {{0, 3, 0x1406, GL_FALSE, 16, 0}, {1, 4, 0x1401, GL_TRUE, 16, 12}});
        unsigned char pxL[4] = {0,0,0,0}, pxR[4] = {0,0,0,0};
        GLenum errD = 0;
        auto drawQuadsRead2 = [&](GLenum itype) {
            glClearColor(0, 0, 0, 1);
            glClear(0x00004000);
            glDrawElements(0x0007 /*GL_QUADS*/, 8, itype, nullptr);
            errD = glGetError();
            printf("  glError sau DrawElements = 0x%x\n", errD);
            glReadPixels(4, 8, 1, 1, 0x1908, 0x1401, pxL);   // tâm quad trái
            glReadPixels(12, 8, 1, 1, 0x1908, 0x1401, pxR);  // tâm quad phải
        };

        // ---- Ca D1: QUADS + EBO u16 sequential, identity modulator ----
        printf("caD1 QUADS u16 x2 quad expect L(255,128,64) R(64,128,255):\n");
        glDisable(0x0BE2 /*BLEND*/);
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        drawQuadsRead2(0x1403 /*UNSIGNED_SHORT*/);
        TGLMT_CHECK(errD == 0, "caD1: DrawElements QUADS không lỗi GL");
        TGLMT_CHECK(PxNear(pxL, 255, 128, 64), "caD1: tâm quad trái đúng màu");
        TGLMT_CHECK(PxNear(pxR, 64, 128, 255), "caD1: tâm quad phải đúng màu");

        // ---- Ca D3: đổi EBO sang u32 trên CÙNG VAO, QUADS lại ----
        const unsigned int qidx32[8] = {0, 1, 2, 3, 4, 5, 6, 7};
        GLuint iboQ32 = 0;
        glGenBuffers(1, &iboQ32);
        glBindVertexArray(vaoQ);
        glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, iboQ32);
        glBufferData(0x8893, sizeof(qidx32), qidx32, 0x88E4);
        printf("caD3 QUADS u32 (đổi EBO cùng VAO) expect L(255,128,64) R(64,128,255):\n");
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        drawQuadsRead2(0x1405 /*UNSIGNED_INT*/);
        TGLMT_CHECK(errD == 0, "caD3: DrawElements QUADS u32 không lỗi GL");
        TGLMT_CHECK(PxNear(pxL, 255, 128, 64), "caD3: tâm quad trái đúng màu (EBO u32)");
        TGLMT_CHECK(PxNear(pxR, 64, 128, 255), "caD3: tâm quad phải đúng màu (EBO u32)");

        // ---- Ca D4: bind lại EBO u16 cũ trên cùng VAO (MC bind EBO mỗi draw) ----
        glBindVertexArray(vaoQ);
        glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, iboQ16);
        printf("caD4 QUADS u16 (bind lại EBO cũ) expect L(255,128,64) R(64,128,255):\n");
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        drawQuadsRead2(0x1403 /*UNSIGNED_SHORT*/);
        TGLMT_CHECK(errD == 0, "caD4: DrawElements QUADS sau rebind EBO không lỗi GL");
        TGLMT_CHECK(PxNear(pxL, 255, 128, 64), "caD4: tâm quad trái đúng màu sau rebind");
        TGLMT_CHECK(PxNear(pxR, 64, 128, 255), "caD4: tâm quad phải đúng màu sau rebind");

        // ---- Ca D2: QUADS + blend SRC_ALPHA/ONE_MINUS_SRC_ALPHA (JSON gui) ----
        // Quad fullscreen màu (255,0,0,128): sa=128/255. Clear xanh lá
        // (0,255,0,255). Blend: R=255*sa=128, G=255*(1-sa)=127, B=0.
        std::vector<unsigned char> bverts;
        const unsigned char bcol[4] = {255, 0, 0, 128};
        for (int i = 0; i < 4; ++i) {
            Append(bverts, kPos[i], sizeof(kPos[i]));
            Append(bverts, bcol, sizeof(bcol));
        }
        const unsigned short bidx[4] = {0, 1, 2, 3};
        GLuint vaoB2 = 0, vboB2 = 0, iboB2 = 0;
        glGenVertexArrays(1, &vaoB2);
        glGenBuffers(1, &vboB2);
        glGenBuffers(1, &iboB2);
        McUpload(vaoB2, vboB2, iboB2, bverts.data(), bverts.size(), bidx, sizeof(bidx),
                 {{0, 3, 0x1406, GL_FALSE, 16, 0}, {1, 4, 0x1401, GL_TRUE, 16, 12}});
        printf("caD2 QUADS blend srcalpha expect (128,127,0):\n");
        glEnable(0x0BE2 /*BLEND*/);
        glBlendFunc(0x0302 /*SRC_ALPHA*/, 0x0303 /*ONE_MINUS_SRC_ALPHA*/);
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        unsigned char pxB[4] = {0,0,0,0};
        glClearColor(0, 1, 0, 1);
        glClear(0x00004000);
        glDrawElements(0x0007 /*GL_QUADS*/, 4, 0x1403 /*UNSIGNED_SHORT*/, nullptr);
        errD = glGetError();
        printf("  glError sau DrawElements QUADS+blend = 0x%x\n", errD);
        glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, pxB);
        TGLMT_CHECK(errD == 0, "caD2: DrawElements QUADS+blend không lỗi GL");
        TGLMT_CHECK(PxNear(pxB, 128, 127, 0), "caD2: pixel = mix(clear, quad, sa) đúng kênh");
        glDisable(0x0BE2 /*BLEND*/);
        glBlendFunc(1 /*ONE*/, 0 /*ZERO*/);

        // ---- Ca D5/D6/D7: đường MC THẬT — TRIANGLES + sequential mở rộng ----
        // Bằng chứng 1.20.1: Mode.QUADS asGLMode=4 (GL_TRIANGLES)
        // (eio$b.java:16); AutoStorageIndexBuffer quad phát 0,1,2, 2,3,0 cho
        // mỗi quad (RenderSystem.java:1198-1205); VertexBuffer.c() gọi
        // RenderSystem.drawElements(mode.asGLMode, indexCount=n/4*6, ...)
        // (eim.java:110-112). Tức MC không bao giờ phát GL_QUADS xuống GL.
        const unsigned short qidxExp16[12] = {0,1,2, 2,3,0, 4,5,6, 6,7,4};
        GLuint iboExp16 = 0;
        glGenBuffers(1, &iboExp16);
        glBindVertexArray(vaoQ);
        glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, iboExp16);
        glBufferData(0x8893, sizeof(qidxExp16), qidxExp16, 0x88E4);
        printf("caD5 MC-faithful TRIANGLES exp-u16 expect L(255,128,64) R(64,128,255):\n");
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        glClearColor(0, 0, 0, 1);
        glClear(0x00004000);
        glDrawElements(0x0004 /*TRIANGLES*/, 12, 0x1403 /*UNSIGNED_SHORT*/, nullptr);
        errD = glGetError();
        printf("  glError sau DrawElements TRIANGLES = 0x%x\n", errD);
        glReadPixels(4, 8, 1, 1, 0x1908, 0x1401, pxL);
        glReadPixels(12, 8, 1, 1, 0x1908, 0x1401, pxR);
        TGLMT_CHECK(errD == 0, "caD5: DrawElements TRIANGLES mở rộng không lỗi GL");
        TGLMT_CHECK(PxNear(pxL, 255, 128, 64), "caD5(MC-faithful): tâm quad trái đúng màu");
        TGLMT_CHECK(PxNear(pxR, 64, 128, 255), "caD5(MC-faithful): tâm quad phải đúng màu");

        // D6: cùng VAO, đổi EBO sang u32 mở rộng, vẫn TRIANGLES.
        const unsigned int qidxExp32[12] = {0,1,2, 2,3,0, 4,5,6, 6,7,4};
        GLuint iboExp32 = 0;
        glGenBuffers(1, &iboExp32);
        glBindVertexArray(vaoQ);
        glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, iboExp32);
        glBufferData(0x8893, sizeof(qidxExp32), qidxExp32, 0x88E4);
        printf("caD6 MC-faithful TRIANGLES exp-u32 (đổi EBO) expect L(255,128,64) R(64,128,255):\n");
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        glClearColor(0, 0, 0, 1);
        glClear(0x00004000);
        glDrawElements(0x0004 /*TRIANGLES*/, 12, 0x1405 /*UNSIGNED_INT*/, nullptr);
        errD = glGetError();
        printf("  glError sau DrawElements TRIANGLES u32 = 0x%x\n", errD);
        glReadPixels(4, 8, 1, 1, 0x1908, 0x1401, pxL);
        glReadPixels(12, 8, 1, 1, 0x1908, 0x1401, pxR);
        TGLMT_CHECK(errD == 0, "caD6: DrawElements TRIANGLES u32 không lỗi GL");
        TGLMT_CHECK(PxNear(pxL, 255, 128, 64), "caD6(MC-faithful): tâm quad trái đúng màu (u32)");
        TGLMT_CHECK(PxNear(pxR, 64, 128, 255), "caD6(MC-faithful): tâm quad phải đúng màu (u32)");

        // D7: blend theo JSON gui trên đường MC-faithful (TRIANGLES mở rộng).
        const unsigned short bidxExp[6] = {0, 1, 2, 2, 3, 0};
        GLuint iboBExp = 0;
        glGenBuffers(1, &iboBExp);
        glBindVertexArray(vaoB2);
        glBindBuffer(0x8893 /*ELEMENT_ARRAY_BUFFER*/, iboBExp);
        glBufferData(0x8893, sizeof(bidxExp), bidxExp, 0x88E4);
        printf("caD7 MC-faithful TRIANGLES+blend expect (128,127,0):\n");
        glEnable(0x0BE2 /*BLEND*/);
        glBlendFunc(0x0302 /*SRC_ALPHA*/, 0x0303 /*ONE_MINUS_SRC_ALPHA*/);
        setUniformsGui(progGui, 1.0f, 1.0f, 1.0f, 1.0f);
        DrainErrors();
        glClearColor(0, 1, 0, 1);
        glClear(0x00004000);
        glDrawElements(0x0004 /*TRIANGLES*/, 6, 0x1403 /*UNSIGNED_SHORT*/, nullptr);
        errD = glGetError();
        printf("  glError sau DrawElements TRIANGLES+blend = 0x%x\n", errD);
        glReadPixels(8, 8, 1, 1, 0x1908, 0x1401, pxB);
        TGLMT_CHECK(errD == 0, "caD7: DrawElements TRIANGLES+blend không lỗi GL");
        TGLMT_CHECK(PxNear(pxB, 128, 127, 0), "caD7(MC-faithful): pixel blend đúng kênh");
        glDisable(0x0BE2 /*BLEND*/);
        glBlendFunc(1 /*ONE*/, 0 /*ZERO*/);
    }

    printf("appleStats drawsAttempted=%llu drawsEncoded=%llu noProgram=%llu noTarget=%llu "
           "noPipeline=%llu miscFail=%llu\n",
           (unsigned long long)ctx.appleStats.drawsAttempted,
           (unsigned long long)ctx.appleStats.drawsEncoded,
           (unsigned long long)ctx.appleStats.noProgram,
           (unsigned long long)ctx.appleStats.noTarget,
           (unsigned long long)ctx.appleStats.noPipeline,
           (unsigned long long)ctx.appleStats.miscFail);

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
