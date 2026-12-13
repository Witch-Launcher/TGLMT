// gl_shader.cpp — Shader objects: GLSL → MSL bằng GLSLConverter thật (subset có tài liệu).
// Spec: GLSLangSpec.4.60.pdf + MSL spec. Ngoài subset → COMPILE_STATUS false + infoLog
// rõ ràng (trung thực, không sinh code đoán mò).
#include "tglmt/gl46.h"
#include "tglmt/GeometryEmulation.h"
#include "tglmt/Context.h"
#include "tglmt/GLSLConverter.h"
#include "tglmt/GLSLToMSLSpirv.h"
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>
#include <vector>
using namespace tglmt;

namespace {
// glSpecializeShader: ShaderObject (Context.h, ngoài write-scope của lần sửa
// này) không có field lưu specialization constants, nên pending values giữ ở
// đây theo shader id cho lần glCompileShader ngay sau đó (thread như context).
thread_local std::map<GLuint, std::vector<std::pair<uint32_t, uint32_t>>> gPendingSpecs;
} // namespace

namespace tglmt::gl {
GLuint glCreateShader(GLenum type) {
    Context& c = Context::Current();
    GLuint id; c.registry.Create(ObjectKind::Shader, 1, &id);
    ShaderObject s; s.id = id; s.type = type;
    c.shaders[id] = s;
    return id;
}
void glDeleteShader(GLuint s) {
    Context& c = Context::Current();
    // GL 4.6 §7.3: "If a shader object to be deleted is attached to a program
    // object, it will not actually be deleted until it is no longer attached
    // to any program object.  The error INVALID_OPERATION is generated if
    // glDeleteShader is called for a shader object that has been attached to a
    // program object and is still attached."  (tức là: đánh dấu để xoá, xoá
    // thật khi không còn program nào dùng nó.)
    // Trước đây erase ngay → program đang dùng shader mất stage → link lại
    // báo "missing shader" và shader object biến mất trong khi vẫn phải tồn tại.
    bool attached = false;
    for (const auto& kv : c.programs) {
        for (GLuint sh : kv.second.shaders)
            if (sh == s) { attached = true; break; }
        if (attached) break;
    }
    c.registry.Delete(ObjectKind::Shader, 1, &s);
    if (!attached) c.shaders.erase(s);
}
GLboolean glIsShader(GLuint s) {
    return Context::Current().registry.Is(ObjectKind::Shader, s) ? 1 : 0;
}
void glShaderSource(GLuint s, GLsizei n, const GLchar* const* str, const GLint* len) {
    Context& c = Context::Current();
    auto it = c.shaders.find(s);
    if (it == c.shaders.end()) { c.errors.Record(0x0502); return; }
    // GL 4.6 §7.3: count < 0 → INVALID_VALUE; count > 0 mà string là NULL →
    // INVALID_VALUE. Trước đây `src.append(str[i])` với str[i]==nullptr là
    // undefined behaviour (strlen/memcpy trên con trỏ null) ⇒ CRASH.
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !str) { c.errors.Record(0x0501); return; }
    std::string src;
    for (GLsizei i = 0; i < n; ++i) {
        if (!str[i]) { c.errors.Record(0x0501); return; }
        if (len && len[i] >= 0) src.append(str[i], (size_t)len[i]);
        else src.append(str[i]);
    }
    it->second.source = src;
}
void glCompileShader(GLuint s) {
    Context& c = Context::Current();
    auto it = c.shaders.find(s);
    if (it == c.shaders.end()) { c.errors.Record(0x0502); return; }
    if (it->second.source.empty()) { it->second.compiled = false; it->second.infoLog = "error: empty source"; return; }
    // Rút pending specialization constants ngay từ đầu để mọi nhánh return
    // sớm (ES/GS/unknown stage) đều đã tiêu thụ, không lưu lại cho lần compile sau.
    std::vector<std::pair<uint32_t, uint32_t>> pendingSpec;
    {
        auto pit = gPendingSpecs.find(s);
        if (pit != gPendingSpecs.end()) {
            pendingSpec = pit->second;
            gPendingSpecs.erase(pit);
        }
    }
    const bool hasSpec = !pendingSpec.empty();
    uint32_t stage = it->second.type;
    // P6f: compute (0x91B9) → kernel. P-Tess T1: TCS (0x8E88) → kernel.
    // P-Tess T2: TES (0x8E87) → post-tessellation vertex. GS vẫn fail trung thực.
    if (stage == 0x8DD9) {
        // GS: Metal không có stage geometry ⇒ dịch riêng thành MSL compute
        // kernel LÚC LINK (docs/GEOMETRY_SHADER_EMULATION.md). Compile-time chỉ
        // kiểm tra CÚ PHÁP/ĐỊNH DẠNG của GS; lỗi phụ thuộc interface (VS
        // output, uniform dùng chung) chỉ biết lúc link nên bỏ qua ở đây.
        GsTranslation gt = TranslateGeometryShader(it->second.source, "", {}, false);
        it->second.conv = GLSLConvertResult{};
        it->second.msl.clear();
        it->second.compiled = gt.ok;
        it->second.infoLog = gt.ok ? "" : ("error: " + gt.log);
        return;
    }
    if (stage != 0x8B31 && stage != 0x8B30 && stage != 0x91B9 &&
        stage != 0x8E88 && stage != 0x8E87) {
        // GS: Metal không có stage — đồng thuận MoltenVK/Unity/Apple/SPIRV-Cross
        // (xem HONESTLY_ABSENT). Trung thực: COMPILE_STATUS false + log rõ.
        it->second.conv = GLSLConvertResult{};
        it->second.msl.clear();
        it->second.compiled = false;
        const char* nm = (stage == 0x8DD9) ? "geometry" : "unknown-stage";
        it->second.infoLog = std::string("error: ") + nm +
            " shader ngoài subset (GS cần đường mesh riêng)";
        return;
    }
    GLSLConvertResult r;
    // Routing (chốt với chủ sở hữu, thay substring-match cũ trên error text
    // của glslang): PARSE #version/profile/subroutine từ source TRƯỚC khi gọi
    // SPIRV — không bao giờ suy từ chuỗi lỗi của glslang/driver.
    //   • GLSL ES (#version NNN es): ngoài phạm vi A5 => compile fail rõ,
    //     không đi handmade.
    //   • version <330 (kể cả không #version = mặc định 110), HOẶC profile
    //     compatibility, HOẶC có khai báo `subroutine` => thẳng handmade.
    //     (GLSL >=330 không ghi profile = core theo mặc định glslang.)
    //   • Còn lại (core >=330): VS/FS SPIRV-only, lỗi là lỗi cứng — TUYỆT ĐỐI
    //     không fallback handmade. TCS/TES/compute: adapter SPIRV-Cross còn
    //     thiếu subset (gl_InstanceID trong tess, gl_in block...) ⇒ fallback
    //     handmade CÓ LOG (thiết kế D-014); link ép cả chương trình về legacy
    //     khi trộn ABI. Đây là rẽ nhánh theo STAGE + kết quả adapter, không
    //     phải theo nội dung chuỗi lỗi.
    //   • TGLMT_SPIRV_SHADER=0: opt-out tường minh về handmade + warning
    //     stderr (không im lặng); build không có SPIRV cũng về handmade.
    GlslSourceEnv env = DetectGlslSourceEnv(it->second.source);
    if (env.isES) {
        it->second.conv = GLSLConvertResult{};
        it->second.msl.clear();
        it->second.compiled = false;
        it->second.infoLog = "error: GLSL ES (#version " + std::to_string(env.version) +
                              " es) ngoài phạm vi — TGLMT chỉ hỗ trợ OpenGL Desktop (A5)";
        return;
    }
    const bool rawStage = (stage == 0x8B31 || stage == 0x8B30 || stage == 0x91B9 ||
                           stage == 0x8E88 || stage == 0x8E87);
    const char* off = getenv("TGLMT_SPIRV_SHADER");
    const bool spirvOptOut = off && off[0] == '0';
    if (spirvOptOut) {
        fprintf(stderr,
                "TGLMT: TGLMT_SPIRV_SHADER=0 — SPIR-V shader path bị tắt, dùng "
                "handmade converter (hành vi opt-out tường minh)\n");
    }
    const bool spirvEnabled = GLSLSpirvPathAvailable() && rawStage && !spirvOptOut;
    const bool legacyRoute = !env.hasVersion || env.version < 330 ||
                             env.isCompatibility || env.hasSubroutine;
    const bool useSpirv = spirvEnabled && !legacyRoute;
    if (!useSpirv) {
        if (hasSpec) {
            it->second.conv = GLSLConvertResult{};
            it->second.msl.clear();
            it->second.compiled = false;
            it->second.infoLog =
                "error: glSpecializeShader chưa hỗ trợ trên handmade/legacy path "
                "(specialization constants chỉ áp qua SPIRV core >=330)";
            return;
        }
        if (spirvEnabled && legacyRoute && getenv("TGLMT_SPIRV_DEBUG")) {
            fprintf(stderr,
                    "TGLMT legacy route (stage 0x%X, version=%d compat=%d subroutine=%d): "
                    "handmade converter\n",
                    stage, env.version, env.isCompatibility ? 1 : 0,
                    env.hasSubroutine ? 1 : 0);
        }
        r = ConvertGLSLtoMSL(it->second.source, stage);
        if (!r.ok) {
            it->second.conv = GLSLConvertResult{};
            it->second.msl.clear();
            it->second.compiled = false;
            it->second.infoLog = "error: " + r.log;
            return;
        }
    } else {
        std::string err;
        bool spirvOk = ConvertGLSLtoMSLSpirv(it->second.source, stage, &r, &err,
                                             hasSpec ? &pendingSpec : nullptr);
        if (!spirvOk) {
            // VS/FS core >=330: FAIL CỨNG, không fallback handmade — adapter
            // lỗi phải lộ ra để sửa adapter, không che bằng converter cũ.
            // TCS/TES/compute: SPIRV-Cross subset còn thiếu tính năng hợp lệ
            // (gl_InstanceID trong tess, gl_in block...) mà handheld đã hỗ trợ
            // (thiết kế D-014) ⇒ fallback handmade CÓ LOG; link sẽ ép cả
            // chương trình về legacy khi trộn ABI (forceLegacyAll ở gl_program).
            const bool tessOrCompute =
                (stage == 0x8E88 || stage == 0x8E87 || stage == 0x91B9);
            if (tessOrCompute && !hasSpec) {
                r = ConvertGLSLtoMSL(it->second.source, stage);
                if (!r.ok) {
                    it->second.conv = GLSLConvertResult{};
                    it->second.msl.clear();
                    it->second.compiled = false;
                    it->second.infoLog = "error: SPIR-V: " + err + "; legacy: " + r.log;
                    return;
                }
                if (getenv("TGLMT_SPIRV_DEBUG")) {
                    fprintf(stderr, "TGLMT legacy fallback (stage 0x%X): %s\n", stage,
                            err.c_str());
                }
            } else {
                it->second.conv = GLSLConvertResult{};
                it->second.msl.clear();
                it->second.compiled = false;
                it->second.infoLog = "error: " + err;
                if (getenv("TGLMT_SPIRV_DEBUG")) {
                    fprintf(stderr, "TGLMT spirv compile FAIL (stage 0x%X): %s\n", stage,
                            err.c_str());
                }
                return;
            }
        }
    }
    it->second.conv = r;
    it->second.msl = r.ok ? r.msl : "";
    it->second.compiled = r.ok;
    it->second.infoLog = r.ok ? "" : ("error: " + r.log);
}
void glGetShaderSource(GLuint s, GLsizei n, GLsizei* l, GLchar* src) {
    Context& c = Context::Current();
    auto it = c.shaders.find(s);
    if (it == c.shaders.end()) { c.errors.Record(0x0502); return; }
    size_t k = std::min((size_t)n - 1, it->second.source.size());
    memcpy(src, it->second.source.c_str(), k); src[k] = 0;
    if (l) *l = (GLsizei)k;
}
void glSpecializeShader(GLuint s, const GLchar* pEntry, GLuint n, const GLuint* idx, const GLuint* val) {
    // GL 4.6 + ARB_gl_spirv: specialization cho SPIR-V. ShaderObject không có
    // field lưu pending values (Context.h ngoài write-scope) nên giữ ở
    // gPendingSpecs (đầu file) cho glCompileShader ngay sau dùng rồi xoá.
    // n==0: compile lại như cũ (test hiện có dùng dạng này).
    // n>0: áp qua SPIRV-Cross get_constant trong adapter nếu đi đường SPIRV
    // core>=330; đi handmade/legacy/GS thì glCompileShader đánh dấu
    // compiled=false + infoLog rõ thay vì compile nguyên bản lặng.
    (void)pEntry; // entry point cố định "main" như toàn đường biên dịch hiện tại
    Context& c = Context::Current();
    auto it = c.shaders.find(s);
    if (it == c.shaders.end()) { c.errors.Record(0x0502); return; }
    if (n == 0) {
        glCompileShader(s);
        return;
    }
    if (!idx || !val) {
        it->second.compiled = false;
        it->second.infoLog =
            "error: glSpecializeShader: mảng constant index/value là NULL với n>0";
        return;
    }
    if (it->second.type == 0x8DD9) { // GS: không qua SPIRV path
        it->second.compiled = false;
        it->second.infoLog =
            "error: glSpecializeShader chưa hỗ trợ cho geometry shader";
        return;
    }
    auto& pend = gPendingSpecs[s];
    pend.clear();
    for (GLuint i = 0; i < n; ++i) pend.push_back({idx[i], val[i]});
    glCompileShader(s);
}
// glShaderStorageBlockBinding định nghĩa duy nhất ở gl_uniform.cpp
} // namespace tglmt::gl
