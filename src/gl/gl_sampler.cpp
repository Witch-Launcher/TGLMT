// gl_sampler.cpp — Samplers → MTLSamplerDescriptor/MTLSamplerState.
// ARB_texture_filter_anisotropic → maxAnisotropy.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
using namespace tglmt;

namespace tglmt::gl {
void glGenSamplers(GLsizei n, GLuint* s) {
    Context& c = Context::Current();
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !s) { c.errors.Record(0x0501); return; }
    c.registry.Gen(ObjectKind::Sampler, n, s);
    for (GLsizei i = 0; i < n; ++i) c.samplers[s[i]] = SamplerObject{s[i]};
}
void glCreateSamplers(GLsizei n, GLuint* s) {
    Context& c = Context::Current();
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !s) { c.errors.Record(0x0501); return; }
    c.registry.Create(ObjectKind::Sampler, n, s);
    for (GLsizei i = 0; i < n; ++i) c.samplers[s[i]] = SamplerObject{s[i]};
}
void glDeleteSamplers(GLsizei n, const GLuint* s) {
    Context& c = Context::Current();
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !s) { c.errors.Record(0x0501); return; }
    c.registry.Delete(ObjectKind::Sampler, n, s);
    for (GLsizei i = 0; i < n; ++i) {
        // GL 4.6 §8.2: sampler đang bind bị xoá → binding về 0.
        c.state.UnbindSamplerEverywhere(s[i]);
        c.samplers.erase(s[i]);
    }
}
GLboolean glIsSampler(GLuint s) {
    return Context::Current().registry.Is(ObjectKind::Sampler, s) ? 1 : 0;
}
void glBindSampler(GLuint u, GLuint s) {
    Context& c = Context::Current();
    // Như glBindTextureUnit: unit vượt giới hạn hoặc sampler chưa tồn tại
    // (s != 0 không phải tên do Gen/Create cấp) ⇒ INVALID_OPERATION.
    if (u >= 32) { c.errors.Record(0x0502); return; }
    if (s && !c.samplers.count(s)) { c.errors.Record(0x0502); return; }
    c.state.BindSampler(u, s);
}
void glBindSamplers(GLuint f, GLsizei n, const GLuint* s) {
    Context& c = Context::Current();
    // GL 4.6 §8.2: INVALID_VALUE nếu count âm; INVALID_OPERATION nếu
    // first+count vượt số texture unit.
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && f + (GLuint)n > (GLuint)kMaxTextureUnits) { c.errors.Record(0x0502); return; }
    for (GLsizei i = 0; i < n; ++i) glBindSampler(f + i, s ? s[i] : 0);
}
// Tập pname sampler hợp lệ + giá trị enum hợp lệ của từng pname
// (mirror tập của texture param trong gl_texture.cpp — cùng Table 8.2).
static bool SamplerParamKnown(GLenum p) {
    switch (p) {
        case 0x2800: case 0x2801: case 0x2802: case 0x2803: case 0x2804:
        case 0x813A: case 0x813B: case 0x813C: case 0x813D:
        case 0x8501: case 0x84FE:
        case 0x884C: case 0x884D: case 0x884E: case 0x884B:
        case 0x1004: case 0x8191: case 0x8066:
        case 0x8E42: case 0x8E43: case 0x8E44: case 0x8E45: case 0x8E46:
            return true;
        default: return false;
    }
}
static bool SamplerParamValueOk(GLenum p, GLint v) {
    switch (p) {
        case 0x2802: case 0x2803: case 0x2804:
            return v == 0x2901 || v == 0x2900 || v == 0x812F || v == 0x812D || v == 0x8370 || v == 0x8743;
        case 0x2800: return v == 0x2600 || v == 0x2601;
        case 0x2801: return v == 0x2600 || v == 0x2601 || (v >= 0x2700 && v <= 0x2703);
        case 0x884C: return v == 0 || v == 0x884E;
        case 0x884D: return v >= 0x0200 && v <= 0x0207;
        case 0x8E42: case 0x8E43: case 0x8E44: case 0x8E45:
            return v == 0x1903 || v == 0x1904 || v == 0x1905 || v == 0x1906 || v == 0 || v == 1;
        default: return true;
    }
}
static void SetS(GLuint s, GLenum p, GLint v) {
    Context& c = Context::Current();
    auto it = c.samplers.find(s);
    if (it == c.samplers.end()) { c.errors.Record(0x0502); return; }
    if (!SamplerParamKnown(p) || !SamplerParamValueOk(p, v)) { c.errors.Record(0x0500); return; }
    it->second.iparams[p] = v;
}
void glSamplerParameteri(GLuint s, GLenum p, GLint v) { SetS(s, p, v); }
void glSamplerParameterf(GLuint s, GLenum p, GLfloat v) {
    Context& c = Context::Current();
    auto it = c.samplers.find(s);
    if (it == c.samplers.end()) { c.errors.Record(0x0502); return; }
    if (!SamplerParamKnown(p)) { c.errors.Record(0x0500); return; }
    // Ghi cả fparams (giữ độ chính xác float) LẪN iparams: draw path đọc
    // iparams, nếu chỉ lưu fparams thì float param của sampler bị bỏ qua.
    it->second.fparams[p] = v;
    it->second.iparams[p] = (GLint)v;
}
void glSamplerParameteriv(GLuint s, GLenum p, const GLint* v) {
    Context& c = Context::Current();
    if (!v) { c.errors.Record(0x0501); return; }
    SetS(s, p, v[0]);
}
void glSamplerParameterfv(GLuint s, GLenum p, const GLfloat* v) {
    Context& c = Context::Current();
    if (!v) { c.errors.Record(0x0501); return; }
    glSamplerParameterf(s, p, v[0]);
}
void glSamplerParameterIiv(GLuint s, GLenum p, const GLint* v) {
    Context& c = Context::Current();
    if (!v) { c.errors.Record(0x0501); return; }
    SetS(s, p, v[0]);
}
void glSamplerParameterIuiv(GLuint s, GLenum p, const GLuint* v) {
    Context& c = Context::Current();
    if (!v) { c.errors.Record(0x0501); return; }
    SetS(s, p, (GLint)v[0]);
}
} // namespace tglmt::gl
