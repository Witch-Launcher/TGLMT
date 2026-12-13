// gl_raster.cpp — Raster state: enable/cap, blend, depth/stencil, cull, viewport,
// scissor, polygon offset/clamp (GL 4.6), clip control, line/point.
// Metal: bake vào MTLRenderPipelineDescriptor.colorAttachments / MTLDepthStencilDescriptor.
#include "tglmt/gl46.h"
#include "tglmt/LegacyDisplayList.h"
#include "tglmt/Context.h"
#include "tglmt/LegacyBeginEnd.h"
#include "tglmt/VersionGate.h"
#include "tglmt/LegacyState.h"
#include <vector>
using namespace tglmt;

namespace tglmt::gl {

// T0.9 — cap enable chỉ tồn tại ở Compatibility Profile (GL_LIGHTING, GL_FOG,
// GL_ALPHA_TEST, GL_LIGHT0..7, GL_COLOR_MATERIAL, GL_TEXTURE_GEN_*, ...).
// Ở Core Profile, GL 4.6 Core spec §17.1 yêu cầu:
//   "An INVALID_ENUM error is generated if cap is not one of the listed values."
// Trước đây TGLMT chấp nhận im lặng ⇒ state nói dối app (app tưởng lighting
// đang bật trong khi không có gì được bật).
//
// Bảng cap sinh tự động từ docs/khronos/gl.xml (tools/gen_compat_caps.py).
static bool RejectCompatOnlyCapInCore(Context& c, GLenum cap) {
    if (c.glProfile != GlProfile::Core) return false;
    if (!IsCompatOnlyEnableCap((unsigned int)cap)) return false;
    c.errors.Record(0x0500);  // GL_INVALID_ENUM
    const char* nm = CompatOnlyEnableCapName((unsigned int)cap);
    c.LogDebug(0, 0, 0, 0, nm ? (std::string("glEnable/disable cap không tồn tại ở Core Profile: ") + nm).c_str()
                               : "glEnable/disable cap không tồn tại ở Core Profile");
    return true;
}

// Cap enable hợp lệ? (GL 4.6 §17.1: cap lạ ⇒ INVALID_ENUM.) Tập chấp nhận:
// (i) bảng cap compat-only đã sinh (IsCompatOnlyEnableCap — kể cả khi đang ở
//     Core: RejectCompatOnlyCapInCore sẽ từ chối riêng ở Core), và (ii) các
//     cap core phổ biến liệt kê dưới (đối chiếu gl46_types.h). Phạm vi này
//     KHÔNG phủ 100% cap exotic của mọi extension — cap lạ bịa (0x12345678)
//     bị từ chối đúng spec; cap extension hiếm có thể bị từ chối oan (ghi
//     report). CLIP_DISTANCE0..7 = 0x3000..0x3007 (alias CLIP_PLANE0..5).
static bool IsKnownEnableCap(GLenum cap) {
    if (IsCompatOnlyEnableCap((unsigned int)cap)) return true;
    if (cap >= 0x3000 && cap <= 0x3007) return true; // GL_CLIP_DISTANCE0..7
    switch (cap) {
        case 0x0B71: case 0x0BE2: case 0x0C11: case 0x0BF2: case 0x0BD0: // DEPTH_TEST/BLEND/SCISSOR/COLOR_LOGIC_OP/DITHER
        // GL_CULL_FACE/POLYGON_OFFSET_* + DEBUG_OUTPUT_SYNCHRONOUS là cap CORE
        // (đối chiếu gl46_types.h) — thiếu chúng ở đây khiến glEnable bị chối
        // oan INVALID_ENUM và state cull/polygon-offset không bao giờ bật
        // (log thiết bị: glerr 0x500 trên glEnable/glDisable lặp lại).
        case 0x0B44: case 0x8037: case 0x2A02: case 0x2A01: case 0x8242: // CULL_FACE/POLYGON_OFFSET_FILL/LINE/POINT/DEBUG_OUTPUT_SYNCHRONOUS
        case 0x0B90: case 0x809D: case 0x809E: case 0x809F: case 0x80A0: // STENCIL/MULTISAMPLE/SAMPLE_ALPHA_*/SAMPLE_COVERAGE
        case 0x8E51: case 0x8C36: case 0x8642: case 0x864F:              // SAMPLE_MASK/SAMPLE_SHADING/PROGRAM_POINT_SIZE/DEPTH_CLAMP
        case 0x8F9D: case 0x8D69:                                        // PRIMITIVE_RESTART(_FIXED_INDEX)
        case 0x884F: case 0x8DB9: case 0x8C89: case 0x9346:              // CUBE_MAP_SEAMLESS/FRAMEBUFFER_SRGB/RASTERIZER_DISCARD/CONSERVATIVE_RASTERIZATION_NV (gl.xml)
        case 0x8B8B: case 0x84EF: case 0x92E0:                           // FRAGMENT_SHADER_DERIVATIVE_HINT/TEXTURE_COMPRESSION_HINT/DEBUG_OUTPUT
            return true;
        // Compat-only caps còn thiếu trong bảng sinh (vẫn hợp lệ ở
        // Compatibility Profile; ở Core chấp nhận như hành vi cũ vì bảng
        // reject cũng không có chúng):
        case 0x0DE0: case 0x0DE1: case 0x806F:                           // TEXTURE_1D/2D/3D
        case 0x0B20: case 0x0B41:                                        // LINE_SMOOTH/POLYGON_SMOOTH
        case 0x8074:                                                    // VERTEX_ARRAY (client state)
            return true;
        default: return false;
    }
}
// Giới hạn index cho Enablei/Disablei/IsEnabledi: GL_BLEND theo draw buffer
// (MAX_DRAW_BUFFERS=8); mọi cap còn lại chỉ index 0 (StateTracker không có
// giới hạn riêng — đây là giới hạn của spec Table 23.2).
static bool IndexedEnableIndexOk(Context& c, GLenum cap, GLuint i) {
    if (cap == 0x0BE2) { // GL_BLEND
        if (i >= 8) { c.errors.Record(0x0501); return false; }
        return true;
    }
    if (i != 0) { c.errors.Record(0x0501); return false; }
    return true;
}
// Enum validation tối thiểu (spec §17.3/§14): sai tập hằng ⇒ INVALID_ENUM.
static bool IsBlendEquationMode(GLenum m) {
    return m == 0x8006 /*FUNC_ADD*/ || m == 0x8007 /*MIN*/ || m == 0x8008 /*MAX*/ ||
           m == 0x800A /*SUBTRACT*/ || m == 0x800B /*REVERSE_SUBTRACT*/;
}
static bool IsBlendFactor(GLenum f) {
    switch (f) {
        case 0x0000: case 0x0001:       // ZERO / ONE
        case 0x0300: case 0x0301: case 0x0302: case 0x0303: // SRC_COLOR..ONE_MINUS_SRC_ALPHA
        case 0x0304: case 0x0305: case 0x0306: case 0x0307: // DST_ALPHA..ONE_MINUS_DST_COLOR
        case 0x0308:                    // SRC_ALPHA_SATURATE
        case 0x8001: case 0x8002: case 0x8003: case 0x8004: // CONSTANT_COLOR..ONE_MINUS_CONSTANT_ALPHA
        case 0x88F9: case 0x88FA: case 0x8589: case 0x88FB: // SRC1_COLOR/ONE_MINUS_SRC1_COLOR/SRC1_ALPHA/ONE_MINUS_SRC1_ALPHA
            return true;
        default: return false;
    }
}
static bool IsDepthFuncEnum(GLenum f) { return f >= 0x0200 && f <= 0x0207; } // NEVER..ALWAYS
static bool IsFaceEnum(GLenum f) { return f == 0x0404 /*FRONT*/ || f == 0x0405 /*BACK*/ || f == 0x0408 /*FRONT_AND_BACK*/; }

// GL_LIGHTi bật/tắt cần cập nhật CẢ state chung (để glIsEnabled trả về đúng)
// VÀ legacy light state (để shader fixed-function biết light nào được bật).
// StateTracker giữ caps_ theo enum ⇒ glIsEnabled(GL_LIGHTi) đã đúng; legacy
// giữ cờ riêng để đường fixed-function đọc nhanh.
static void SyncLegacyLightEnable(Context& c, GLenum cap, bool on) {
    if (cap < 0x4000 || cap > 0x4007) return;  // GL_LIGHT0..GL_LIGHT7
    int i = (int)(cap - 0x4000);
    if (i < 0 || i >= kMaxLights) return;
    c.legacy.lights[i].enabled = on;
}

void glEnable(GLenum cap) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glEnable")) return;
    if (!IsKnownEnableCap(cap)) { // INVALID_ENUM — log giá trị cap để triage được trên device
        c.errors.Record(0x0500);
        char b[96];
        snprintf(b, sizeof(b), "glEnable/disable: cap lạ 0x%x (INVALID_ENUM)", (unsigned)cap);
        c.LogDebug(0, 0, 0, 0, b);
        return;
    }
    if (RejectCompatOnlyCapInCore(c, cap)) return;
    if (LegacyRecordEnable(cap)) return;
    c.state.SetEnabled(cap, true);
    if (cap == 0x0B50 /*GL_LIGHTING*/) c.legacy.lightingEnabled = true;
    if (cap == 0x0B57 /*GL_COLOR_MATERIAL*/) c.legacy.colorMaterialEnabled = true;
    SyncLegacyLightEnable(c, cap, true);
}
void glDisable(GLenum cap) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glDisable")) return;
    if (!IsKnownEnableCap(cap)) { // INVALID_ENUM — log giá trị cap để triage được trên device
        c.errors.Record(0x0500);
        char b[96];
        snprintf(b, sizeof(b), "glEnable/disable: cap lạ 0x%x (INVALID_ENUM)", (unsigned)cap);
        c.LogDebug(0, 0, 0, 0, b);
        return;
    }
    if (RejectCompatOnlyCapInCore(c, cap)) return;
    if (LegacyRecordDisable(cap)) return;
    c.state.SetEnabled(cap, false);
    if (cap == 0x0B50 /*GL_LIGHTING*/) c.legacy.lightingEnabled = false;
    if (cap == 0x0B57 /*GL_COLOR_MATERIAL*/) c.legacy.colorMaterialEnabled = false;
    SyncLegacyLightEnable(c, cap, false);
}
void glEnablei(GLenum t, GLuint i) {
    Context& c = Context::Current();
    if (!IsKnownEnableCap(t)) {
        c.errors.Record(0x0500);
        char b[96];
        snprintf(b, sizeof(b), "glEnablei/disablei: cap lạ 0x%x (INVALID_ENUM)", (unsigned)t);
        c.LogDebug(0, 0, 0, 0, b);
        return;
    }
    if (RejectCompatOnlyCapInCore(c, t)) return;
    if (!IndexedEnableIndexOk(c, t, i)) return;
    c.state.SetEnabledI(t, true, i);
}
void glDisablei(GLenum t, GLuint i) {
    Context& c = Context::Current();
    if (!IsKnownEnableCap(t)) {
        c.errors.Record(0x0500);
        char b[96];
        snprintf(b, sizeof(b), "glEnablei/disablei: cap lạ 0x%x (INVALID_ENUM)", (unsigned)t);
        c.LogDebug(0, 0, 0, 0, b);
        return;
    }
    if (RejectCompatOnlyCapInCore(c, t)) return;
    if (!IndexedEnableIndexOk(c, t, i)) return;
    c.state.SetEnabledI(t, false, i);
}
GLboolean glIsEnabled(GLenum cap) {
    Context& c = Context::Current();
    // glIsEnabled với cap không hợp lệ: GL 4.6 Core §17.1 yêu cầu
    // GL_INVALID_ENUM — kể cả ở Compatibility Profile (cap không có trong
    // danh sách của profile hiện tại).
    if (!IsKnownEnableCap(cap)) { c.errors.Record(0x0500); return 0; }
    if (RejectCompatOnlyCapInCore(c, cap)) return 0;
    return c.state.IsEnabled(cap) ? 1 : 0;
}

