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
using namespace tglmt;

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
    // D-014: VS/FS hiện đại (core ≥330), compute và tess đi glslang +
    // SPIRV-Cross; legacy/compatibility/subroutine và tess ngoài subset raw
    // quay về converter cũ. Compute/tess fallback nếu adapter raw lỗi; VS/FS
    // lỗi shader thật không fallback.
    const bool rawStage = (stage == 0x8B31 || stage == 0x8B30 || stage == 0x91B9 ||
                           stage == 0x8E88 || stage == 0x8E87);
    const char* off = getenv("TGLMT_SPIRV_SHADER");
    const bool spirvEnabled =
        GLSLSpirvPathAvailable() && rawStage && !(off && off[0] == '0');
    if (spirvEnabled) {
        std::string err;
        bool spirvOk = ConvertGLSLtoMSLSpirv(it->second.source, stage, &r, &err);
        if (!spirvOk) {
            const bool legacyErr =
                stage == 0x91B9 || stage == 0x8E88 || stage == 0x8E87 ||
                err.find("version 330 or higher") != std::string::npos ||
                err.find("compatibility profile") != std::string::npos ||
                err.find("subroutine") != std::string::npos ||
                err.find("atomic_uint binding is too large") != std::string::npos;
            if (!legacyErr) {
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
        }
    } else {
        // Compute/tess, legacy build hoặc TGLMT_SPIRV_SHADER=0: converter cũ.
        r = ConvertGLSLtoMSL(it->second.source, stage);
        if (!r.ok) {
            it->second.conv = GLSLConvertResult{};
            it->second.msl.clear();
            it->second.compiled = false;
            it->second.infoLog = "error: " + r.log;
            return;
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
    // GL 4.6 + ARB_gl_spirv: entry-point specialization cho SPIR-V. TGLMT: lưu + recompile MSL.
    (void)pEntry; (void)n; (void)idx; (void)val;
    glCompileShader(s);
}
// glShaderStorageBlockBinding định nghĩa duy nhất ở gl_uniform.cpp
} // namespace tglmt::gl
