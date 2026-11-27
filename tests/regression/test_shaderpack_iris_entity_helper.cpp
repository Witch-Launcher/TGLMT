// test_shaderpack_iris_entity_helper.cpp — Hồi quy shaderpack thật (Iris):
// EntityPatcher inject `in ivec3 iris_Entity` KHÔNG có layout(location), chỉ
// dùng gián tiếp qua helper. Yêu cầu:
//   • attribute vẫn ACTIVE + được link gán location (không bị strip),
//   • force unsigned (format UShort4 — Metal Apple từ chối UShort4→int có dấu),
//   • MSL stage-in đổi tên `tglmt_attr_iris_Entity` (uint4) và thân hàm đọc
//     qua LOCAL `int3` — đọc thẳng thành viên uint4 sẽ đổi dấu khi âm
//     (Entity z có thể âm) và MSL không có `in.iris_Entity` sau khi đổi tên.
// Chỉ kiểm tra "compile được" là KHÔNG đủ: MSL vẫn hợp lệ khi đọc uint4,
// nhưng sai ngữ nghĩa. Xem latestlog Iris (EntityPatcher).
#include "tglmt/Context.h"
#include "tglmt/gl46.h"
#include "test_util.h"

#include <string>

using namespace tglmt;
using namespace tglmt::gl;

static const char* kVS =
    "#version 460 core\n"
    "layout(location=0) in vec2 aPos;\n"
    "in ivec3 iris_Entity;\n"
    "out vec4 vColor;\n"
    "ivec3 helperEntity(ivec3 e) { return e * 2 + ivec3(-1); }\n"
    "void main() {\n"
    "    gl_Position = vec4(aPos, 0.0, 1.0);\n"
    "    ivec3 e = helperEntity(iris_Entity);\n"
    "    vColor = vec4(float(e.x), float(e.y), float(e.z), 1.0);\n"
    "}\n";

static const char* kFS =
    "#version 460 core\n"
    "in vec4 vColor;\n"
    "out vec4 c;\n"
    "void main() { c = vColor; }\n";

static GLuint Compile(GLenum stage, const char* src) {
    GLuint s = glCreateShader(stage);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    TGLMT_CHECK((ok == GL_TRUE), "gọi helper với iris_Entity phải compile được");
    return s;
}

int main() {
    Context ctx("null");
    Context::MakeCurrent(&ctx);

    GLuint vs = Compile(GL_VERTEX_SHADER, kVS);
    GLuint fs = Compile(GL_FRAGMENT_SHADER, kFS);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    GLint linked = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &linked);
    TGLMT_CHECK((linked == GL_TRUE), "link VS+FS có iris_Entity phải OK");

    Context& c = Context::Current();
    TGLMT_CHECK((c.programs.count(p) == 1), "program có trong registry");
    const ProgramObject& pr = c.programs[p];

    bool active = false;
    for (const auto& aa : pr.activeAttribs)
        if (aa.name == "iris_Entity") active = true;
    TGLMT_CHECK(active, "iris_Entity active (dùng qua helper)");

    auto lit = pr.attribLoc.find("iris_Entity");
    TGLMT_CHECK((lit != pr.attribLoc.end()), "iris_Entity có location sau link");
    GLint entLoc = (lit != pr.attribLoc.end()) ? lit->second : -1;
    TGLMT_CHECK((entLoc >= 0), "iris_Entity location >= 0");
    TGLMT_CHECK((glGetAttribLocation(p, "iris_Entity") == entLoc),
                "glGetAttribLocation khớp attribLoc");

    bool fillOk = false;
    for (const auto& af : pr.attribFill)
        if (af.loc == entLoc) fillOk = (af.cls == 2 && af.comps == 3);
    TGLMT_CHECK(fillOk, "attribFill iris_Entity: 3 comps, cls UINT (UShort4)");

    const std::string& msl = pr.vertexMSL;
    TGLMT_CHECK((msl.find("uint4 tglmt_attr_iris_Entity [[attribute(") != std::string::npos),
                "MSL stage-in dùng uint4 tglmt_attr_iris_Entity");
    TGLMT_CHECK((msl.find("int3 iris_Entity = int3(in.tglmt_attr_iris_Entity.xyz)") !=
                 std::string::npos),
                "MSL có local int3 chuyển dấu từ uint4");
    TGLMT_CHECK((msl.find("in.iris_Entity") == std::string::npos),
                "MSL không còn tham chiếu in.iris_Entity (đã đổi tên thành viên)");
    TGLMT_CHECK((msl.find("attribute(901)") == std::string::npos),
                "link đã thay location tạm 900+ bằng location thật");

    glDeleteProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return TGLMT_RESULT;
}