GLboolean glIsEnabledi(GLenum t, GLuint i) {
    Context& c = Context::Current();
    if (!IsKnownEnableCap(t)) { c.errors.Record(0x0500); return 0; }
    if (RejectCompatOnlyCapInCore(c, t)) return 0;
    if (!IndexedEnableIndexOk(c, t, i)) return 0;
    return c.state.IsEnabled(t, i) ? 1 : 0;
}
void glBlendColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { Context::Current().state.SetBlendColor(r, g, b, a); }
void glBlendEquation(GLenum m) {
    Context& c = Context::Current();
    if (!IsBlendEquationMode(m)) { c.errors.Record(0x0500); return; }
    auto& B = c.state.Blend();
    for (auto& b : B) { b.rgbEq = m; b.alphaEq = m; }
}
void glBlendEquationSeparate(GLenum r, GLenum a) {
    Context& c = Context::Current();
    if (!IsBlendEquationMode(r) || !IsBlendEquationMode(a)) { c.errors.Record(0x0500); return; }
    auto& B = c.state.Blend();
    for (auto& b : B) { b.rgbEq = r; b.alphaEq = a; }
}
void glBlendEquationi(GLuint i, GLenum m) {
    Context& c = Context::Current();
    if (!IsBlendEquationMode(m)) { c.errors.Record(0x0500); return; }
    if (i >= 8) { c.errors.Record(0x0501); return; }
    auto& B = c.state.Blend();
    if (i < B.size()) { B[i].rgbEq = m; B[i].alphaEq = m; }
}
void glBlendEquationSeparatei(GLuint i, GLenum r, GLenum a) {
    Context& c = Context::Current();
    if (!IsBlendEquationMode(r) || !IsBlendEquationMode(a)) { c.errors.Record(0x0500); return; }
    if (i >= 8) { c.errors.Record(0x0501); return; }
    auto& B = c.state.Blend();
    if (i < B.size()) { B[i].rgbEq = r; B[i].alphaEq = a; }
}
void glBlendFunc(GLenum s, GLenum d) {
    Context& c = Context::Current();
    if (!IsBlendFactor(s) || !IsBlendFactor(d)) { c.errors.Record(0x0500); return; }
    if (LegacyRecordBlendFunc(s, d)) return;
    auto& B = c.state.Blend();
    for (auto& b : B) { b.srcRGB = s; b.dstRGB = d; b.srcAlpha = s; b.dstAlpha = d; }
}
void glBlendFuncSeparate(GLenum srgb, GLenum drgb, GLenum sa, GLenum da) {
    Context& c = Context::Current();
    if (!IsBlendFactor(srgb) || !IsBlendFactor(drgb) || !IsBlendFactor(sa) || !IsBlendFactor(da)) {
        c.errors.Record(0x0500); return;
    }
    auto& B = c.state.Blend();
    for (auto& b : B) { b.srcRGB = srgb; b.dstRGB = drgb; b.srcAlpha = sa; b.dstAlpha = da; }
}
void glBlendFunci(GLuint i, GLenum s, GLenum d) {
    Context& c = Context::Current();
    if (!IsBlendFactor(s) || !IsBlendFactor(d)) { c.errors.Record(0x0500); return; }
    if (i >= 8) { c.errors.Record(0x0501); return; }
    auto& B = c.state.Blend();
    if (i < B.size()) { B[i].srcRGB = s; B[i].dstRGB = d; B[i].srcAlpha = s; B[i].dstAlpha = d; }
}
void glBlendFuncSeparatei(GLuint i, GLenum srgb, GLenum drgb, GLenum sa, GLenum da) {
    Context& c = Context::Current();
    if (!IsBlendFactor(srgb) || !IsBlendFactor(drgb) || !IsBlendFactor(sa) || !IsBlendFactor(da)) {
        c.errors.Record(0x0500); return;
    }
    if (i >= 8) { c.errors.Record(0x0501); return; }
    auto& B = c.state.Blend();
    if (i < B.size()) { B[i].srcRGB = srgb; B[i].dstRGB = drgb; B[i].srcAlpha = sa; B[i].dstAlpha = da; }
}
void glDepthFunc(GLenum f) {
    Context& c = Context::Current();
    if (!IsDepthFuncEnum(f)) { c.errors.Record(0x0500); return; }
    c.state.Depth().func = f;
}
void glDepthMask(GLboolean m) {
    if (LegacyRecordDepthMask(m)) return;
    Context::Current().state.Depth().writeMask = m ? true : false;
}
void glDepthRange(GLdouble n, GLdouble f) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glDepthRange")) return;
    c.state.SetDepthRange(n, f);
}
void glDepthRangef(GLfloat n, GLfloat f) {
    // glDepthRangef và glDepthRange set CÙNG một state → giá trị phải đọc lại
    // được bằng glGetFloatv/glGetDoublev(GL_DEPTH_RANGE). Trước đây hàm inline
    // SetDepthRangef chỉ cập nhật viewports_ mà KHÔNG ghi shadow ⇒ query trả
    // giá trị CŨ (sai).
    Context::Current().state.SetDepthRange((double)n, (double)f, 0);
}
void glDepthRangeArrayv(GLuint f, GLsizei n, const GLdouble* v) {
    Context& c = Context::Current();
    // GL 4.6 §14.3: INVALID_VALUE nếu count âm; con trỏ NULL khi count>0 →
    // INVALID_VALUE (trước đây deref NULL ⇒ SEGFAULT).
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !v) { c.errors.Record(0x0501); return; }
    for (GLsizei i = 0; i < n; ++i) c.state.SetDepthRange(v[2*i], v[2*i+1], f + i);
}
void glDepthRangeIndexed(GLuint i, GLdouble n, GLdouble f) { Context::Current().state.SetDepthRange(n, f, i); }
// P9 viewport_array (ARB/OES/NV forwards sang core DepthRangeArray/Indexed).
// ARB_viewport_array gl.xml liệt kê NV-suffixed (quirk) — forward về core.
void glDepthRangeArraydvNV(GLuint f, GLsizei n, const GLdouble* v) { glDepthRangeArrayv(f, n, v); }
void glDepthRangeIndexeddNV(GLuint i, GLdouble n, GLdouble f) { glDepthRangeIndexed(i, n, f); }
// OES float versions → convert sang double, forward core.
void glDepthRangeArrayfvOES(GLuint f, GLsizei n, const GLfloat* v) {
    Context& c = Context::Current();
    if (n < 0 || (n > 0 && !v)) { c.errors.Record(0x0501); return; } // trước resize/deref
    // Convert float→double (depth range cần precision — dùng thread_local buf).
    thread_local std::vector<double> tmp;
    tmp.resize((size_t)n * 2);
    for (GLsizei i = 0; i < n * 2; ++i) tmp[(size_t)i] = (double)v[i];
    glDepthRangeArrayv(f, n, tmp.data());
}
void glDepthRangeIndexedfOES(GLuint i, GLfloat n, GLfloat f) { glDepthRangeIndexed(i, (GLdouble)n, (GLdouble)f); }
void glStencilFunc(GLenum f, GLint r, GLuint m) {
    // P9: tôn trọng ActiveStencilFace (EXT_stencil_two_side). Mặc định BOTH → cả 2.
    Context& c = Context::Current();
    GLenum face = c.state.ActiveStencilFace();
    if (face == 0x0404 /*FRONT*/ || face == 0x0408 /*BOTH*/) {
        c.state.StencilFront().func = f;
        c.state.StencilFront().ref = r;
        c.state.StencilFront().valueMask = m;
    }
    if (face == 0x0405 /*BACK*/ || face == 0x0408 /*BOTH*/) {
        c.state.StencilBack().func = f;
        c.state.StencilBack().ref = r;
        c.state.StencilBack().valueMask = m;
    }
}
void glStencilFuncSeparate(GLenum face, GLenum f, GLint r, GLuint m) {
    Context& c = Context::Current();
    // Sửa bug: FRONT=0x0404, BACK=0x0405, BOTH=0x0408 (trước đây check 0x0409 sai).
    if (face == 0x0404 || face == 0x0408) c.state.StencilFront().func = f, c.state.StencilFront().ref = r, c.state.StencilFront().valueMask = m;
    if (face == 0x0405 || face == 0x0408) c.state.StencilBack().func = f, c.state.StencilBack().ref = r, c.state.StencilBack().valueMask = m;
}
void glStencilOp(GLenum sf, GLenum dpf, GLenum dpp) {
    Context& c = Context::Current();
    GLenum face = c.state.ActiveStencilFace();
    if (face == 0x0404 || face == 0x0408) { auto& fr = c.state.StencilFront(); fr.sfail = sf; fr.dpfail = dpf; fr.dppass = dpp; }
    if (face == 0x0405 || face == 0x0408) { auto& bk = c.state.StencilBack(); bk.sfail = sf; bk.dpfail = dpf; bk.dppass = dpp; }
}
void glStencilOpSeparate(GLenum face, GLenum sf, GLenum dpf, GLenum dpp) {
    Context& c = Context::Current();
    // Sửa bug face check (như FuncSeparate).
    if (face == 0x0404 || face == 0x0408) { auto& fr = c.state.StencilFront(); fr.sfail = sf; fr.dpfail = dpf; fr.dppass = dpp; }
    if (face == 0x0405 || face == 0x0408) { auto& bk = c.state.StencilBack(); bk.sfail = sf; bk.dpfail = dpf; bk.dppass = dpp; }
}
void glStencilMask(GLuint m) {
    Context& c = Context::Current();
    GLenum face = c.state.ActiveStencilFace();
    if (face == 0x0404 || face == 0x0408) c.state.StencilFront().writeMask = m;
    if (face == 0x0405 || face == 0x0408) c.state.StencilBack().writeMask = m;
}
void glStencilMaskSeparate(GLenum face, GLuint m) {
    Context& c = Context::Current();
    if (face == 0x0404 || face == 0x0408) c.state.StencilFront().writeMask = m;
    if (face == 0x0405 || face == 0x0408) c.state.StencilBack().writeMask = m;
}
// P9 EXT_stencil_two_side: chọn face cho StencilFunc/Op/Mask không-Separate.
void glActiveStencilFaceEXT(GLenum face) {
    Context& c = Context::Current();
    if (face != 0x0404 && face != 0x0405 && face != 0x0408) {
        c.errors.Record(0x0500); return; // INVALID_ENUM
    }
    c.state.SetActiveStencilFace(face);
}
void glCullFace(GLenum m) {
    Context& c = Context::Current();
    if (!IsFaceEnum(m)) { c.errors.Record(0x0500); return; }
    if (LegacyRecordCullFace(m)) return;
    c.state.SetCullFace(m);
}
void glFrontFace(GLenum m) {
    Context& c = Context::Current();
    if (m != 0x0900 /*GL_CW*/ && m != 0x0901 /*GL_CCW*/) { c.errors.Record(0x0500); return; }
    if (LegacyRecordFrontFace(m)) return;
    c.state.SetFrontFace(m);
}
void glPolygonMode(GLenum f, GLenum m) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glPolygonMode")) return;
    if (!IsFaceEnum(f) || (m != 0x1B00 /*POINT*/ && m != 0x1B01 /*LINE*/ && m != 0x1B02 /*FILL*/)) {
        c.errors.Record(0x0500); return; // INVALID_ENUM
    }
    c.state.SetPolygonMode(f, m);
}
// glPolygonOffset không có tham số clamp: theo convention Vulkan/Metal, clamp==0
// nghĩa là KHÔNG clamp bias. (Trước đây truyền 1e30f → giá trị rác trong shadow
// glGet + không bao giờ tới Metal vì depth bias chẳng được encode.)
void glPolygonOffset(GLfloat f, GLfloat u) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glPolygonOffset")) return;
    if (LegacyRecordPolygonOffset(f, u)) return;
    c.state.SetPolygonOffset(f, u, 0.0f);
}
void glPolygonOffsetClamp(GLfloat f, GLfloat u, GLfloat cl) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glPolygonOffsetClamp")) return;
    c.state.SetPolygonOffset(f, u, cl);
}
void glLineWidth(GLfloat w) {
    Context& c = Context::Current();
    if (w <= 0.0f) { c.errors.Record(0x0501); return; } // INVALID_VALUE (§14.4)
    if (LegacyRecordLineWidth(w)) return;
    c.state.SetLineWidth(w);
}
void glPointSize(GLfloat s) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glPointSize")) return;
    // GL 4.6 §14.4: "An INVALID_VALUE error is generated if size is less than
    // or equal to zero."
    if (s <= 0.0f) { c.errors.Record(0x0501); return; }
    if (LegacyRecordPointSize(s)) return;
    c.state.SetShadow(0x0B11 /*POINT_SIZE*/, &s, 4);
}
// POINT_FADE_THRESHOLD_SIZE (0x8128) — float; POINT_SPRITE_COORD_ORIGIN
// (0x8CA0) — enum int. Cả hai đều phải validate pname theo §14.4.
static bool PointPnameOk(GLenum p, bool* isFloat) {
    if (p == 0x8128) { *isFloat = true; return true; }
    if (p == 0x8CA0) { *isFloat = false; return true; }
    return false;
}
void glPointParameterf(GLenum p, GLfloat v) {
    Context& c = Context::Current();
    bool isF = false;
    if (!PointPnameOk(p, &isF) || !isF) { c.errors.Record(0x0500); return; }
    if (v < 0.0f) { c.errors.Record(0x0501); return; }
    c.state.SetShadow(p, &v, 4);
}
void glPointParameterfv(GLenum p, const GLfloat* v) {
    Context& c = Context::Current();
    bool isF = false;
    if (!PointPnameOk(p, &isF) || !isF || !v) { c.errors.Record(0x0500); return; }
    if (v[0] < 0.0f) { c.errors.Record(0x0501); return; }
    c.state.SetShadow(p, v, 4);
}
void glPointParameteri(GLenum p, GLint v) {
    Context& c = Context::Current();
    bool isF = false;
    if (!PointPnameOk(p, &isF) || isF) { c.errors.Record(0x0500); return; }
    // POINT_SPRITE_COORD_ORIGIN: chỉ UPPER_LEFT (0x8CA1) / LOWER_LEFT (0x8CA2).
    if (v != 0x8CA1 && v != 0x8CA2) { c.errors.Record(0x0501); return; }
    c.state.SetShadow(p, &v, 4);
}
void glPointParameteriv(GLenum p, const GLint* v) {
    Context& c = Context::Current();
    bool isF = false;
    if (!PointPnameOk(p, &isF) || isF || !v) { c.errors.Record(0x0500); return; }
    if (v[0] != 0x8CA1 && v[0] != 0x8CA2) { c.errors.Record(0x0501); return; }
    c.state.SetShadow(p, v, 4);
}
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    Context& c = Context::Current();
    if (LegacyCheckBeginEndAllowed(c, "glViewport")) return;
    if (w < 0 || h < 0) { c.errors.Record(0x0501); return; } // INVALID_VALUE (§14.9)
    if (LegacyRecordViewport(x, y, w, h)) return;
    c.state.SetViewport(0, (float)x, (float)y, (float)w, (float)h);
}
void glViewportArrayv(GLuint f, GLsizei n, const GLfloat* v) {
    Context& c = Context::Current();
    // INVALID_VALUE nếu count âm hoặc con trỏ NULL (trước đây deref NULL).
    if (n < 0) { c.errors.Record(0x0501); return; }
    if (n > 0 && !v) { c.errors.Record(0x0501); return; }
    for (GLsizei i = 0; i < n; ++i) c.state.SetViewport(f + i, v[4*i], v[4*i+1], v[4*i+2], v[4*i+3]);
}
void glViewportIndexedf(GLuint i, GLfloat x, GLfloat y, GLfloat w, GLfloat h) { Context::Current().state.SetViewport(i, x, y, w, h); }
void glViewportIndexedfv(GLuint i, const GLfloat* v) {
    Context& c = Context::Current();
    if (!v) { c.errors.Record(0x0501); return; }  // NULL → INVALID_VALUE
    c.state.SetViewport(i, v[0], v[1], v[2], v[3]);
}
// --- Scissor (ARB_viewport_array / GL 4.6 §14.9.2) ---
// Mỗi viewport index có một scissor box riêng; lệnh indexed ghi đúng box của
// index đó (trước đây mọi lệnh đều ghi vào box của viewport 0).
void glScissor(GLint x, GLint y, GLsizei w, GLsizei h) {
    Context& c = Context::Current();
    if (w < 0 || h < 0) { c.errors.Record(0x0501); return; } // INVALID_VALUE
    if (LegacyRecordScissor(x, y, w, h)) return;
    // glScissor đặt box cho TẤT CẢ viewport (spec §14.9.2).
    c.state.SetScissorAll(x, y, w, h);
}
void glScissorArrayv(GLuint f, GLsizei n, const GLint* v) {
    Context& c = Context::Current();
    if (n < 0) { c.errors.Record(0x0501); return; } // INVALID_VALUE (count < 0)
    if (n > 0 && !v) { c.errors.Record(0x0501); return; } // NULL → INVALID_VALUE
    if (!v) return;
    // first+count vượt MAX_VIEWPORTS → INVALID_VALUE. Dùng giới hạn nội bộ
    // (kMaxViewports) vì gl_get.cpp vẫn báo GL_MAX_VIEWPORTS = 1 (xem report).
    if ((GLuint)n + f > (GLuint)kMaxViewports) { c.errors.Record(0x0501); return; }
    for (GLsizei i = 0; i < n; ++i) {
        const GLint* b = v + 4 * i;
        if (b[2] < 0 || b[3] < 0) { c.errors.Record(0x0501); return; } // INVALID_VALUE
        c.state.SetScissor((int)(f + i), b[0], b[1], b[2], b[3]);
    }
}
void glScissorIndexed(GLuint i, GLint x, GLint y, GLsizei w, GLsizei h) {
    Context& c = Context::Current();
    if (w < 0 || h < 0) { c.errors.Record(0x0501); return; } // INVALID_VALUE
    if (i >= (GLuint)kMaxViewports) { c.errors.Record(0x0501); return; }
    c.state.SetScissor((int)i, x, y, w, h);
}
void glScissorIndexedv(GLuint i, const GLint* v) {
    if (!v) return;
    glScissorIndexed(i, v[0], v[1], v[2], v[3]);
}
void glClipControl(GLenum o, GLenum d) { Context::Current().state.SetClipControl(o, d); }
void glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a) {
    uint8_t m = (r ? 1 : 0) | (g ? 2 : 0) | (b ? 4 : 0) | (a ? 8 : 0);
    Context& c = Context::Current();
    for (int i = 0; i < 8; ++i) c.state.SetColorMask((GLuint)i, m);
}
void glColorMaski(GLuint i, GLboolean r, GLboolean g, GLboolean b, GLboolean a) {
    uint8_t m = (r ? 1 : 0) | (g ? 2 : 0) | (b ? 4 : 0) | (a ? 8 : 0);
    if ((int)i < 8) Context::Current().state.SetColorMask(i, m);
}
void glDepthRangeArrayfvNV(GLuint f, GLsizei n, const GLfloat* v) {
    // Như bản OES: validate rồi ủy quyền đường core (trước đây thân rỗng —
    // wrapper C ABI cũng thiếu GateCheck nên app gọi vào không có tác dụng).
    Context& c = Context::Current();
    if (n < 0 || (n > 0 && !v)) { c.errors.Record(0x0501); return; }
    thread_local std::vector<double> tmp;
    tmp.resize((size_t)n * 2);
    for (GLsizei i = 0; i < n * 2; ++i) tmp[(size_t)i] = (double)v[i];
    glDepthRangeArrayv(f, n, tmp.data());
}
void glLogicOp(GLenum o) {
    Context& c = Context::Current();
    // GL 4.6 §17.3.9: "An INVALID_VALUE error is generated if op is not one of
    // the logicop modes in table 17.3" (0x1500..0x150F liên tục).
    if (o < 0x1500 || o > 0x150F) { c.errors.Record(0x0501); return; }
    // Shadow khoá theo pname Core (GL_LOGIC_OP_MODE = 0x0BF0) để cả
    // GL_LOGIC_OP_MODE (Core) và GL_LOGIC_OP (compat-only) đọc cùng state.
    c.state.SetShadow(0x0BF0, &o, 4);
}
void glSampleCoverage(GLfloat v, GLboolean inv) {
    Context& c = Context::Current();
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    c.state.SetShadow(0x80AA /*SAMPLE_COVERAGE_VALUE*/, &v, sizeof(v));
    GLint iv = inv ? 1 : 0;
    c.state.SetShadow(0x80AB /*SAMPLE_COVERAGE_INVERT*/, &iv, sizeof(iv));
}
void glSampleMaski(GLuint m, GLbitfield mask) {
    Context& c = Context::Current();
    if (m >= 1) { c.errors.Record(0x0501); return; } // MAX_SAMPLE_MASK_WORDS = 1
    c.state.SetShadow(0x8E52 /*SAMPLE_MASK_VALUE*/, &mask, sizeof(mask), m);
}
void glMinSampleShading(GLfloat v) {
    // GL 4.6 §14.3.1.1: "value is clamped to [0, 1] when specified".
    // Enum đúng: GL_MIN_SAMPLE_SHADING_VALUE = 0x8C37 (trước đây ghi 0x8C51 —
    // không phải enum GL nào → query luôn trả 0).
    // GL_SAMPLE_SHADING (0x8C36) là enable cap: glEnable/glDisable generic đã
    // track qua StateTracker::SetEnabled → glIsEnabled + glGetBooleanv đúng.
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    Context::Current().state.SetShadow(0x8C37 /*MIN_SAMPLE_SHADING_VALUE*/, &v, 4);
}
void glHint(GLenum t, GLenum m) { (void)t;(void)m; }
// Logic thật ở gl_legacy_raster.cpp (clamp factor [1,256] + BeginEnd check).
void LegacySetLineStipple(GLint factor, GLushort pattern);
void glLineStipple(GLint a, GLushort b) { LegacySetLineStipple(a, b); }
} // namespace tglmt::gl
