// GLSLToMSLSpirv — đường dịch GLSL → MSL bằng glslang + SPIRV-Cross (D-013).
//
// Phần dịch chính do glslang (GLSL → SPIR-V) và SPIRV-Cross (SPIR-V → MSL)
// làm; adapter KHÔNG tự dịch biểu thức/hàm GLSL. Adapter CÓ text-scan phụ
// trợ quanh bước dịch (không thay thế parser): NormalizeVersion (đưa
// #version lên đầu), DedupeIdenticalUniformBlocks/Functions (include trùng
// của Blaze3D/Iris), ScanExplicitLocations (layout(location/binding) từ
// source), DetectGlslSourceEnv (#version/profile/subroutine cho routing ở
// gl_shader.cpp), vài rewrite trên text MSL đã sinh (inject [[flat]] cho
// integer varying, atomic entry param, clip z) và quét gl_ClipDistance.
// Phần còn lại là *chuẩn hoá ABI* để link/draw path hiện có không phải đổi:
//   • gộp các uniform toàn cục thành `constant TGLMTUniforms& tglmt_u
//     [[buffer(16)]]` (đúng layout MSL mà makeUniformBuffer upload);
//   • đổi tên entry/struct: `main0` → `TGLMT_vs`/`TGLMT_fs`,
//     `main0_in` → `TGLMT_VIn`/`TGLMT_FIn`, `main0_out` → `TGLMT_VOut`/`TGLMT_FOut`;
//   • giữ quy ước location tạm 900+ cho varying/attribute không có
//     `layout(location=)` để linker gán theo tên như trước.
#include "tglmt/GLSLToMSLSpirv.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#if defined(TGLMT_GLSLANG_SPIRV_CROSS) && TGLMT_GLSLANG_SPIRV_CROSS
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <SPIRV/GlslangToSpv.h>
#include <spirv_msl.hpp>
#define TGLMT_HAS_SPIRV_PATH 1
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif
#else
#define TGLMT_HAS_SPIRV_PATH 0
#endif

namespace tglmt {
namespace {

bool IsIdentChar(char c, bool start) {
    if (c == '_') return true;
    if (start) return std::isalpha((unsigned char)c) != 0;
    return std::isalnum((unsigned char)c) != 0 || c == '_';
}

// D-014: Blaze3D/Iris prepend #define trước #version, và file #moj_import
// (fog.glsl…) có thể chứa #version riêng. glslang bắt đúng MỘT #version ở đầu.
// Giữ #version đầu tiên, bỏ các #version còn lại, đưa dòng giữ lại lên đầu.
std::string NormalizeVersion(std::string src) {
    if (src.size() >= 3 && (unsigned char)src[0] == 0xEF &&
        (unsigned char)src[1] == 0xBB && (unsigned char)src[2] == 0xBF)
        src.erase(0, 3);
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos <= src.size()) {
        size_t eol = src.find('\n', pos);
        size_t end = (eol == std::string::npos) ? src.size() : eol;
        lines.push_back(src.substr(pos, end - pos));
        if (eol == std::string::npos) break;
        pos = eol + 1;
    }
    int first = -1;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::string& line = lines[i];
        size_t nws = line.find_first_not_of(" \t\r");
        if (nws == std::string::npos || line.compare(nws, 8, "#version") != 0) continue;
        size_t after = nws + 8;
        if (after < line.size() && IsIdentChar(line[after], false)) continue;
        if (first < 0) {
            first = (int)i;
        } else {
            lines[i].clear(); // #version trong include: bỏ, giữ số dòng
        }
    }
    if (first < 0) return src;
    std::string versionLine = lines[first];
    size_t ls = versionLine.find_first_not_of(" \t\r");
    if (ls != std::string::npos) versionLine = versionLine.substr(ls);
    std::string out = versionLine + "\n";
    for (size_t i = 0; i < lines.size(); ++i) {
        if ((int)i == first) continue;
        out += lines[i];
        if (i + 1 < lines.size()) out += "\n";
    }
    return out;
}

std::string Trim(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace((unsigned char)s[b])) ++b;
    while (e > b && std::isspace((unsigned char)s[e - 1])) --e;
    return s.substr(b, e - b);
}

bool WordAt(const std::string& s, size_t p, const char* w) {
    size_t n = strlen(w);
    if (s.compare(p, n, w) != 0) return false;
    if (p > 0 && IsIdentChar(s[p - 1], false)) return false;
    if (p + n < s.size() && IsIdentChar(s[p + n], false)) return false;
    return true;
}

// Tìm từ khoá bỏ qua comment (// và /* */).
size_t FindKeywordOutsideComments(const std::string& s, const char* kw, size_t from) {
    for (size_t i = from; i < s.size();) {
        if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '/') {
            while (i < s.size() && s[i] != '\n') ++i;
            continue;
        }
        if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '*') {
            size_t e = s.find("*/", i + 2);
            i = (e == std::string::npos) ? s.size() : e + 2;
            continue;
        }
        if (WordAt(s, i, kw)) return i;
        ++i;
    }
    return std::string::npos;
}

// Xoá comment (// và /* */) và string literal (GLSL không có string literal
// trong code thường, MSL có thể) bằng cách thay bằng khoảng trắng — giữ
// nguyên độ dài + newline để vị trí tra cứu vẫn nhất quán trong bản đã strip.
// Dùng cho token scan (subroutine, atomic offset, clip distance) để không
// bắt token nằm trong comment/string.
std::string StripCommentsAndStrings(const std::string& s) {
    std::string out = s;
    size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '/') {
            while (i < s.size() && s[i] != '\n') { out[i] = ' '; ++i; }
            continue;
        }
        if (s[i] == '/' && i + 1 < s.size() && s[i + 1] == '*') {
            out[i] = out[i + 1] = ' ';
            i += 2;
            while (i < s.size()) {
                if (s[i] == '*' && i + 1 < s.size() && s[i + 1] == '/') {
                    out[i] = out[i + 1] = ' ';
                    i += 2;
                    break;
                }
                if (s[i] != '\n') out[i] = ' ';
                ++i;
            }
            continue;
        }
        if (s[i] == '"') {
            out[i] = ' ';
            ++i;
            while (i < s.size() && s[i] != '"') {
                if (s[i] == '\\' && i + 1 < s.size()) { out[i] = ' '; out[i + 1] = ' '; i += 2; continue; }
                if (s[i] != '\n') out[i] = ' ';
                ++i;
            }
            if (i < s.size()) { out[i] = ' '; ++i; }
            continue;
        }
        ++i;
    }
    return out;
}

// Tìm '}' khớp với '{' tại `open`, bỏ qua comment // /* */ và string literal
// (brace trong comment/string không được đếm).
size_t MatchBrace(const std::string& s, size_t open) {
    int d = 0;
    for (size_t i = open; i < s.size();) {
        char c = s[i];
        if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') {
            while (i < s.size() && s[i] != '\n') ++i;
            continue;
        }
        if (c == '/' && i + 1 < s.size() && s[i + 1] == '*') {
            size_t e = s.find("*/", i + 2);
            i = (e == std::string::npos) ? s.size() : e + 2;
            continue;
        }
        if (c == '"') {
            ++i;
            while (i < s.size() && s[i] != '"') {
                if (s[i] == '\\' && i + 1 < s.size()) ++i;
                ++i;
            }
            if (i < s.size()) ++i;
            continue;
        }
        if (c == '\'') {
            ++i;
            while (i < s.size() && s[i] != '\'') {
                if (s[i] == '\\' && i + 1 < s.size()) ++i;
                ++i;
            }
            if (i < s.size()) ++i;
            continue;
        }
        if (c == '{') ++d;
        else if (c == '}') {
            if (--d == 0) return i;
        }
        ++i;
    }
    return std::string::npos;
}

// Tên entry-param nội bộ do SPIRV-Cross tự phát (buffer 17..30 theo mặc định
// CompilerMSL::Options trong spirv_msl.hpp:310-323; tên thật trong
// spirv_msl.cpp + spirv_msl.hpp:1344-1349). Các param này phải giữ nguyên
// trong entry signature và KHÔNG được xếp thành plain uniform.
bool IsSpirvInternalParam(const std::string& name) {
    static const std::set<std::string> kNames = {
        "spvDrawIndex",                    // 19 draw_id_buffer_index
        "spvDynamicOffsets",               // 23 dynamic_offsets_buffer_index
        "spvViewMask",                     // 24 view_mask_buffer_index
        "spvBufferSizeConstants",          // 25 buffer_size_buffer_index
        "spvSwizzleConstants",             // 30 swizzle_buffer_index
        "spvDepthClipState",               // 17 depth_clip_state_buffer_index
        "spvEmulatedReversedDepthViewportMask", // 18 reversed_depth_viewport_buffer_index
        "spvIndirectParams",               // 29 indirect_params_buffer_index (tess)
        "spvOut",                          // 28 shader_output_buffer_index (tess)
        "spvPatchOut",                     // 27 shader_patch_output_buffer_index (tess)
        "spvTessLevel",                    // 26 shader_tess_factor_buffer_index (tess)
        "spvIn",                           // 22 shader_input_buffer_index (tess)
        "spvIndices",                      // 21 shader_index_buffer_index (VS-for-tess)
        "spvPatchIn",                      // 20 shader_patch_input_buffer_index (tess)
    };
    return kNames.count(name) != 0;
}

// GLSL cho phép khai báo lại y hệt một uniform block (Minecraft #moj_import
// cùng include 2 lần); glslang lại từ chối. Bỏ bản trùng y hệt.
std::string DedupeIdenticalUniformBlocks(const std::string& src) {
    struct Rec {
        size_t begin;
        size_t end;
    };
    std::vector<Rec> drop;
    std::set<std::string> seen;
    size_t p = 0;
    while ((p = FindKeywordOutsideComments(src, "uniform", p)) != std::string::npos) {
        size_t q = p + 7;
        while (q < src.size() && std::isspace((unsigned char)src[q])) ++q;
        size_t nb = q;
        while (q < src.size() && IsIdentChar(src[q], false)) ++q;
        std::string name = src.substr(nb, q - nb);
        if (name.empty()) { p = nb; continue; }
        while (q < src.size() && std::isspace((unsigned char)src[q])) ++q;
        if (q >= src.size() || src[q] != '{') { p = q; continue; }
        size_t open = q;
        size_t close0 = MatchBrace(src, open);
        if (close0 == std::string::npos) break;
        size_t close = close0 + 1;
        size_t r = close;
        while (r < src.size() && std::isspace((unsigned char)src[r])) ++r;
        if (r < src.size() && IsIdentChar(src[r], true)) {
            while (r < src.size() && IsIdentChar(src[r], false)) ++r;
            while (r < src.size() && std::isspace((unsigned char)src[r])) ++r;
        }
        if (r >= src.size() || src[r] != ';') { p = close; continue; }
        size_t begin = p;
        size_t b = p;
        while (b > 0 && std::isspace((unsigned char)src[b - 1])) --b;
        if (b > 0 && src[b - 1] == ')') {
            size_t ob = b - 1;
            int dd = 1;
            while (ob > 0 && dd > 0) {
                --ob;
                if (src[ob] == ')') ++dd;
                else if (src[ob] == '(') --dd;
            }
            size_t w = ob;
            while (w > 0 && std::isspace((unsigned char)src[w - 1])) --w;
            size_t we = w;
            while (w > 0 && IsIdentChar(src[w - 1], false)) --w;
            if (src.compare(w, we - w, "layout") == 0) begin = w;
        }
        // Khoá = TOÀN BỘ text khai báo (layout(...) + tên block + thân +
        // tên instance + ';'): hai block chỉ khác binding/layout hoặc khác
        // instance name không được coi là trùng.
        std::string key = src.substr(begin, r + 1 - begin);
        (void)name;
        if (!seen.insert(key).second) drop.push_back({begin, r + 1});
        p = r + 1;
    }
    if (drop.empty()) return src;
    std::string out = src;
    for (size_t i = drop.size(); i-- > 0;) out.erase(drop[i].begin, drop[i].end - drop[i].begin);
    return out;
}

#if TGLMT_HAS_SPIRV_PATH

size_t MatchBrace(const std::string& s, size_t open);

// Blaze3D inline #moj_import bằng text: cùng một include có thể xuất hiện 2
// lần (rendertype_end_portal.vsh import projection.glsl 2 lần). GLSL cho phép
// khai báo lại y hệt; glslang thì báo "function already has a body". Bỏ bản
// trùng TOÀN BỘ (header + body giống byte-for-byte); khác body là overload/redef
// thật, giữ nguyên để glslang báo lỗi trung thực.
std::string DedupeIdenticalFunctions(const std::string& src) {
    struct Def {
        size_t begin;
        size_t end;
        std::string key;
    };
    std::vector<Def> defs;
    int depth = 0;
    for (size_t i = 0; i < src.size();) {
        if (src[i] == '/' && i + 1 < src.size() && src[i + 1] == '/') {
            while (i < src.size() && src[i] != '\n') ++i;
            continue;
        }
        if (src[i] == '/' && i + 1 < src.size() && src[i + 1] == '*') {
            size_t e = src.find("*/", i + 2);
            i = (e == std::string::npos) ? src.size() : e + 2;
            continue;
        }
        if (src[i] == '{') {
            if (depth == 0) {
                size_t close = MatchBrace(src, i);
                if (close != std::string::npos) {
                    size_t p = i;
                    while (p > 0 && std::isspace((unsigned char)src[p - 1])) --p;
                    if (p > 0 && src[p - 1] == ')') {
                        size_t rp = p - 1;
                        int d = 1;
                        size_t lp = rp;
                        while (lp > 0 && d > 0) {
                            --lp;
                            if (src[lp] == ')') ++d;
                            else if (src[lp] == '(') --d;
                        }
                        if (d == 0) {
                            bool onlyWs = true;
                            for (size_t q = rp + 1; q < i; ++q)
                                if (!std::isspace((unsigned char)src[q])) { onlyWs = false; break; }
                            if (onlyWs) {
                                size_t ne = lp;
                                while (ne > 0 && std::isspace((unsigned char)src[ne - 1])) --ne;
                                size_t nb = ne;
                                while (nb > 0 && IsIdentChar(src[nb - 1], false)) --nb;
                                std::string name = src.substr(nb, ne - nb);
                                if (name != "if" && name != "for" && name != "while" &&
                                    name != "switch") {
                                    // Bắt đầu từ đầu dòng chứa tên hàm để key không
                                    // nuốt #line của include (hai bản trùng vẫn khớp),
                                    // rồi lùi tiếp qua các dòng ký tên liên tiếp
                                    // (return type / qualifier / layout nằm ở dòng
                                    // trước) cho tới khi gặp ';' hoặc '}' kết thúc
                                    // khai báo trước — nếu không, hai overload chỉ
                                    // khác return type ở dòng trước sẽ bị dedupe nhầm.
                                    size_t s = src.rfind('\n', nb);
                                    s = (s == std::string::npos) ? 0 : s + 1;
                                    while (s < nb && std::isspace((unsigned char)src[s])) ++s;
                                    for (;;) {
                                        size_t ls = s;
                                        while (ls > 0 && src[ls - 1] != '\n') --ls;
                                        if (ls == 0) break;
                                        size_t pe = ls - 1; // ký tự cuối dòng trước (trước '\n')
                                        while (pe > ls && std::isspace((unsigned char)src[pe - 1])) --pe;
                                        if (pe <= ls) break; // dòng trống: dừng
                                        char pc = src[pe - 1];
                                        if (pc == ';' || pc == '}' || pc == '{') break;
                                        size_t prevStart = ls - 1;
                                        while (prevStart > 0 && src[prevStart - 1] != '\n') --prevStart;
                                        size_t ps = prevStart;
                                        while (ps < pe && std::isspace((unsigned char)src[ps])) ++ps;
                                        if (ps >= pe) break;
                                        // Dòng trước có thể bắt đầu bằng #directive
                                        // (#line của include) — không nuốt nó vào key.
                                        if (src[ps] == '#') break;
                                        s = ps;
                                    }
                                    defs.push_back({s, close + 1, src.substr(s, close + 1 - s)});
                                }
                            }
                        }
                    }
                    i = close + 1;
                    continue;
                }
            }
            ++depth;
        } else if (src[i] == '}') {
            if (depth > 0) --depth;
        }
        ++i;
    }
    std::set<std::string> seen;
    std::vector<Def> drop;
    for (auto& d : defs)
        if (!seen.insert(d.key).second) drop.push_back(d);
    if (drop.empty()) return src;
    std::string out = src;
    for (size_t k = drop.size(); k-- > 0;)
        out.erase(drop[k].begin, drop[k].end - drop[k].begin);
    return out;
}

using spirv_cross::CompilerMSL;
using spirv_cross::Resource;
using spirv_cross::ShaderResources;
using spirv_cross::SPIRFunction;
using spirv_cross::SPIRType;
using spirv_cross::SPIRVariable;

const TBuiltInResource* SpirvResources() {
    static const TBuiltInResource r = [] {
        TBuiltInResource x = *GetDefaultResources();
        // Desktop GL 4.6 yêu cầu tối thiểu 8 atomic counter binding; default
        // glslang là 1 (đủ cho sample cũ, thiếu cho shader thật/Iris).
        x.maxAtomicCounterBindings = 8;
        x.maxVertexAtomicCounters = 8;
        x.maxTessControlAtomicCounters = 8;
        x.maxTessEvaluationAtomicCounters = 8;
        x.maxGeometryAtomicCounters = 8;
        x.maxFragmentAtomicCounters = 8;
        x.maxCombinedAtomicCounters = 8;
        x.maxVertexAtomicCounterBuffers = 8;
        x.maxTessControlAtomicCounterBuffers = 8;
        x.maxTessEvaluationAtomicCounterBuffers = 8;
        x.maxGeometryAtomicCounterBuffers = 8;
        x.maxFragmentAtomicCounterBuffers = 8;
        x.maxCombinedAtomicCounterBuffers = 8;
        x.maxAtomicCounterBufferSize = 16384;
        return x;
    }();
    return &r;
}

void EnsureGlslang() {
    static std::once_flag once;
    std::call_once(once, [] { glslang::InitializeProcess(); });
}

struct GlslEnv {
    int version = 0;
    bool core = false;
    bool hasVersion = false;
};

GlslEnv DetectGlslEnv(const std::string& src) {
    // Dùng parser dùng chung với routing (DetectGlslSourceEnv ở cuối file):
    // strip comment/string trước khi tìm #version để #version trong comment
    // không bị tính nhầm.
    GlslEnv e;
    GlslSourceEnv se = DetectGlslSourceEnv(src);
    e.version = se.version;
    e.hasVersion = se.hasVersion;
    e.core = se.isCore;
    return e;
}

const char* FirstLog(glslang::TShader& shader) {
    const char* log = shader.getInfoLog();
    return (log && *log) ? log : "(no glslang log)";
}

// ---------- MSL layout (bám đúng luật Metal, không dùng layout SPIR-V) ----------

struct SizeAlign {
    size_t size = 0;
    size_t align = 1;
    bool ok = false;
};

size_t AlignUp(size_t v, size_t a) { return a ? ((v + a - 1) / a) * a : v; }

SizeAlign LayoutOf(CompilerMSL& msl, const SPIRType& t);

// Layout của MỘT member trong struct block: ưu tiên DecorationArrayStride /
// DecorationMatrixStride từ SPIR-V (compiler.has/get_member_decoration —
// spirv_cross.hpp) khi có; không có thì fallback LayoutOf tự tính.
SizeAlign MemberLayout(CompilerMSL& msl, const SPIRType& structType, uint32_t mi,
                       const SPIRType& mt) {
    SizeAlign base = LayoutOf(msl, mt);
    if (!base.ok) return base;
    if (mt.array.size() == 1 && mt.array[0] > 0 &&
        msl.has_member_decoration(structType.self, mi, spv::DecorationArrayStride)) {
        uint32_t stride = msl.get_member_decoration(structType.self, mi,
                                                    spv::DecorationArrayStride);
        SPIRType elem = mt;
        elem.array.clear();
        SizeAlign e = LayoutOf(msl, elem);
        if (e.ok && stride > 0)
            return {(size_t)stride * (mt.array[0] - 1) + e.size, e.align, true};
    }
    if (mt.array.empty() && mt.columns > 1 &&
        msl.has_member_decoration(structType.self, mi, spv::DecorationMatrixStride)) {
        uint32_t stride = msl.get_member_decoration(structType.self, mi,
                                                    spv::DecorationMatrixStride);
        if (stride > 0 && base.size >= mt.columns) {
            size_t colSize = base.size / mt.columns;
            return {(size_t)stride * (mt.columns - 1) + colSize, base.align, true};
        }
    }
    return base;
}

SizeAlign LayoutOf(CompilerMSL& msl, const SPIRType& t) {
    if (!t.array.empty()) {
        SPIRType elem = t;
        size_t n = elem.array[0];
        elem.array.erase(elem.array.begin());
        if (elem.basetype == SPIRType::Struct) return {0, 1, false}; // ngoài subset
        SizeAlign e = LayoutOf(msl, elem);
        if (!e.ok) return e;
        size_t stride = AlignUp(e.size, e.align);
        return {stride * n, e.align, true};
    }
    if (t.basetype == SPIRType::Struct) {
        size_t off = 0, al = 1;
        for (uint32_t mi = 0; mi < t.member_types.size(); ++mi) {
            SizeAlign m = MemberLayout(msl, t, mi, msl.get_type(t.member_types[mi]));
            if (!m.ok) return m;
            if (msl.has_member_decoration(t.self, mi, spv::DecorationOffset))
                off = msl.get_member_decoration(t.self, mi, spv::DecorationOffset);
            else
                off = AlignUp(off, m.align);
            off += m.size;
            al = std::max(al, m.align);
        }
        return {AlignUp(off, al), al, true};
    }
    if (t.columns > 1) {
        size_t colSize = t.vecsize == 2 ? 8 : 16;      // vec3/vec4 chiếm 16
        size_t colStride = t.vecsize == 2 ? 8 : 16;
        return {t.columns * colStride, 16, true};
    }
    if (t.vecsize > 1) {
        if (t.vecsize == 2) return {8, 8, true};
        return {16, 16, true}; // vec3/vec4
    }
    switch (t.basetype) {
        // LƯU Ý (chưa sửa): nằm ngoài phạm vi chứng minh được trong lần sửa
        // này — bool trả 4B (như std140/SPIR-V offset; SPIRV-Cross phát
        // member bool trong MSL struct) và half vector dùng luật float ở
        // nhánh vecsize phía trên. Muốn đổi theo kích thước MSL thật
        // (bool 1B/comp, half 2B/comp) phải chứng minh được layout struct
        // TGLMTUniforms tự sinh khớp với MSL đã phát bằng cách compile Metal
        // thật — để main agent/kiểm chứng runtime làm, không đoán ở đây.
        // Riêng block member đã dùng DecorationOffset của SPIR-V khi có
        // (MemberLayout/LayoutOf ở trên) nên offset reflection không phụ
        // thuộc các kích thước fallback này.
        case SPIRType::Boolean: return {4, 4, true}; // emit thành int
        case SPIRType::Half: return {2, 2, true};
        case SPIRType::Double: return {8, 8, true};
        default: return {4, 4, true};
    }
}


// ---------- MSL struct layout (interstage raw tess) ----------
// SPIRV-Cross không expose struct interstage qua Resource; builtin block chứa
// cả member không active. Parse đúng định nghĩa MSL đã sinh để lấy sizeof/field.
struct MslFieldText {
    std::string type;
    std::string name;
    int array = 0;
};

std::string MslTrim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

bool MslStructFields(const std::string& text, const std::string& name,
                     std::vector<MslFieldText>& out, int depth = 0) {
    if (depth > 8) return false;
    const std::string key = "struct " + name;
    size_t p = text.find(key);
    if (p == std::string::npos) return false;
    p = text.find('{', p + key.size());
    if (p == std::string::npos) return false;
    size_t e = text.find("};", p + 1);
    if (e == std::string::npos) return false;
    std::string body = text.substr(p + 1, e - p - 1);
    size_t pos = 0;
    while (pos < body.size()) {
        size_t semi = body.find(';', pos);
        if (semi == std::string::npos) break;
        std::string line = body.substr(pos, semi - pos);
        pos = semi + 1;
        // bỏ attribute [[...]]
        for (;;) {
            size_t a = line.find("[[");
            if (a == std::string::npos) break;
            size_t b = line.find("]]", a + 2);
            if (b == std::string::npos) { line.erase(a); break; }
            line.erase(a, b + 2 - a);
        }
        line = MslTrim(line);
        if (line.empty() || line.rfind("//", 0) == 0) continue;
        MslFieldText f;
        // mảng C: T name[N]
        size_t lb = line.rfind('[');
        if (lb != std::string::npos && line.back() == ']') {
            std::string n = line.substr(lb + 1, line.size() - lb - 2);
            if (!n.empty() && n.find_first_not_of("0123456789") == std::string::npos) {
                f.array = std::atoi(n.c_str());
                line = MslTrim(line.substr(0, lb));
            }
        }
        size_t sp = line.find_last_of(" \t");
        if (sp == std::string::npos) continue;
        f.type = MslTrim(line.substr(0, sp));
        f.name = MslTrim(line.substr(sp + 1));
        if (f.name.empty()) continue;
        // spvUnsafeArray<T, N> (SPIRV-Cross dùng cho mảng)
        if (f.type.rfind("spvUnsafeArray<", 0) == 0 && f.type.back() == '>') {
            std::string inner = f.type.substr(15, f.type.size() - 16);
            size_t comma = inner.rfind(',');
            if (comma == std::string::npos) continue;
            std::string n = MslTrim(inner.substr(comma + 1));
            f.type = MslTrim(inner.substr(0, comma));
            f.array = std::atoi(n.c_str());
        }
        out.push_back(std::move(f));
    }
    return !out.empty();
}

SizeAlign MslTextLayout(const std::string& text, const std::string& rawType,
                        int array, int depth = 0) {
    if (depth > 8) return {};
    std::string t = rawType;
    t.erase(std::remove_if(t.begin(), t.end(),
                           [](char c) { return std::isspace((unsigned char)c) != 0; }),
            t.end());
    if (array > 0) {
        SizeAlign e = MslTextLayout(text, t, 0, depth + 1);
        if (!e.ok) return e;
        return {AlignUp(e.size, e.align) * (size_t)array, e.align, true};
    }
    if (t == "float" || t == "int" || t == "uint" || t == "bool" ||
        t == "atomic_uint")
        return {4, 4, true};
    if (t == "half" || t == "short" || t == "ushort") return {2, 2, true};
    if (t == "char" || t == "uchar") return {1, 1, true};
    if (t == "long" || t == "ulong") return {8, 8, true};
    auto vec = [&](const std::string& base, int n, size_t scalar, size_t a2, size_t a3) {
        if (t != base + std::to_string(n)) return SizeAlign{};
        if (n == 2) return SizeAlign{a2, a2, true};
        if (n == 3) return SizeAlign{a3, a3, true};
        return SizeAlign{a3, a3, true};
    };
    for (auto& b : {"float", "int", "uint"}) {
        for (int n = 2; n <= 4; ++n) {
            SizeAlign v = vec(b, n, 4, 8, 16);
            if (v.ok) return v;
        }
    }
    for (int n = 2; n <= 4; ++n) {
        SizeAlign v = vec("half", n, 2, 4, 8);
        if (v.ok) return v;
    }
    // ma trận floatCxR/halfCxR
    auto mat = [&](const std::string& base) -> SizeAlign {
        if (t.rfind(base, 0) != 0) return {};
        size_t x = t.find('x');
        if (x == std::string::npos) return {};
        int cols = std::atoi(t.substr(base.size(), x - base.size()).c_str());
        int rows = std::atoi(t.substr(x + 1).c_str());
        if (cols <= 0 || rows <= 0) return {};
        size_t col = rows == 2 ? 8 : 16;
        size_t align = rows == 2 ? 8 : 16;
        return {col * (size_t)cols, align, true};
    };
    for (auto& b : {"float", "half"}) {
        SizeAlign m = mat(b);
        if (m.ok) return m;
    }
    std::vector<MslFieldText> fields;
    if (!MslStructFields(text, t, fields, depth + 1)) return {};
    size_t off = 0, al = 1;
    for (auto& f : fields) {
        SizeAlign sa = MslTextLayout(text, f.type, f.array, depth + 1);
        if (!sa.ok) return {};
        off = AlignUp(off, sa.align);
        off += sa.size;
        al = std::max(al, sa.align);
    }
    return {AlignUp(off, al), al, true};
}

SizeAlign MslStructLayout(const std::string& text, const std::string& name) {
    std::vector<MslFieldText> fields;
    if (!MslStructFields(text, name, fields)) return {};
    size_t off = 0, al = 1;
    for (auto& f : fields) {
        SizeAlign sa = MslTextLayout(text, f.type, f.array);
        if (!sa.ok) return {};
        off = AlignUp(off, sa.align);
        off += sa.size;
        al = std::max(al, sa.align);
    }
    return {AlignUp(off, al), al, true};
}

bool StructHasBoolMember(CompilerMSL& msl, const SPIRType& t) {
    if (t.basetype != SPIRType::Struct) return false;
    for (auto mid : t.member_types) {
        const SPIRType& m = msl.get_type(mid);
        if (m.basetype == SPIRType::Boolean) return true;
        if (!m.array.empty() && m.basetype == SPIRType::Boolean) return true;
    }
    return false;
}

std::string ScalarGlslName(SPIRType::BaseType b) {
    switch (b) {
        case SPIRType::Int: return "int";
        case SPIRType::UInt: return "uint";
        case SPIRType::Boolean: return "bool";
        case SPIRType::Half: return "float";
        case SPIRType::Double: return "double";
        default: return "float";
    }
}

std::string ScalarMslName(SPIRType::BaseType b) {
    switch (b) {
        case SPIRType::Int: return "int";
        case SPIRType::UInt: return "uint";
        case SPIRType::Boolean: return "bool";
        case SPIRType::Half: return "half";
        case SPIRType::Double: return "float";
        default: return "float";
    }
}

// Tên kiểu GLSL/MSL cho scalar/vector/matrix (không phải struct/array).
void CoreTypeNames(const SPIRType& t, std::string* glsl, std::string* msl) {
    std::string sc = ScalarGlslName(t.basetype);
    std::string sm = ScalarMslName(t.basetype);
    if (t.columns > 1) {
        if (sc == "float") {
            if (t.columns == t.vecsize) {
                *glsl = "mat" + std::to_string(t.columns);
            } else {
                *glsl = "mat" + std::to_string(t.columns) + "x" + std::to_string(t.vecsize);
            }
        } else {
            *glsl = (sc == "double" ? "d" : "") + std::string("mat") +
                    std::to_string(t.columns);
        }
        *msl = sm + std::to_string(t.columns) + "x" + std::to_string(t.vecsize);
        return;
    }
    if (t.vecsize > 1) {
        std::string prefix;
        if (sc == "float") prefix = "vec";
        else if (sc == "int") prefix = "ivec";
        else if (sc == "uint") prefix = "uvec";
        else if (sc == "bool") prefix = "bvec";
        else if (sc == "double") prefix = "dvec";
        else prefix = "vec";
        *glsl = prefix + std::to_string(t.vecsize);
        *msl = sm + std::to_string(t.vecsize);
        return;
    }
    *glsl = sc;
    *msl = sm;
}

// Bóc tên kiểu MSL mà SPIRV-Cross phát thành (glsl, msl, arraySize, baseGlsl).
bool TypeFromMslText(CompilerMSL& msl, const SPIRType& t, std::string* glsl,
                     std::string* mslOut, int* arraySize) {
    const SPIRType* cur = &t;
    int dims = 0;
    int arr = 0;
    SPIRType copy = t;
    while (!copy.array.empty()) {
        if (dims == 0) arr = (int)copy.array[0];
        else if (arr != (int)copy.array[0]) return false;
        ++dims;
        copy.array.erase(copy.array.begin());
    }
    if (dims > 1) return false;
    if (copy.basetype == SPIRType::Struct) return false;
    CoreTypeNames(copy, glsl, mslOut);
    *arraySize = dims ? arr : 0;
    (void)msl;
    return true;
}

// Số location (slot vec4) một interface var chiếm: ma trận = số cột
// (mỗi cột 1 location), mảng nhân theo số phần tử, struct cộng dồn member.
// Dùng khi seed location tạm 900+ để biến sau không đè cột của biến trước.
int LocationSlotCount(CompilerMSL& msl, spirv_cross::TypeID tid, int depth = 0) {
    if (depth > 16) return 1;
    const SPIRType& t = msl.get_type(tid);
    int arrProd = 1;
    for (auto a : t.array) arrProd *= (a > 0) ? (int)a : 1;
    if (t.basetype == SPIRType::Struct) {
        int s = 0;
        for (auto mid : t.member_types) s += LocationSlotCount(msl, mid, depth + 1);
        return std::max(1, s) * arrProd;
    }
    if (t.columns > 1) return (int)t.columns * arrProd;
    return std::max(1, arrProd);
}

// Số phần tử mảng của một resource (sampler/image array): tích các chiều
// trong type_id đầy đủ (base_type_id đã bóc mảng). Không mảng => 1.
int ResourceArrayCount(CompilerMSL& msl, const Resource& r) {
    const SPIRType& t = msl.get_type(r.type_id);
    int n = 1;
    for (auto a : t.array) n *= (a > 0) ? (int)a : 1;
    return std::max(1, n);
}

// ---------- đọc location explicit từ source GLSL ----------

struct SrcLoc {
    int location = -1;
    int index = 0;
    int binding = -1;
};

void SkipSpace(const std::string& s, size_t& p) {
    for (;;) {
        while (p < s.size() && std::isspace((unsigned char)s[p])) ++p;
        if (p + 1 < s.size() && s[p] == '/' && s[p + 1] == '/') {
            while (p < s.size() && s[p] != '\n') ++p;
            continue;
        }
        if (p + 1 < s.size() && s[p] == '/' && s[p + 1] == '*') {
            size_t e = s.find("*/", p + 2);
            p = (e == std::string::npos) ? s.size() : e + 2;
            continue;
        }
        break;
    }
}

std::string ReadIdent(const std::string& s, size_t& p) {
    if (p >= s.size() || !IsIdentChar(s[p], true)) return "";
    size_t b = p;
    while (p < s.size() && IsIdentChar(s[p], false)) ++p;
    return s.substr(b, p - b);
}

int ReadInt(const std::string& s, size_t& p) {
    while (p < s.size() && std::isspace((unsigned char)s[p])) ++p;
    int neg = 1;
    if (p < s.size() && (s[p] == '-' || s[p] == '+')) { if (s[p] == '-') neg = -1; ++p; }
    int v = 0;
    bool any = false;
    while (p < s.size() && std::isdigit((unsigned char)s[p])) {
        v = v * 10 + (s[p] - '0');
        ++p;
        any = true;
    }
    return any ? v * neg : -1;
}

std::map<std::string, SrcLoc> ScanExplicitLocations(const std::string& src) {
    std::map<std::string, SrcLoc> out;
    size_t p = 0;
    while ((p = src.find("layout", p)) != std::string::npos) {
        if (!WordAt(src, p, "layout")) { p += 6; continue; }
        size_t q = p + 6;
        SkipSpace(src, q);
        if (q >= src.size() || src[q] != '(') { p += 6; continue; }
        size_t open = q, close = q + 1;
        int depth = 1;
        while (close < src.size() && depth > 0) {
            if (src[close] == '(') ++depth;
            else if (src[close] == ')') --depth;
            ++close;
        }
        if (depth != 0) break;
        std::string body = src.substr(open + 1, close - open - 2);
        int loc = -1, index = 0, binding = -1;
        size_t bp = 0;
        while ((bp = body.find("location", bp)) != std::string::npos) {
            size_t rp = bp + 8;
            while (rp < body.size() && std::isspace((unsigned char)body[rp])) ++rp;
            if (rp < body.size() && body[rp] == '=') {
                ++rp;
                loc = ReadInt(body, rp);
            }
            bp += 8;
        }
        bp = 0;
        while ((bp = body.find("index", bp)) != std::string::npos) {
            size_t rp = bp + 5;
            while (rp < body.size() && std::isspace((unsigned char)body[rp])) ++rp;
            if (rp < body.size() && body[rp] == '=') {
                ++rp;
                int v = ReadInt(body, rp);
                if (v >= 0) index = v;
            }
            bp += 5;
        }
        bp = 0;
        while ((bp = body.find("binding", bp)) != std::string::npos) {
            bool left = bp > 0 && IsIdentChar(body[bp - 1], false);
            size_t rp = bp + 7;
            bool right = rp < body.size() && IsIdentChar(body[rp], false);
            if (!left && !right) {
                while (rp < body.size() && std::isspace((unsigned char)body[rp])) ++rp;
                if (rp < body.size() && body[rp] == '=') {
                    ++rp;
                    int v = ReadInt(body, rp);
                    if (v >= 0) binding = v;
                }
            }
            bp += 7;
        }
        if (loc < 0 && binding < 0) { p = close; continue; }
        // Bỏ qualifier cho tới từ khoá khai báo I/O / uniform.
        bool isUniform = false;
        size_t d = close;
        for (;;) {
            SkipSpace(src, d);
            size_t before = d;
            std::string w = ReadIdent(src, d);
            if (w.empty()) break;
            if (w == "in" || w == "out" || w == "attribute" || w == "varying") break;
            if (w == "uniform") { isUniform = true; break; }
            if (w == "struct" || w == "buffer" || w == "shared") { d = before; break; }
            size_t save = d;
            SkipSpace(src, d);
            if (d < src.size() && src[d] == '{') { d = before; break; }
            d = save;
            if (before == d) { ++d; }
        }
        (void)isUniform;
        // Bỏ memory/precision qualifier của image: `uniform readonly image2D u;`
        // (nếu không, `readonly` bị coi là type và reflection mất tên image).
        for (;;) {
            SkipSpace(src, d);
            size_t before = d;
            std::string q = ReadIdent(src, d);
            if (q == "readonly" || q == "writeonly" || q == "coherent" ||
                q == "volatile" || q == "restrict" || q == "highp" ||
                q == "mediump" || q == "lowp")
                continue;
            d = before;
            break;
        }
        // Khai báo: TYPE a, b[N]; (uniform block: TYPE { ... };)
        SkipSpace(src, d);
        std::string type = ReadIdent(src, d);
        if (type.empty()) { p = close; continue; }
        {
            size_t save = d;
            SkipSpace(src, d);
            if (d < src.size() && src[d] == '{') {
                if (binding >= 0 || loc >= 0) out[type] = SrcLoc{loc, index, binding};
                int bd = 1;
                ++d;
                while (d < src.size() && bd > 0) {
                    if (src[d] == '{') ++bd;
                    else if (src[d] == '}') --bd;
                    ++d;
                }
                size_t semi = src.find(';', d);
                p = (semi == std::string::npos) ? src.size() : semi + 1;
                continue;
            }
            d = save;
        }
        while (true) {
            SkipSpace(src, d);
            std::string name = ReadIdent(src, d);
            if (name.empty()) break;
            size_t save = d;
            SkipSpace(src, d);
            if (d < src.size() && src[d] == '[') {
                size_t e = src.find(']', d);
                d = (e == std::string::npos) ? src.size() : e + 1;
            } else {
                d = save;
            }
            out[name] = SrcLoc{loc, index, binding};
            SkipSpace(src, d);
            if (d < src.size() && src[d] == ',') { ++d; continue; }
            break;
        }
        p = close;
    }
    return out;
}

// ---------- sửa MSL ----------

std::string ReplaceWord(std::string s, const std::string& from, const std::string& to) {
    size_t p = 0;
    while ((p = s.find(from, p)) != std::string::npos) {
        bool l = p > 0 && IsIdentChar(s[p - 1], false);
        size_t e = p + from.size();
        bool r = e < s.size() && IsIdentChar(s[e], false);
        if (!l && !r) {
            s.replace(p, from.size(), to);
            p += to.size();
        } else {
            p += from.size();
        }
    }
    return s;
}

// Thay định danh uniform (không đụng member access `.name`).
std::string ReplaceIdent(std::string& s, size_t begin, size_t end, const std::string& from,
                         const std::string& to) {
    std::string out;
    out.reserve(s.size() + (end - begin) / 8);
    out.append(s, 0, begin);
    size_t i = begin;
    while (i < end) {
        if (s.compare(i, from.size(), from) == 0) {
            bool l = i > 0 && IsIdentChar(s[i - 1], false);
            size_t e = i + from.size();
            bool r = e < s.size() && IsIdentChar(s[e], false);
            bool member = i > 0 && s[i - 1] == '.';
            if (!l && !r && !member) {
                out += to;
                i = e;
                continue;
            }
        }
        out += s[i++];
    }
    out.append(s, end, std::string::npos);
    s.swap(out);
    return s;
}

std::string RewriteLocn(std::string s, const char* fmt, int from, int to) {
    // fmt dạng "[[user(locn%d)]]" → chỉ thay SỐ bên trong, để cả
    // "[[user(locn%d), flat]]" (SPIRV-Cross gộp qualifier vào cùng group) cũng đúng.
    char probe[64];
    snprintf(probe, sizeof(probe), fmt, 0);
    std::string pat(probe);
    size_t pct = pat.find('0');
    if (pct == std::string::npos) return s;
    std::string prefix = pat.substr(0, pct);
    std::string suffix = pat.substr(pct + 1);
    size_t p = 0;
    while ((p = s.find(prefix, p)) != std::string::npos) {
        size_t q = p + prefix.size();
        size_t qe = q;
        while (qe < s.size() && std::isdigit((unsigned char)s[qe])) ++qe;
        // Chấp nhận cả dạng gộp qualifier: "[[user(locn6), flat]]" — sau số
        // là `),` chứ không phải đủ suffix `)]]`. (Bản cũ đòi khớp đủ
        // suffix nên dạng gộp bị bỏ qua im lặng, đúng ngược comment trên.)
        const bool grouped = !suffix.empty() && suffix[0] == ')' && qe < s.size() &&
                             s[qe] == ')' && qe + 1 < s.size() && s[qe + 1] == ',';
        if (qe == q || (s.compare(qe, suffix.size(), suffix) != 0 && !grouped)) { p = q; continue; }
        int cur = 0;
        for (size_t k = q; k < qe; ++k) cur = cur * 10 + (s[k] - '0');
        if (cur != from) { p = qe; continue; }
        std::string rep = std::to_string(to);
        s.replace(q, qe - q, rep);
        p = q + rep.size();
    }
    return s;
}

struct Param {
    std::string text;
    std::string typeText;
    std::string name;
    std::string attr;
};

std::vector<Param> SplitParams(const std::string& text) {
    std::vector<std::string> parts;
    int angle = 0, paren = 0, bracket = 0, brace = 0;
    size_t start = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c == '<') ++angle;
        else if (c == '>') --angle;
        else if (c == '(') ++paren;
        else if (c == ')') --paren;
        else if (c == '[') ++bracket;
        else if (c == ']') --bracket;
        else if (c == '{') ++brace;
        else if (c == '}') --brace;
        else if (c == ',' && angle == 0 && paren == 0 && bracket == 0 && brace == 0) {
            parts.push_back(text.substr(start, i - start));
            start = i + 1;
        }
    }
    parts.push_back(text.substr(start));
    std::vector<Param> out;
    for (auto& raw : parts) {
        std::string t = Trim(raw);
        if (t.empty()) continue;
        Param p;
        p.text = t;
        size_t ab = t.find("[[");
        std::string decl = t;
        if (ab != std::string::npos) {
            size_t ae = t.find("]]", ab);
            p.attr = (ae == std::string::npos) ? t.substr(ab) : t.substr(ab, ae + 2 - ab);
            decl = Trim(t.substr(0, ab));
        }
        size_t e = decl.size();
        while (e > 0 && (std::isspace((unsigned char)decl[e - 1]) || decl[e - 1] == '&')) --e;
        size_t b = e;
        while (b > 0 && IsIdentChar(decl[b - 1], false)) --b;
        p.name = decl.substr(b, e - b);
        p.typeText = Trim(decl.substr(0, b));
        if (p.typeText.rfind("constant ", 0) == 0)
            p.typeText = Trim(p.typeText.substr(9));
        while (!p.typeText.empty() && p.typeText.back() == '&')
            p.typeText = Trim(p.typeText.substr(0, p.typeText.size() - 1));
        out.push_back(std::move(p));
    }
    return out;
}

// Vá tham số helper `thread const T&` → by-value `T` (trả về số chỗ vá).
// SPIRV-Cross phát `thread const T&` cho tham số chỉ-đọc của helper (write_count=0).
// Sau khi adapter gom plain uniform vào `constant TGLMTUniforms& tglmt_u`, lời gọi
// truyền `tglmt_u.<field>` (lvalue constant) vào `thread const T&` ⇒ Metal báo
// "address space mismatch" (ca BSL deferred: AmbientOcclusion(..., tglmt_u.frameCounter, ...)).
// By-value an toàn vì callee không bao giờ ghi qua const-ref (SPIRV-Cross tự đảm bảo
// điều kiện phát const-ref là write_count==0); tham số mutable (`thread T&`, inout)
// không bị đụng. Giới hạn đã biết: tham số mảng const-ref dạng `thread const T (&a)[N]`
// không khớp mẫu → giữ nguyên (vẫn có thể lỗi như cũ, không âm thầm tệ hơn).
static int PatchConstRefParams(std::string& text) {
    const std::string kNeedle = "thread const ";
    std::string out;
    out.reserve(text.size());
    size_t i = 0;
    int patched = 0;
    while (i < text.size()) {
        size_t p = text.find(kNeedle, i);
        if (p == std::string::npos) { out += text.substr(i); break; }
        // Chỉ trong danh sách tham số: ký tự không-trắng trước `thread` là '(' hoặc ','.
        size_t prev = p;
        while (prev > 0 && std::isspace((unsigned char)text[prev - 1])) --prev;
        bool inParams = prev > 0 && (text[prev - 1] == '(' || text[prev - 1] == ',');
        size_t q = p + kNeedle.size();
        size_t t0 = q;
        while (q < text.size() && IsIdentChar(text[q], false)) ++q;
        size_t t1 = q;
        while (q < text.size() && std::isspace((unsigned char)text[q])) ++q;
        bool matched = inParams && t1 > t0 && q < text.size() && text[q] == '&';
        size_t n0 = 0, n1 = 0;
        if (matched) {
            ++q;
            while (q < text.size() && std::isspace((unsigned char)text[q])) ++q;
            n0 = q;
            while (q < text.size() && IsIdentChar(text[q], false)) ++q;
            n1 = q;
            matched = n1 > n0;
        }
        if (!matched) {
            out += text.substr(i, p + kNeedle.size() - i);
            i = p + kNeedle.size();
            continue;
        }
        out += text.substr(i, p - i);
        out += text.substr(t0, t1 - t0);
        out += ' ';
        out += text.substr(n0, n1 - n0);
        i = q;
        ++patched;
    }
    text.swap(out);
    return patched;
}

// MatchBrace: định nghĩa ở đầu file (bản bỏ qua comment/string).

bool Catches(const std::string& attr, const char* needle) {
    return attr.find(needle) != std::string::npos;
}

bool IsBlockParam(const std::set<std::string>& blockNames, const std::string& name) {
    return blockNames.count(name) != 0;
}

#endif // TGLMT_HAS_SPIRV_PATH

} // namespace

bool GLSLSpirvPathAvailable() {
#if TGLMT_HAS_SPIRV_PATH
    return true;
#else
    return false;
#endif
}

GlslSourceEnv DetectGlslSourceEnv(const std::string& src) {
    GlslSourceEnv env;
    const std::string clean = StripCommentsAndStrings(src);
    // subroutine: token độc lập ngoài comment/string (không kiểm tra sâu vị
    // trí khai báo — routing chỉ cần lệch về phía handmade là an toàn).
    for (size_t p = 0; (p = clean.find("subroutine", p)) != std::string::npos;) {
        if (WordAt(clean, p, "subroutine")) { env.hasSubroutine = true; break; }
        p += strlen("subroutine");
    }
    // #version đầu tiên ở đầu dòng (trên bản đã strip).
    size_t p = 0;
    while ((p = clean.find("#version", p)) != std::string::npos) {
        bool lineStart = true;
        for (size_t i = p; i > 0; --i) {
            char c = clean[i - 1];
            if (c == '\n') break;
            if (!std::isspace((unsigned char)c)) { lineStart = false; break; }
        }
        if (!lineStart) { p += 8; continue; }
        size_t q = p + 8;
        if (q < clean.size() && IsIdentChar(clean[q], false)) { p += 8; continue; }
        while (q < clean.size() && (clean[q] == ' ' || clean[q] == '\t')) ++q;
        int v = 0;
        bool anyDigit = false;
        while (q < clean.size() && std::isdigit((unsigned char)clean[q])) {
            v = v * 10 + (clean[q] - '0');
            ++q;
            anyDigit = true;
        }
        if (!anyDigit) { p += 8; continue; }
        env.version = v;
        env.hasVersion = true;
        size_t eol = clean.find('\n', q);
        std::string tail = clean.substr(q, eol == std::string::npos ? std::string::npos : eol - q);
        // Token profile theo từ hoàn chỉnh (tránh "core" trong từ khác).
        size_t tp = 0;
        while (tp < tail.size()) {
            while (tp < tail.size() && !IsIdentChar(tail[tp], true)) ++tp;
            size_t ts = tp;
            while (tp < tail.size() && IsIdentChar(tail[tp], false)) ++tp;
            std::string w = tail.substr(ts, tp - ts);
            if (w == "core") env.isCore = true;
            else if (w == "compatibility") env.isCompatibility = true;
            else if (w == "es") env.isES = true;
        }
        return env;
    }
    return env;
}

static bool ConvertImpl(const std::string& glsl, uint32_t stage,
                        const std::vector<uint32_t>* prebuiltSpirv,
                        const GLSLConvertResult* finalLocs,
                        const std::vector<std::pair<uint32_t, uint32_t>>* specValues,
                        GLSLConvertResult* out, std::string* error) {
#if !TGLMT_HAS_SPIRV_PATH
    (void)glsl;
    (void)stage;
    (void)prebuiltSpirv;
    (void)finalLocs;
    (void)specValues;
    (void)out;
    if (error) *error = "TGLMT build không có glslang/SPIRV-Cross";
    return false;
#else
    if (!out) return false;
    if (stage != 0x8B31u && stage != 0x8B30u && stage != 0x91B9u &&
        stage != 0x8E88u && stage != 0x8E87u) {
        if (error) *error = "SPIR-V path chỉ hỗ trợ vertex/fragment/compute/tess";
        return false;
    }
    const bool isVertex = stage == 0x8B31u;
    const bool isCompute = stage == 0x91B9u;
    const bool isFragment = stage == 0x8B30u;
    const bool isTessControl = stage == 0x8E88u;
    const bool isTessEval = stage == 0x8E87u;
    EnsureGlslang();

    const std::string src = NormalizeVersion(glsl);
    GlslEnv env = DetectGlslEnv(src);
    EShLanguage lang = isVertex ? EShLangVertex
                     : isCompute ? EShLangCompute
                     : isTessControl ? EShLangTessControl
                     : isTessEval ? EShLangTessEvaluation
                                  : EShLangFragment;
    std::string text = DedupeIdenticalUniformBlocks(src);
    text = DedupeIdenticalFunctions(text);
    // SPIRV-Cross raw TES không biết độ dài gl_in (con trỏ buffer) nên
    // `gl_in.length()` thành false. Trong TCS/TES, độ dài này chính là
    // gl_PatchVerticesIn (TCS: input CP; TES: input patch = TCS output CP).
    if (isTessControl || isTessEval) {
        for (size_t p = 0; (p = text.find("gl_in.length()", p)) != std::string::npos;)
            text.replace(p, strlen("gl_in.length()"), "gl_PatchVerticesIn");
    }
    if (text.empty() || text.back() != '\n') text += '\n';
    std::vector<uint32_t> spirv;
    if (prebuiltSpirv) {
        // D-014: re-emit từ SPIR-V đã lưu (link lần 2 trở đi / re-link).
        spirv = *prebuiltSpirv;
    } else {
        glslang::TShader shader(lang);
        const char* strings[1] = {text.c_str()};
        int lengths[1] = {(int)text.size()};
        const char* names[1] = {isVertex ? "vertex"
                               : isCompute ? "compute"
                               : isTessControl ? "tess_control"
                               : isTessEval ? "tess_evaluation"
                                            : "fragment"};
        shader.setStringsWithLengthsAndNames(strings, lengths, names, 1);
        shader.setSourceEntryPoint("main");
        shader.setEntryPoint("main");
        shader.setAutoMapBindings(true);
        shader.setAutoMapLocations(true);
        const int defaultVersion = env.hasVersion ? env.version : 110;
        // setEnvInput(..., version): tham số này là PHIÊN BẢN NGỮ NGHĨA của
        // client OpenGL (ARB_gl_spirv), KHÔNG phải #version GLSL — docs
        // glslang (ShaderLang.h, ví dụ README mẫu) cho OpenGL luôn là 100.
        // Truyền 330..460 vào đây làm tiền tố `#define GL_SPIRV 460` sai
        // ngữ nghĩa (shader nào `#if GL_SPIRV == 100` sẽ rớt). GLSL version
        // vẫn đi vào parse() qua defaultVersion ở dưới.
        shader.setEnvInput(glslang::EShSourceGlsl, lang, glslang::EShClientOpenGL, 100);
        shader.setEnvClient(glslang::EShClientOpenGL, glslang::EShTargetOpenGL_450);
        shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_0);

        if (!shader.parse(SpirvResources(), defaultVersion, false, EShMsgDefault)) {
            if (error) *error = std::string("glslang parse: ") + FirstLog(shader);
            return false;
        }
        glslang::TProgram program;
        program.addShader(&shader);
        if (!program.link(EShMsgDefault)) {
            if (error) *error = std::string("glslang link: ") + program.getInfoLog();
            return false;
        }
        if (!program.mapIO()) {
            if (error) *error = std::string("glslang mapIO: ") + program.getInfoLog();
            return false;
        }
        glslang::SpvOptions spvOptions;
        spvOptions.disableOptimizer = true;
        spvOptions.optimizeSize = false;
        spvOptions.generateDebugInfo = false;
        glslang::GlslangToSpv(*program.getIntermediate(lang), spirv, &spvOptions);
    }
    if (spirv.empty()) {
        if (error) *error = "glslang sinh SPIR-V rỗng";
        return false;
    }

    // ---- Vòng compile tối đa 2 lần (internal buffer của SPIRV-Cross) ----
    // SPIRV-Cross tự phát entry-param nội bộ ở buffer 17..30 theo mặc định
    // Options (spirv_msl.hpp:310-323), vd spvDrawIndex(19). Lần 1 cấp slot
    // user (block/atomic từ 17) như cũ rồi đọc slot nội bộ thật từ MSL đã
    // phát; nếu slot nội bộ đụng slot user đã cấp thì lần 2 bỏ qua các index
    // reserved đó khi cấp slot. Compiler được dựng lại từ SPIR-V mỗi lần
    // (compile() biến đổi IR nên không gọi lại trên cùng instance).
    struct BlockOut {
        std::string name;
        std::string mslType;
        int binding = -1;      // layout(binding=N) trong source (-1 = không có)
        int spirvBinding = 0;  // decoration (glslang autoMapBindings)
        int slot = -1;
        bool isStorage = false;
        size_t size = 0;
        const Resource* res = nullptr;
    };
    struct InternalInfo {
        std::vector<int> slots;
        bool needsDrawIndex = false;
        int drawIndexSlot = -1;
        bool needsBufferSizes = false;
        int bufferSizeSlot = -1;
        bool needsSwizzle = false;
        int swizzleSlot = -1;
        bool needsViewMask = false;
        int viewMaskSlot = -1;
        bool needsDynamicOffsets = false;
        int dynamicOffsetsSlot = -1;
    };
    auto bufferIndexOf = [](const std::string& attr) -> int {
        size_t p = attr.find("buffer(");
        if (p == std::string::npos) return -1;
        p += 7;
        int v = 0;
        bool any = false;
        while (p < attr.size() && std::isdigit((unsigned char)attr[p])) {
            v = v * 10 + (attr[p] - '0');
            p++;
            any = true;
        }
        return any ? v : -1;
    };
    const std::vector<std::pair<uint32_t, uint32_t>>* effSpec = specValues;
    if (!effSpec && finalLocs && !finalLocs->specializationValues.empty())
        effSpec = &finalLocs->specializationValues;
    CompilerMSL msl(spirv);
    ShaderResources res;
    std::vector<BlockOut> blocks;
    std::set<std::string> blockParamNames;
    const std::map<std::string, SrcLoc> explicitLocs = ScanExplicitLocations(text);
    std::vector<Resource> imageRes;
    std::vector<int> atomicAssignedSlots;
    std::map<std::string, int> tempLocOf;
    std::string mslText;
    std::vector<Param> params;
    InternalInfo internalInfo;
    std::set<int> reservedInternalSlots;
    int sampledTextureCount = 0;
    int sampledSamplerCount = 0;
    int nextTexture = 0;
    for (int passAttempt = 0; passAttempt < 2; ++passAttempt) {
    blocks.clear();
    blockParamNames.clear();
    atomicAssignedSlots.clear();
    tempLocOf.clear();
    imageRes.clear();
    sampledTextureCount = 0;
    sampledSamplerCount = 0;
    if (passAttempt > 0) {
        msl.~CompilerMSL();
        new (&msl) CompilerMSL(spirv);
    }
    CompilerMSL::Options mo;
    // MSL 2.2 là FLOOR đã test: tối thiểu để SPIRV-Cross phát
    // calculate_unclamped_lod cho textureQueryLod (MSL 2.0 bị từ chối
    // "only supported on MSL 2.2 and up"). Không có capability query runtime
    // nên không khẳng định 2.2 khả dụng trên mọi thiết bị — platform được
    // gate theo build target (iOS/macOS) và MSL 2.2 giữ nguyên như floor.
#if defined(__APPLE__)
#if TARGET_OS_IPHONE
    mo.platform = CompilerMSL::Options::iOS;
#else
    mo.platform = CompilerMSL::Options::macOS;
#endif
#else
    mo.platform = CompilerMSL::Options::macOS;
#endif
    mo.msl_version = CompilerMSL::Options::make_msl_version(2, 2);
    mo.argument_buffers = false;
    mo.enable_point_size_builtin = true;
    // sampler1D: reflection của adapter luôn khai texture2d (approx như
    // converter cũ, xem phần reflection is1D) nên MSL cũng phải phát
    // texture2d; mặc định false của SPIRV-Cross phát texture1d thật →
    // type trong MSL lệch với MTLTexture 2D mà draw bind vào.
    mo.texture_1D_as_2D = true;
    // D-014 Phase 3: TCS chạy như compute kernel. multi_patch_workgroup loại
    // stage_in và dùng spvIn/spvOut/spvIndirectParams/spvTessLevel (buffer
    // 22/28/29/26). TES dùng raw buffer input (spvIn 22, spvPatchIn 20) thay
    // cho [[stage_in]]; engine bind buffer TCS output vào đúng slot.
    if (isTessControl) mo.multi_patch_workgroup = true;
    if (isTessEval) mo.raw_buffer_tese_input = true;
    msl.set_msl_options(mo);
    // Clip-space GL [-w,w] → Metal [0,w] bằng cơ chế chuẩn của SPIRV-Cross
    // (emit_fixup chèn ở cuối entry; áp dụng cho VS + TES vì cả hai đều là
    // vertex-like có stage-out chưa capture-to-buffer, TCS bị guard bỏ qua).
    // Thay text-patch tự chèn trước `return out;` trước đây (README
    // SPIRV-Cross, mục "Clip-space conventions": với target MSL, bật
    // fixup_clipspace để chuyển [-w,w] của OpenGL thành [0,w]).
    {
        spirv_cross::CompilerGLSL::Options co;
        co.vertex.fixup_clipspace = true;
        msl.set_common_options(co);
    }
    // Đổi tên identifier trùng keyword Metal/C++ ở tầng SPIR-V (chỉ local
    // Function-storage + hàm phụ; tên tham số chỉ thu vào allNames để
    // freshName tránh trùng, không đổi tên tham số — xem sweep 2 ở dưới;
    // KHÔNG đụng global/interface vì reflection phải giữ tên GLSL gốc).
    // SPIRV-Cross giữ nguyên tên local từ OpName và danh sách cấm của nó
    // thiếu các C++ keyword → biến GLSL
    // tên `new`/`delete`/... phát thẳng vào MSL làm Metal compile fail
    // (ca BSL deferred: "bool new = ..."). Đổi trước mọi compile trong
    // vòng passAttempt (compiler dựng lại ở pass 2).
    {
        static const std::set<std::string> kMetalKeywords = {
            "new", "delete", "operator", "class", "template", "typename", "this",
            "namespace", "public", "private", "protected", "friend", "virtual",
            "throw", "try", "catch", "mutable", "explicit", "export", "register",
            "static_cast", "const_cast", "dynamic_cast", "reinterpret_cast",
            "typeid", "and", "or", "and_eq", "or_eq", "xor_eq", "not_eq",
            "bitand", "bitor", "compl", "xor", "concept", "requires", "noexcept",
            "co_await", "co_return", "co_yield", "alignas", "alignof",
            "wchar_t", "char8_t", "char16_t", "char32_t",
            "float2", "float3", "float4", "int2", "int3", "int4",
            "uint2", "uint3", "uint4", "half2", "half3", "half4",
            "bool2", "bool3", "bool4",
            // metal::bias/level/gradient* là intrinsic struct của Metal mà
            // SPIRV-Cross phát trần (vd `bias(expr)` ở lời gọi sample).
            // SPIRV-Cross tự bảo vệ BIẾN tên bias/level/gradient* nhưng
            // KHÔNG bảo vệ hàm cùng tên → hàm GLSL `float bias()` phát
            // thành `float bias(` và Metal báo "reference to 'bias' is
            // ambiguous" (log thiết bị BSL TERRAIN_SOLID). Thêm vào đây
            // để đổi tên cả biến Function lẫn hàm.
            "bias", "level", "gradient2d", "gradient3d", "gradientcube",
            "min_lod_clamp", "lod_clamp", "max_anisotropy",
            // Photon tự định nghĩa length_squared(vec2/vec3) (global.glsl) →
            // đụng metal::length_squared: "call to 'length_squared' is
            // ambiguous" khi Metal compile deferred (log Photon 1.21.11).
            "length_squared", "distance_squared",
            // Tier-2: tên address-space/builtin của Metal.
            "thread", "threadgroup", "device", "constant", "compute", "select",
        };
        auto isKeyword = [&](const std::string& n) { return kMetalKeywords.count(n) != 0; };
        std::set<std::string> allNames;
        // Sweep 1: thu mọi tên + tên plain uniform (scalar/vector/matrix/
        // array-of-scalar ở storage Uniform/UniformConstant, không phải
        // block/opaque). Predicate khớp vòng synth uniform inactive ở dưới
        // (basetype là Struct/Image/Sampler/... bị loại): chỉ plain uniform
        // mới bị gom vào TGLMTUniforms và rewrite text thành
        // tglmt_u.<name> ở thân entry, nên chỉ chúng mới cần chống shadow.
        std::set<std::string> plainUniformNames;
        msl.get_ir().for_each_typed_id<SPIRVariable>(
            [&](uint32_t id, const SPIRVariable& var) {
                std::string nm = msl.get_name(id);
                if (!nm.empty()) allNames.insert(nm);
                if ((var.storage == spv::StorageClassUniform ||
                     var.storage == spv::StorageClassUniformConstant) &&
                    !nm.empty() && nm.compare(0, 3, "gl_") != 0) {
                    const SPIRType& t = msl.get_type_from_variable(id);
                    if (t.basetype != SPIRType::Struct &&
                        t.basetype != SPIRType::Image &&
                        t.basetype != SPIRType::Sampler &&
                        t.basetype != SPIRType::SampledImage &&
                        t.basetype != SPIRType::AccelerationStructure &&
                        t.basetype != SPIRType::AtomicCounter)
                        plainUniformNames.insert(nm);
                }
            });
        std::vector<uint32_t> renameFuncs;
        msl.get_ir().for_each_typed_id<SPIRFunction>(
            [&](uint32_t fid, const SPIRFunction& fn) {
                // get_name(hàm) trả tên đã mangle kiểu "bias(f1;" (kèm chữ ký
                // overload) — tên trần là phần trước '('; so khớp keyword và
                // freshName đều phải dùng tên trần, nếu không rename không
                // bao giờ trúng (và freshName("bias") thấy "bias" chưa có
                // trong allNames nên trả nguyên "bias").
                std::string nmFull = msl.get_name(fid);
                std::string nm = nmFull.substr(0, nmFull.find('('));
                if (!nmFull.empty()) allNames.insert(nmFull);
                if (!nm.empty()) allNames.insert(nm);
                if (isKeyword(nm)) renameFuncs.push_back(fid);
                for (auto& a : fn.arguments) {
                    std::string an = msl.get_name(a.id);
                    if (!an.empty()) allNames.insert(an);
                }
            });
        // Sweep 2 (shadow): đổi tên biến Function-storage trùng plain
        // uniform hoặc trùng tên tham số fusion `tglmt_u`. Adapter rewrite
        // text ở thân entry bằng ReplaceIdent mù theo tên: local
        // `int blockEntityId = ...` shadow uniform cùng tên bị viết lại
        // thành `int tglmt_u.blockEntityId = ...` (log BSL TERRAIN_SOLID).
        // Đổi tên local ở tầng IR trước compile thì thân entry chỉ còn
        // `blockEntityId0` (ReplaceIdent bỏ qua vì `0` là ký tự định danh)
        // và use thật của uniform trước điểm shadow vẫn là tên trần để
        // rewrite thành `tglmt_u.blockEntityId`. KHÔNG đổi tên tham số hàm
        // (đã thu vào allNames ở trên): tham số shadow uniform trong hàm
        // phụ chỉ sống trong thân hàm đó, thân entry mới cần rewrite, đổi
        // tên tham số có rủi ro alias với cách SPIRV-Cross phát lời gọi.
        // KHÔNG đụng biến interface/global vì reflection giữ tên GLSL gốc.
        std::vector<uint32_t> renameIds;
        msl.get_ir().for_each_typed_id<SPIRVariable>(
            [&](uint32_t id, const SPIRVariable& var) {
                if (var.storage != spv::StorageClassFunction) return;
                std::string nm = msl.get_name(id);
                if (isKeyword(nm) || nm == "tglmt_u" || plainUniformNames.count(nm))
                    renameIds.push_back(id);
            });
        auto freshName = [&](const std::string& base) {
            std::string cand = base;
            while (allNames.count(cand)) cand += "0";
            allNames.insert(cand);
            return cand;
        };
        // Cache base->freshName theo từng loại (biến/hàm tách riêng để biến
        // và hàm cùng tên không share một tên): mọi overload của một hàm
        // (`bias()` + `bias(float)`) và mọi local cùng tên ở scope khác
        // nhau phải share MỘT tên mới, nếu không overload thứ hai thành
        // `bias00` và lời gọi/khai báo lệch nhóm overload.
        std::map<std::string, std::string> varNameCache;
        std::map<std::string, std::string> funcNameCache;
        for (uint32_t id : renameIds) {
            std::string base = msl.get_name(id);
            auto it = varNameCache.find(base);
            if (it == varNameCache.end()) it = varNameCache.emplace(base, freshName(base)).first;
            msl.set_name(id, it->second);
        }
        for (uint32_t fid : renameFuncs) {
            std::string nmFull = msl.get_name(fid);
            std::string base = nmFull.substr(0, nmFull.find('('));
            auto it = funcNameCache.find(base);
            if (it == funcNameCache.end()) it = funcNameCache.emplace(base, freshName(base)).first;
            msl.set_name(fid, it->second);
        }
    }
    // glSpecializeShader: áp specialization constants qua SPIRV-Cross
    // (get_constant theo SpecId/constant_id — spirv_cross.hpp) trước compile.
    if (effSpec && !effSpec->empty()) {
        auto specConsts = msl.get_specialization_constants();
        for (auto& want : *effSpec) {
            bool found = false;
            for (auto& sc : specConsts) {
                if (sc.constant_id != want.first) continue;
                auto& cst = msl.get_constant(sc.id);
                cst.m.c[0].r[0].u32 = want.second;
                found = true;
                break;
            }
            if (!found) {
                if (error) *error = "glSpecializeShader: specialization constant " +
                                     std::to_string(want.first) +
                                     " không tồn tại trong SPIR-V";
                return false;
            }
        }
    }

    res = msl.get_shader_resources();
    // Interface variables không dùng bị compiler prune (sampler khai nhưng không
    // sample → không ACTIVE, GL reflection phải trả -1). get_shader_resources()
    // không lọc active → lọc tay theo get_active_interface_variables().
    std::unordered_set<uint32_t> activeIds;
    for (auto id : msl.get_active_interface_variables()) activeIds.insert((uint32_t)id);
    auto keepActive = [&](auto& v) {
        size_t w = 0;
        for (size_t k = 0; k < v.size(); ++k)
            if (activeIds.count((uint32_t)v[k].id)) v[w++] = v[k];
        v.resize(w);
    };
    keepActive(res.sampled_images);
    keepActive(res.storage_images);
    keepActive(res.separate_images);
    keepActive(res.separate_samplers);
    keepActive(res.uniform_buffers);
    keepActive(res.storage_buffers);
    keepActive(res.atomic_counters);
    // Stage IO cũng phải lọc active như trên. Thiếu lọc này, FS input khai
    // báo nhưng không đọc (inactive theo GLSL — vd 1.21.11
    // rendertype_text_background.fsh khai `in vec2 texCoord0` không dùng,
    // VS không output) vẫn lọt vào reflection `inputs` dù SPIRV-Cross đã
    // prune khỏi MSL ⇒ gl_program varying-matching từ chối link oan
    // ("fragment input not written by vertex", crash khởi động 1.21.11).
    // SPIRV-Cross tự force-enable mọi Output của VS/TES (output chỉ khai
    // báo vẫn có thể được stage sau đọc) nên lọc outputs về cơ bản là
    // no-op cho VS, và đúng ngữ nghĩa cho FS output không ghi.
    keepActive(res.stage_inputs);
    keepActive(res.stage_outputs);
    auto sortByName = [](auto& v) {
        std::sort(v.begin(), v.end(),
                  [](const Resource& a, const Resource& b) { return a.name < b.name; });
    };
    sortByName(res.sampled_images);
    sortByName(res.storage_images);
    sortByName(res.separate_images);
    sortByName(res.separate_samplers);
    sortByName(res.uniform_buffers);
    sortByName(res.storage_buffers);
    sortByName(res.push_constant_buffers);
    sortByName(res.atomic_counters);

    // D-014 Phase 3: control-point position/clip cần đường legacy đã kiểm
    // chứng cull/depth/clip; raw tess chỉ nhận T4a (TCS sinh varying riêng,
    // TES dựng position). Resource (uniform/UBO/SSBO/sampler/image/atomic) đã
    // được raw hỗ trợ qua buffer slot 17..19 + texture/sampler.
    // Raw TCS input lấy từ VS capture (xem D14.7c). gl_out và clip distance
    // đã dùng buffer/attribute do SPIRV-Cross sinh.

    // D-013b: path SPIR-V là duy nhất — SSBO/atomic/image KHÔNG bị từ chối
    // nữa. SPIRV-Cross phát MSL cho SSBO/image (device T* /
    // texture2d<..., access::RW>) và reflection điền ở CUỐI hàm (sau khi
    // out->msl có text) theo hợp đồng blockSlots / atomicSlots / images mà
    // link path đã dùng. Riêng atomic counter SPIRV-Cross KHÔNG phát entry
    // param (MSL không có StorageClassAtomicCounter) — adapter bổ sung param
    // `device atomic_uint&` ở cuối hàm (xem đoạn atomic reflection).

    // BlockOut/blocks/blockParamNames/explicitLocs đã khai báo trước vòng
    // compile (ở trên) để dùng lại sau vòng lặp.
    // Interface var không có layout(location): đặt location TẠM 900+ (như
    // converter cũ) TRƯỚC khi compile. glslang auto-map gán 0 cho attribute
    // không layout → trùng `[[attribute(0)]]` của attribute explicit → Metal
    // "attribute index 0 is used more than once" (test_attr_fill_apple). Link
    // path (gl_program.cpp) gán location thật theo tên và RewriteLocns 900→N.
    if (finalLocs) {
        // D-014: link đã quyết định location cuối (attribute/varying/fragData).
        // Set thẳng decoration trước compile — không rewrite text MSL.
        auto findVar = [](const std::vector<GLSLVar>& vars,
                          const std::string& name) -> const GLSLVar* {
            for (auto& v : vars)
                if (v.name == name) return &v;
            return nullptr;
        };
        // Struct-typed IO: finalLocs chứa từng member ("cha.member"), không
        // có var tên cha. SPIRV-Cross cấp location liên tiếp từ base của
        // resource cha ⇒ đặt decoration cha = location của member đầu tiên.
        auto baseFor = [&](const std::vector<GLSLVar>& vars, const std::string& name) -> const GLSLVar* {
            const GLSLVar* fv = findVar(vars, name);
            if (fv) return fv;
            std::string prefix = name + ".";
            for (auto& v : vars)
                if (v.name.rfind(prefix, 0) == 0) return &v;
            return nullptr;
        };
        for (auto& r : res.stage_inputs) {
            const GLSLVar* fv = baseFor(finalLocs->inputs, r.name);
            if (fv && fv->location >= 0)
                msl.set_decoration(r.id, spv::DecorationLocation, (uint32_t)fv->location);
        }
        for (auto& r : res.stage_outputs) {
            const GLSLVar* fv = baseFor(finalLocs->outputs, r.name);
            if (fv && fv->location >= 0)
                msl.set_decoration(r.id, spv::DecorationLocation, (uint32_t)fv->location);
            if (!isVertex && fv && fv->index > 0)
                msl.set_decoration(r.id, spv::DecorationIndex, (uint32_t)fv->index);
        }
    } else {
        auto seedTempLocations = [&](const auto& vars) {
            // Đếm slot THẬT từ SPIRType (ma trận = số cột, mảng nhân phần tử):
            // seed theo ordinal cũ làm biến sau đè lên cột của biến trước
            // (vd mat4 không layout chiếm 4 location nhưng chỉ tiến 1).
            int cursor = kTempLocBase;
            for (size_t i = 0; i < vars.size(); ++i) {
                auto el = explicitLocs.find(vars[i].name);
                int loc = (el != explicitLocs.end() && el->second.location >= 0)
                              ? el->second.location
                              : cursor;
                tempLocOf[vars[i].name] = loc;
                cursor += LocationSlotCount(msl, vars[i].type_id);
                msl.set_decoration(vars[i].id, spv::DecorationLocation, (uint32_t)loc);
            }
        };
        seedTempLocations(res.stage_inputs);
        if (isVertex) {
            seedTempLocations(res.stage_outputs);
        } else if (res.stage_outputs.size() > 1) {
            // MRT: converter cũ emit [[color(900+ordinal)]] rồi link rewrite theo
            // glBindFragDataLocation/thứ tự khai báo.
            seedTempLocations(res.stage_outputs);
        } else if (res.stage_outputs.size() == 1) {
            // 1 output không layout: fragment dùng color(0) (Metal giới hạn
            // 0..7). TES là vertex stage → vẫn dùng 900 tạm như varying để
            // link khớp tên với FS input, rồi rewrite location cuối.
            auto el = explicitLocs.find(res.stage_outputs[0].name);
            int loc = (el != explicitLocs.end() && el->second.location >= 0)
                          ? el->second.location
                          : (isTessEval ? kTempLocBase : 0);
            msl.set_decoration(res.stage_outputs[0].id, spv::DecorationLocation,
                               (uint32_t)loc);
        }
    }
    auto addBlock = [&](const Resource& r, bool storage, int slot) {
        BlockOut b;
        b.isStorage = storage;
        b.slot = slot;
        b.res = &r;
        b.name = msl.get_name(r.base_type_id);
        if (b.name.empty() || b.name[0] == '_') {
            std::string vn = msl.get_name(r.id);
            if (!vn.empty()) b.name = vn;
        }
        b.mslType = b.name;
        auto eb = explicitLocs.find(b.name);
        int srcBinding = (eb != explicitLocs.end()) ? eb->second.binding : -1;
        // Binding decoration do glslang autoMapBindings gán có thể trùng 0 cho
        // block không khai báo binding. Nếu đăng ký MSL cho binding 0, MỌI
        // uniform rời (get_decoration mặc định 0) cũng bị ánh xạ → chúng bị
        // coi là block/giữ nguyên arg [[buffer(17)]] ⇒ Metal "cannot reserve
        // buffer location". Auto block phải có binding tổng hợp riêng.
        bool hasDecor = msl.has_decoration(r.id, spv::DecorationBinding);
        int decorBinding = hasDecor ? (int)msl.get_decoration(r.id, spv::DecorationBinding) : -1;
        bool explicitBinding = srcBinding >= 0 &&
                               (decorBinding < 0 || decorBinding == srcBinding);
        // D-014: binding SPIRV-Cross nội bộ phải DUY NHẤT giữa block/image/
        // atomic/sampler — layout(binding=0) của SSBO và atomic counter là hai
        // namespace GL khác nhau nhưng cùng khoá MSLResourceBinding, nếu dùng
        // thẳng sẽ đè nhau (B mất slot, atomic mất param). Synthetic binding
        // chỉ dùng cho MSL; binding GL thật giữ trong b.binding.
        b.spirvBinding = 100000 + slot;
        if (decorBinding != b.spirvBinding)
            msl.set_decoration(r.id, spv::DecorationBinding, (uint32_t)b.spirvBinding);
        b.binding = explicitBinding ? srcBinding : -1;
        const SPIRType& t = msl.get_type(r.base_type_id);
        SizeAlign sa = LayoutOf(msl, t);
        b.size = sa.ok ? AlignUp(sa.size, 16) : 0;
        if (b.size == 0) {
            b.size = msl.get_declared_struct_size(t);
            b.size = AlignUp(b.size, 16);
        }
        // Block không có instance name: SPIRV-Cross đặt tên tham số `_<id>`.
        blockParamNames.insert(msl.get_name(r.id));
        blockParamNames.insert("_" + std::to_string((uint32_t)r.id));
        blockParamNames.insert(b.name);
        blocks.push_back(b);
    };
    // D-014 Phase 3: SPIRV-Cross dùng buffer nội bộ 20..30 cho tess
    // (spvIn 22, patch 20/27, factors 26, out 28, indirect 29). Resource tess
    // chỉ được cấp 17..19; quá 3 block → fallback legacy (không đè internal).
    int nextSlot = 17;
    auto nextBufferSlot = [&]() -> int {
        int slot = nextSlot;
        if (isTessControl || isTessEval) {
            while (slot >= 20 && slot <= 30) ++slot;
        }
        while (reservedInternalSlots.count(slot)) ++slot;
        nextSlot = slot + 1;
        return slot;
    };
    for (auto& r : res.uniform_buffers) addBlock(r, false, nextBufferSlot());
    for (auto& r : res.storage_buffers) addBlock(r, true, nextBufferSlot());
    // Buffer slot user hợp lệ tối đa 30 (31 buffer entries/stage: 0..30).
    for (auto& b : blocks) {
        if (b.slot > 30) {
            if (error) *error = "SPIR-V adapter: quá nhiều buffer block (buffer slot >30)";
            return false;
        }
    }
    for (auto& b : blocks) {
        spirv_cross::MSLResourceBinding rb;
        rb.stage = isVertex ? spv::ExecutionModelVertex
                   : isCompute ? spv::ExecutionModelGLCompute
                   : isTessControl ? spv::ExecutionModelTessellationControl
                   : isTessEval ? spv::ExecutionModelTessellationEvaluation
                               : spv::ExecutionModelFragment;
        rb.desc_set = 0;
        rb.binding = (uint32_t)b.spirvBinding;
        rb.count = 1;
        rb.msl_buffer = (uint32_t)b.slot;
        msl.add_msl_resource_binding(rb);
    }
    const spv::ExecutionModel stageModel =
        isVertex ? spv::ExecutionModelVertex
        : isCompute ? spv::ExecutionModelGLCompute
        : isTessControl ? spv::ExecutionModelTessellationControl
        : isTessEval ? spv::ExecutionModelTessellationEvaluation
                    : spv::ExecutionModelFragment;
    {
        int texCursor = 0;
        for (size_t k = 0; k < res.sampled_images.size(); ++k) {
            auto& r = res.sampled_images[k];
            spirv_cross::MSLResourceBinding rb;
            rb.stage = stageModel;
            rb.basetype = SPIRType::Image;
            rb.desc_set = 0;
            // Synthetic binding: sampler2D và image2D đều có thể layout(binding=0)
            // (namespace GL khác nhau) → cùng khoá MSLResourceBinding.
            rb.binding = (uint32_t)(200000 + k);
            msl.set_decoration(r.id, spv::DecorationBinding, rb.binding);
            // Sampler array (sampler2D texs[N]): binding cấp theo count thật
            // và slot texture/sampler chạy liên tiếp — resource sau không đè
            // phần tử của mảng trước.
            int cnt = ResourceArrayCount(msl, r);
            rb.count = (uint32_t)cnt;
            rb.msl_texture = (uint32_t)texCursor;
            rb.msl_sampler = (uint32_t)texCursor;
            texCursor += cnt;
            msl.add_msl_resource_binding(rb);
        }
        sampledTextureCount = texCursor;
        sampledSamplerCount = texCursor;
    }
    // D-014: image/sampler tách/atomic slot tường minh — không phụ thuộc thứ tự
    // text MSL và không đụng internal buffer index của SPIRV-Cross (22..30).
    nextTexture = sampledTextureCount;
    imageRes.assign(res.storage_images.begin(), res.storage_images.end());
    imageRes.insert(imageRes.end(), res.separate_images.begin(), res.separate_images.end());
    {
        int texCursor = nextTexture;
        for (size_t k = 0; k < imageRes.size(); ++k) {
            auto& r = imageRes[k];
            // D-014: image tách dùng binding synthetic (300000+k) — layout(binding)
            // GL chỉ dùng cho image unit, không dùng làm khoá MSL.
            uint32_t binding = (uint32_t)(300000 + k);
            msl.set_decoration(r.id, spv::DecorationBinding, binding);
            spirv_cross::MSLResourceBinding rb;
            rb.stage = stageModel;
            rb.basetype = SPIRType::Image;
            rb.desc_set = 0;
            rb.binding = binding;
            int cnt = ResourceArrayCount(msl, r);
            rb.count = (uint32_t)cnt;
            rb.msl_texture = (uint32_t)texCursor;
            texCursor += cnt;
            rb.msl_sampler = 0;
            msl.add_msl_resource_binding(rb);
        }
    }
    {
        int sampCursor = sampledSamplerCount;
        for (size_t k = 0; k < res.separate_samplers.size(); ++k) {
            auto& r = res.separate_samplers[k];
            uint32_t binding = (uint32_t)(310000 + k);
            msl.set_decoration(r.id, spv::DecorationBinding, binding);
            spirv_cross::MSLResourceBinding rb;
            rb.stage = stageModel;
            rb.basetype = SPIRType::Sampler;
            rb.desc_set = 0;
            rb.binding = binding;
            int cnt = ResourceArrayCount(msl, r);
            rb.count = (uint32_t)cnt;
            rb.msl_texture = 0;
            rb.msl_sampler = (uint32_t)sampCursor;
            sampCursor += cnt;
            msl.add_msl_resource_binding(rb);
        }
    }
    int nextAtomicSlot = nextSlot;
    for (size_t k = 0; k < res.atomic_counters.size(); ++k) {
        auto& r = res.atomic_counters[k];
        // D-014: atomic counter và SSBO có thể cùng layout(binding=0) — dùng
        // synthetic binding để không đè block; binding GL giữ ở reflection.
        uint32_t binding = (uint32_t)(320000 + k);
        msl.set_decoration(r.id, spv::DecorationBinding, binding);
        spirv_cross::MSLResourceBinding rb;
        rb.stage = stageModel;
        rb.basetype = SPIRType::AtomicCounter;
        rb.desc_set = 0;
        rb.binding = binding;
        rb.count = 1;
        // Bộ cấp thống nhất mọi stage: bỏ qua dải tess 20..30 và các slot
        // internal đã reserve (vòng 2). Không reserved thì chạy liên tiếp
        // như công thức cũ (test raw ABI: block 17, atomic 18).
        int slot = nextAtomicSlot;
        if (isTessControl || isTessEval) {
            while (slot >= 20 && slot <= 30) ++slot;
        }
        while (reservedInternalSlots.count(slot)) ++slot;
        nextAtomicSlot = slot + 1;
        atomicAssignedSlots.push_back(slot);
        rb.msl_buffer = (uint32_t)slot;
        rb.msl_texture = 0;
        rb.msl_sampler = 0;
        msl.add_msl_resource_binding(rb);
    }
    for (int s : atomicAssignedSlots) {
        if (s > 30) {
            if (error) *error = "SPIR-V adapter: quá nhiều buffer (block+atomic buffer slot >30)";
            return false;
        }
    }

    mslText.clear();
    try {
        mslText = msl.compile();
    } catch (const std::exception& e) {
        if (error) *error = std::string("SPIRV-Cross: ") + e.what();
        return false;
    }
    if (mslText.empty()) {
        if (error) *error = "SPIRV-Cross sinh MSL rỗng";
        return false;
    }
    // Helper const-ref -> by-value (xem PatchConstRefParams): phải vá ngay
    // sau compile, trước mọi text-patch khác, ở cả đường compile lần đầu
    // lẫn re-emit lúc link (cùng đi qua ConvertImpl).
    PatchConstRefParams(mslText);
    // texelFetch buffer: SPIRV-Cross tự phát texture2d + helper
    // spvTexelBufferCoord(i)=(i%4096, i/4096) — BindBufTex phải đóng
    // khung W=4096 cho khớp (xem gl_readpixels_dsa.cpp).

    // ---- entry + params ----
    size_t ep = mslText.find(" main0(");
    if (ep == std::string::npos) {
        if (error) *error = "MSL không có entry main0";
        return false;
    }
    size_t open = mslText.find('(', ep);
    size_t close = open + 1;
    {
        int d = 1;
        for (; close < mslText.size() && d > 0; ++close) {
            if (mslText[close] == '(') ++d;
            else if (mslText[close] == ')') --d;
        }
        if (d != 0) {
            if (error) *error = "MSL entry signature không cân";
            return false;
        }
        --close;
    }
    params = SplitParams(mslText.substr(open + 1, close - open - 1));

    // ---- internal params của SPIRV-Cross: slot thật từ MSL đã phát ----
    internalInfo = InternalInfo{};
    for (auto& p : params) {
        if (!IsSpirvInternalParam(p.name)) continue;
        int bi = bufferIndexOf(p.attr);
        if (bi >= 0) internalInfo.slots.push_back(bi);
        if (p.name == "spvDrawIndex") {
            internalInfo.needsDrawIndex = true;
            internalInfo.drawIndexSlot = bi;
        } else if (p.name == "spvBufferSizeConstants") {
            internalInfo.needsBufferSizes = true;
            internalInfo.bufferSizeSlot = bi;
        } else if (p.name == "spvSwizzleConstants") {
            internalInfo.needsSwizzle = true;
            internalInfo.swizzleSlot = bi;
        } else if (p.name == "spvViewMask") {
            internalInfo.needsViewMask = true;
            internalInfo.viewMaskSlot = bi;
        } else if (p.name == "spvDynamicOffsets") {
            internalInfo.needsDynamicOffsets = true;
            internalInfo.dynamicOffsetsSlot = bi;
        }
    }
    std::sort(internalInfo.slots.begin(), internalInfo.slots.end());
    internalInfo.slots.erase(std::unique(internalInfo.slots.begin(), internalInfo.slots.end()),
                             internalInfo.slots.end());
    // Ba loại này draw path chưa bind được slot nào ⇒ fail rõ thay vì phát
    // MSL sai (entry thiếu buffer bắt buộc).
    if (internalInfo.needsSwizzle) {
        if (error) *error = "SPIRV-Cross internal buffer spvSwizzleConstants (buffer " +
                            std::to_string(internalInfo.swizzleSlot) +
                            ") chưa được draw path bind";
        return false;
    }
    if (internalInfo.needsViewMask) {
        if (error) *error = "SPIRV-Cross internal buffer spvViewMask (buffer " +
                            std::to_string(internalInfo.viewMaskSlot) +
                            ") chưa được draw path bind";
        return false;
    }
    if (internalInfo.needsDynamicOffsets) {
        if (error) *error = "SPIRV-Cross internal buffer spvDynamicOffsets (buffer " +
                            std::to_string(internalInfo.dynamicOffsetsSlot) +
                            ") chưa được draw path bind";
        return false;
    }
    {
        std::set<int> userSlots;
        for (auto& b : blocks) userSlots.insert(b.slot);
        for (int s : atomicAssignedSlots) userSlots.insert(s);
        bool collide = false;
        for (int s : internalInfo.slots)
            if (userSlots.count(s)) collide = true;
        if (collide) {
            if (passAttempt == 0) {
                reservedInternalSlots.insert(internalInfo.slots.begin(),
                                             internalInfo.slots.end());
                continue; // lần 2: bỏ qua reserved khi cấp slot block/atomic
            }
            if (error) *error = "SPIRV-Cross internal buffer đụng slot user cả sau recompile";
            return false;
        }
    }
    break;
    } // for passAttempt

    // ---- plain uniforms ----
    struct UniformMember {
        std::string name;
        std::string typeText;
        std::string glslType;
        std::string mslType;
        size_t offset = 0;
        size_t size = 0;
        size_t align = 1;
        int arraySize = 0;
        bool isBool = false;
    };
    std::vector<UniformMember> members;
    std::set<std::string> uniformNames;
    std::vector<std::string> kept;
    // bufferIndexOf đã khai báo trước vòng compile.
    auto typeIsBlock = [&](const std::string& typeText) {
        for (auto& b : blocks)
            if (!b.name.empty() && typeText == b.name) return true;
        return false;
    };
    for (auto& p : params) {
        // Mọi entry-param NỘI BỘ của SPIRV-Cross (spvDrawIndex,
        // spvBufferSizeConstants, spvSwizzleConstants, tess spvIn/spvOut...)
        // giữ nguyên trong signature và loại khỏi plain uniform — ở MỌI
        // stage, không chỉ tess. Slot của chúng đã thu thập ở vòng compile
        // (internalInfo) và được ghi vào reflection.
        if (IsSpirvInternalParam(p.name)) {
            kept.push_back(p.text);
            continue;
        }
        bool isUniform = false;
        int bi = bufferIndexOf(p.attr);
        if (bi >= 0) {
            // Chỉ block (theo tên tham số / tên struct) được giữ; mọi arg
            // buffer còn lại là uniform rời được gộp vào TGLMTUniforms.
            // Param nội bộ spv* đã whitelist ở trên. KHÔNG dùng buffer index
            // để phân loại: uniform rời do SPIRV-Cross cấp index động, có
            // thể trùng dải slot 17+.
            bool block = IsBlockParam(blockParamNames, p.name) || typeIsBlock(p.typeText);
            isUniform = !block;
        }
        // Sampler / stage_in / builtin: giữ nguyên.
        if (!isUniform) {
            kept.push_back(p.text);
            continue;
        }
        const SPIRType* varType = nullptr;
        {
            auto vars = msl.get_active_interface_variables();
            for (auto id : vars) {
                if (msl.get_name(id) != p.name) continue;
                {
                    auto sc = msl.get_storage_class(id);
                    // glslang đặt uniform số (không phải block) vào UniformConstant;
                    // block vào Uniform.
                    if (sc != spv::StorageClassUniform &&
                        sc != spv::StorageClassUniformConstant)
                        continue;
                }
                varType = &msl.get_type_from_variable(id);
                break;
            }
        }
        if (!varType) {
            if (error) *error = "SPIR-V adapter: không tìm thấy type uniform " + p.name;
            return false;
        }
        UniformMember m;
        m.name = p.name;
        m.typeText = p.typeText;
        if (!TypeFromMslText(msl, *varType, &m.glslType, &m.mslType, &m.arraySize)) {
            if (error) *error = "SPIR-V adapter: uniform " + p.name + " kiểu struct/array-struct";
            return false;
        }
        // isBool chỉ cho bool SCALAR không mảng: mảng bool đi đường riêng
        // ở khối overwrite bên dưới (và không nhận rewrite `(tglmt_u.x != 0)`
        // ở thân entry, thứ sẽ biến `x[i]` thành `(tglmt_u.x != 0)[i]`).
        if (varType->basetype == SPIRType::Boolean && varType->vecsize == 1 &&
            varType->array.empty())
            m.isBool = true;
        // D-013b: struct bool không còn từ chối — SPIRV-Cross phát thành bool
        // (MSL bool 1B; GL API chỉ upload bool GL_TRUE=1 qua glUniform*i).
        // Backend upload int 1/0 (4B); layout theo kích thước đã phát, an toàn
        // vì member bool thường đứng cuối hoặc pack bằng std140 đã đúng.
        SizeAlign sa = LayoutOf(msl, *varType);
        if (!sa.ok || sa.size == 0) {
            if (error) *error = "SPIR-V adapter: layout uniform lạ " + p.name;
            return false;
        }
        // MSL không có double: SPIRV-Cross phát `float` (4B). Layout phải theo
        // kiểu ĐÃ PHÁT, không theo double 8B — nếu không member sau bị lệch
        // offset (converter cũ cũng map double → float size 4).
        if (varType->basetype == SPIRType::Double && varType->vecsize == 1 &&
            varType->columns == 1 && varType->array.empty()) {
            sa = SizeAlign{4, 4, true};
        }
        m.align = sa.align;
        m.size = sa.size;
        if (m.isBool) {
            m.typeText = "int";
            m.size = 4;
            m.align = 4;
        } else if (varType->basetype == SPIRType::Boolean && varType->vecsize == 1 &&
                   m.arraySize > 0) {
            // Mảng bool: overwrite scalar ở trên làm mất chiều mảng
            // (`uniform bool x[N]` thành `int x`). Mirror đường inactive
            // bên dưới: phần tử int (upload 4B qua glUniform*i) bọc
            // spvUnsafeArray<int, N>; size giữ sa.size (LayoutOf: 4*N).
            m.typeText = "spvUnsafeArray<int, " + std::to_string(m.arraySize) + ">";
            m.align = 4;
        }
        members.push_back(std::move(m));
        uniformNames.insert(p.name);
    }
    std::sort(members.begin(), members.end(),
              [](const UniformMember& a, const UniformMember& b) { return a.name < b.name; });

    size_t offset = 0;
    for (auto& m : members) {
        offset = AlignUp(offset, m.align);
        m.offset = offset;
        offset += m.size;
    }

    // ---- plain uniform khai báo nhưng KHÔNG ACTIVE (glslang/SPIRV-Cross prune)
    // GL reflection vẫn phải trả location (hành vi cũ; test round-trip glUniform*
    // khai uniform không dùng). Chỉ synth non-opaque; sampler prune giữ -1.
    // Chèn SAU các member ACTIVE để offset/struct layout của active không đổi;
    // uniform synth không xuất hiện trong thân nên không ảnh hưởng MSL.
    {
        msl.get_ir().for_each_typed_id<SPIRVariable>(
            [&](uint32_t id, const SPIRVariable& var) {
                if (var.storage != spv::StorageClassUniformConstant &&
                    var.storage != spv::StorageClassUniform)
                    return;
                const std::string nm = msl.get_name(id);
                if (nm.empty() || uniformNames.count(nm)) return;
                if (nm.compare(0, 3, "gl_") == 0) return;
                const SPIRType& t = msl.get_type_from_variable(id);
                if (t.basetype == SPIRType::Struct || t.basetype == SPIRType::Image ||
                    t.basetype == SPIRType::Sampler ||
                    t.basetype == SPIRType::SampledImage ||
                    t.basetype == SPIRType::AccelerationStructure ||
                    t.basetype == SPIRType::AtomicCounter)
                    return;
                UniformMember m;
                m.name = nm;
                if (!TypeFromMslText(msl, t, &m.glslType, &m.mslType, &m.arraySize)) return;
                SizeAlign sa = LayoutOf(msl, t);
                if (!sa.ok || sa.size == 0) return;
                m.align = sa.align;
                m.size = sa.size;
                std::string elem = m.mslType;
                if (t.basetype == SPIRType::Boolean) {
                    elem = (t.vecsize == 1) ? "int" : ("int" + std::to_string(t.vecsize));
                } else if (t.basetype == SPIRType::Double && t.vecsize == 1 &&
                           t.columns == 1) {
                    // MSL không có double; float2 giữ đúng 8 byte CPU store.
                    elem = "float2";
                }
                m.typeText = (m.arraySize > 0)
                                 ? ("spvUnsafeArray<" + elem + ", " +
                                    std::to_string(m.arraySize) + ">")
                                 : elem;
                offset = AlignUp(offset, m.align);
                m.offset = offset;
                offset += m.size;
                uniformNames.insert(m.name);
                members.push_back(std::move(m));
            });
    }
    const size_t uniformBytes = std::max<size_t>(16, AlignUp(offset, 16));

    // ---- signature mới ----
    std::string newSig;
    newSig += "constant TGLMTUniforms& tglmt_u [[buffer(16)]]";
    for (auto& k : kept) {
        newSig += ",\n    ";
        newSig += k;
    }
    // open/close khai báo trong vòng passAttempt ở trên đã hết scope: tính lại
    // trên mslText hiện tại (chưa bị sửa từ vòng compile cuối).
    size_t sigOpen = mslText.find('(', mslText.find(" main0("));
    size_t sigClose = sigOpen + 1;
    {
        int d = 1;
        for (; sigClose < mslText.size() && d > 0; ++sigClose) {
            if (mslText[sigClose] == '(') ++d;
            else if (mslText[sigClose] == ')') --d;
        }
        --sigClose;
    }
    mslText.replace(sigOpen + 1, sigClose - sigOpen - 1, newSig);

    // ---- struct TGLMTUniforms ----
    std::string structDecl = "struct TGLMTUniforms\n{\n";
    if (members.empty()) structDecl += "    float _pad;\n";
    for (auto& m : members) {
        structDecl += "    " + m.typeText + " " + m.name + ";\n";
    }
    structDecl += "};\n\n";

    size_t ep2 = mslText.find(" main0(");
    size_t insertAt = mslText.rfind('\n', ep2);
    insertAt = (insertAt == std::string::npos) ? 0 : insertAt + 1;
    {
        size_t outDecl = mslText.rfind("struct main0_out", ep2);
        size_t inDecl = mslText.rfind("struct main0_in", ep2);
        size_t best = std::string::npos;
        if (outDecl != std::string::npos) best = outDecl;
        if (inDecl != std::string::npos && (best == std::string::npos || inDecl < best)) best = inDecl;
        if (best != std::string::npos) {
            size_t ls = mslText.rfind('\n', best);
            insertAt = (ls == std::string::npos) ? 0 : ls + 1;
        }
    }
    mslText.insert(insertAt, structDecl);

    // ---- rename entry/struct ----
    const char* entryName = isVertex ? "TGLMT_vs"
                          : isCompute ? "TGLMT_cs"
                          : isTessControl ? "TGLMT_tcs"
                          : isTessEval ? "TGLMT_tes"
                                       : "TGLMT_fs";
    const char* outStruct = isVertex ? "TGLMT_VOut"
                          : isTessControl ? "TGLMT_TCOut"
                          : isTessEval ? "TGLMT_TEOut"
                                       : "TGLMT_FOut";
    const char* inStruct = isVertex ? "TGLMT_VIn"
                         : isTessControl ? "TGLMT_TCIn"
                         : isTessEval ? "TGLMT_TEIn"
                                      : "TGLMT_FIn";
    mslText = ReplaceWord(mslText, "main0_out", outStruct);
    mslText = ReplaceWord(mslText, "main0_in", inStruct);
    mslText = ReplaceWord(mslText, "main0", entryName);

    // ---- thân hàm: rewrite uniform identifier ----
    // QUAN TRỌNG: bodyOpen/bodyClose PHẢI tính lại cho TỪNG member. Mỗi lần
    // thay `<name>` bằng `tglmt_u.<name>` (+8 ký tự/lần) làm text dài ra;
    // cửa sổ cũ sẽ ngắn đi ở đuôi thân hàm — uniform dùng ở cuối main
    // (vd nightMixer trong deferred VS, viewWidth trong composite5 FS của
    // BSL/MakeUp) không được rewrite ⇒ "use of undeclared identifier".
    for (auto& m : members) {
        size_t ep3 = mslText.find(std::string(" ") + entryName + "(");
        if (ep3 == std::string::npos) {
            if (error) *error = "MSL mất entry sau rename";
            return false;
        }
        size_t bodyOpen = mslText.find('{', ep3);
        if (bodyOpen == std::string::npos) {
            if (error) *error = "MSL entry không có thân";
            return false;
        }
        size_t bodyClose = MatchBrace(mslText, bodyOpen);
        if (bodyClose == std::string::npos) {
            if (error) *error = "MSL thân entry không cân";
            return false;
        }
        std::string to = "tglmt_u." + m.name;
        if (m.isBool) to = "(tglmt_u." + m.name + " != 0)";
        ReplaceIdent(mslText, bodyOpen + 1, bodyClose, m.name, to);
    }

    // ---- location: explicit từ source, còn lại 900+ theo slot thật đã seed ----
    auto locOf = [&](const std::string& name, int ordinal) -> SrcLoc {
        auto it = explicitLocs.find(name);
        if (it != explicitLocs.end() && it->second.location >= 0) return it->second;
        auto tl = tempLocOf.find(name);
        if (tl != tempLocOf.end()) return SrcLoc{tl->second, 0};
        return SrcLoc{kTempLocBase + ordinal, 0};
    };

    // ---- reflection ----
    out->ok = true;
    out->log.clear();
    out->msl = std::move(mslText);
    out->entryPoint = entryName;
    out->isVertex = isVertex;
    out->isCompute = isCompute;
    if (isCompute) {
        // get_entry_point() là protected; dùng execution mode công khai.
        out->localSize[0] = (int)msl.get_execution_mode_argument(spv::ExecutionModeLocalSize, 0);
        out->localSize[1] = (int)msl.get_execution_mode_argument(spv::ExecutionModeLocalSize, 1);
        out->localSize[2] = (int)msl.get_execution_mode_argument(spv::ExecutionModeLocalSize, 2);
        if (out->localSize[0] <= 0) out->localSize[0] = 1;
        if (out->localSize[1] <= 0) out->localSize[1] = 1;
        if (out->localSize[2] <= 0) out->localSize[2] = 1;
    }
    out->spirv = spirv;
    out->rawABI = true;
    out->needsDrawIndex = internalInfo.needsDrawIndex;
    out->drawIndexBufferSlot = internalInfo.drawIndexSlot;
    out->needsBufferSizes = internalInfo.needsBufferSizes;
    out->bufferSizeBufferSlot = internalInfo.bufferSizeSlot;
    out->needsSwizzle = internalInfo.needsSwizzle;
    out->swizzleBufferSlot = internalInfo.swizzleSlot;
    out->needsViewMask = internalInfo.needsViewMask;
    out->viewMaskBufferSlot = internalInfo.viewMaskSlot;
    out->needsDynamicOffsets = internalInfo.needsDynamicOffsets;
    out->dynamicOffsetsBufferSlot = internalInfo.dynamicOffsetsSlot;
    out->internalBufferSlots = internalInfo.slots;
    if (effSpec) out->specializationValues = *effSpec;
    out->uniformBufferSize = uniformBytes;
    out->fragStructOutputs = out->msl.find("[[color(") != std::string::npos;
    out->isTessControl = isTessControl;
    out->isTessEval = isTessEval;
    if (isTessControl) {
        out->tessVertices = (int)msl.get_execution_mode_argument(
            spv::ExecutionModeOutputVertices, 0);
        if (out->tessVertices <= 0) {
            if (error) *error = "tess raw: TCS thiếu layout(vertices=N)";
            return false;
        }
        out->tessFactorSlot =
            out->msl.find("spvTessLevel [[buffer(26)]]") != std::string::npos ? 26 : -1;
        out->tessHasPatchOut =
            out->msl.find("spvPatchOut [[buffer(27)]]") != std::string::npos;
        // TCS đọc input per-vertex (gl_in / in T x[]) cần VS capture; link
        // chèn capture field vào kernel VS (D14.7c). Field lạ/array → fallback.
        out->tessReadsInput =
            out->msl.find("spvIn [[buffer(22)]]") != std::string::npos;
        if (out->tessReadsInput) {
            std::vector<MslFieldText> fields;
            if (!MslStructFields(out->msl, "TGLMT_TCIn", fields)) {
                if (error) *error = "tess raw: không đọc được TGLMT_TCIn";
                return false;
            }
            for (auto& f : fields) {
                if (f.array > 0) {
                    if (error) *error = "tess raw: TCS input mảng chưa hỗ trợ (dùng legacy)";
                    return false;
                }
                out->tessInputFields.push_back({f.name, f.type, f.array});
            }
        }
    }
    if (isTessEval) {
        const auto& bits = msl.get_execution_mode_bitset();
        if (bits.get(spv::ExecutionModeTriangles)) out->tessPatchType = 3;
        else if (bits.get(spv::ExecutionModeQuads)) out->tessPatchType = 4;
        else if (bits.get(spv::ExecutionModeIsolines)) out->tessPatchType = 2;
        if (out->tessPatchType != 3 && out->tessPatchType != 4) {
            if (error) *error = "tess raw: chỉ hỗ trợ domain triangles/quads";
            return false;
        }
        if (bits.get(spv::ExecutionModeSpacingFractionalEven)) out->tessSpacing = 1;
        else if (bits.get(spv::ExecutionModeSpacingFractionalOdd)) out->tessSpacing = 2;
        if (bits.get(spv::ExecutionModeVertexOrderCw)) out->tessVertexOrder = 1;
        out->tesFactorSlot =
            out->msl.find("spvTessLevel [[buffer(26)]]") != std::string::npos ? 26 : -1;
        out->tessHasPatchIn =
            out->msl.find("spvPatchIn [[buffer(20)]]") != std::string::npos;
    }

    // Hàm điền chung cho varyings/attributes.
    auto fillIO = [&](const Resource& r, std::vector<GLSLVar>& dst, int ordinal) {
        // Struct-typed IO (vd Photon `flat out CloudsParameters clouds_params`):
        // TypeFromMslText từ chối struct ⇒ cả shaderpack fail load. Mở rộng
        // từng member thành một GLSLVar tên `cha.member`, location = base +
        // slot tích luỹ (đúng cách glslang cấp location liên tiếp cho member;
        // LocationSlotCount đã tính slot từng member). Chỉ struct không mảng;
        // mảng struct vẫn từ chối như trước.
        {
            const SPIRType& fullT = msl.get_type(r.type_id);
            if (fullT.basetype == SPIRType::Struct && fullT.array.empty()) {
                std::function<bool(spirv_cross::TypeID, const std::string&, int&)> expand =
                    [&](spirv_cross::TypeID tid, const std::string& prefix, int& nextLoc) -> bool {
                    const SPIRType& t = msl.get_type(tid);
                    if (t.basetype == SPIRType::Struct) {
                        for (size_t mi = 0; mi < t.member_types.size(); ++mi) {
                            std::string mn = msl.get_member_name(tid, (uint32_t)mi);
                            if (mn.empty()) mn = "_" + std::to_string(mi);
                            if (!expand(t.member_types[mi], prefix + "." + mn, nextLoc))
                                return false;
                        }
                        return true;
                    }
                    GLSLVar mv;
                    mv.name = prefix;
                    int ma = 0;
                    if (!TypeFromMslText(msl, t, &mv.glslType, &mv.mslType, &ma)) return false;
                    mv.arraySize = ma;
                    mv.location = nextLoc;
                    nextLoc += LocationSlotCount(msl, tid);
                    SrcLoc pl = locOf(r.name, ordinal);
                    mv.index = pl.index;
                    mv.hasExplicitLocation =
                        explicitLocs.count(r.name) && pl.location < kTempLocBase;
                    if (msl.has_decoration(r.id, spv::DecorationFlat)) mv.interpolation = "flat";
                    else if (msl.has_decoration(r.id, spv::DecorationNoPerspective))
                        mv.interpolation = "noperspective";
                    else if (msl.has_decoration(r.id, spv::DecorationCentroid))
                        mv.interpolation = "centroid";
                    dst.push_back(std::move(mv));
                    return true;
                };
                SrcLoc baseL = locOf(r.name, ordinal);
                int nextLoc = baseL.location;
                return expand(r.type_id, r.name, nextLoc);
            }
        }
        GLSLVar v;
        v.name = r.name;
        int arrSize = 0;
        // Dùng type_id (đầy đủ) chứ không phải base_type_id: base_type_id đã
        // bóc mảng ⇒ `out float vArr[2]` mất arraySize, XFB reflection
        // `vArr[1]` fail.
        if (!TypeFromMslText(msl, msl.get_type(r.type_id), &v.glslType, &v.mslType,
                             &arrSize)) {
            return false;
        }
        v.arraySize = arrSize;
        SrcLoc l = locOf(r.name, ordinal);
        v.location = l.location;
        v.index = l.index;
        v.hasExplicitLocation = explicitLocs.count(r.name) && l.location < kTempLocBase;
        if (msl.has_decoration(r.id, spv::DecorationFlat)) v.interpolation = "flat";
        else if (msl.has_decoration(r.id, spv::DecorationNoPerspective))
            v.interpolation = "noperspective";
        else if (msl.has_decoration(r.id, spv::DecorationCentroid))
            v.interpolation = "centroid";
        dst.push_back(std::move(v));
        return true;
    };

    {
        for (size_t i = 0; i < res.stage_inputs.size(); ++i) {
            if (!fillIO(res.stage_inputs[i], out->inputs, (int)i)) {
                out->ok = false;
                if (error) *error = "SPIR-V adapter: input kiểu lạ " + res.stage_inputs[i].name;
                return false;
            }
        }
        for (size_t i = 0; i < res.stage_outputs.size(); ++i) {
            if (!fillIO(res.stage_outputs[i], out->outputs, (int)i)) {
                out->ok = false;
                if (error) *error = "SPIR-V adapter: output kiểu lạ " + res.stage_outputs[i].name;
                return false;
            }
        }
    }
    // D-014 Phase 3: kích thước struct TCS out / TES in do SPIRV-Cross sinh.
    // Per-vertex và per-patch là 2 struct riêng (buffer 28/22 và 27/20); tính
    // layout theo đúng thứ tự resource và kiểu MSL đã phát.
    if (isTessControl || isTessEval) {
        // Struct interstage do SPIRV-Cross sinh chứa cả builtin; parse đúng
        // định nghĩa MSL để lấy sizeof (builtin block có member không active).
        auto setStride = [&](const char* name, size_t* dst) {
            SizeAlign sa = MslStructLayout(out->msl, name);
            if (sa.ok) *dst = sa.size;
        };
        if (isTessControl) {
            setStride("TGLMT_TCOut", &out->tessOutStride);
            setStride("TGLMT_TCPatchOut", &out->tessPatchOutStride);
            if (!out->tessPatchOutStride) setStride("main0_patchOut", &out->tessPatchOutStride);
            if (!out->tessPatchOutStride) setStride("patchOut", &out->tessPatchOutStride);
            setStride("TGLMT_TCIn", &out->tessInStride);
        } else {
            setStride("TGLMT_TEIn", &out->tessInStride);
            setStride("TGLMT_TEPatchIn", &out->tessPatchInStride);
            if (!out->tessPatchInStride) setStride("main0_patchIn", &out->tessPatchInStride);
            if (!out->tessPatchInStride) setStride("patchIn", &out->tessPatchInStride);
        }
    }

    if (finalLocs) {
        for (auto& v : out->inputs) {
            for (auto& fv : finalLocs->inputs)
                if (fv.name == v.name) { v.location = fv.location; break; }
        }
        for (auto& v : out->outputs) {
            for (auto& fv : finalLocs->outputs)
                if (fv.name == v.name) {
                    v.location = fv.location;
                    v.index = fv.index;
                    break;
                }
        }
    }

    // Thứ tự khai báo trong source (attribFill/activeAttribs của link kỳ vọng
    // thứ tự này; SPIR-V interface list không đảm bảo).
    {
        auto declPos = [&](const std::string& n) {
            size_t q = text.find(n);
            return q == std::string::npos ? text.size() : q;
        };
        auto byDecl = [&](const GLSLVar& a, const GLSLVar& b) {
            return declPos(a.name) < declPos(b.name);
        };
        std::stable_sort(out->inputs.begin(), out->inputs.end(), byDecl);
        std::stable_sort(out->outputs.begin(), out->outputs.end(), byDecl);
    }

    // Dual-source (layout(location=N, index=I)): MSL của SPIRV-Cross phát
    // `[[color(N), index(I)]]`; ABI TGLMT (và link RewriteColorIndex) dùng
    // `[[color(N+I)]]` như converter cũ. GL 3.3 chỉ hợp lệ index≠0 tại location 0.
    if (isFragment && !finalLocs) {
        for (auto& v : out->outputs) {
            int idx = 0, fromL = -1;
            bool hasIdx = false;
            for (auto& r : res.stage_outputs) {
                if (r.name != v.name) continue;
                fromL = msl.has_decoration(r.id, spv::DecorationLocation)
                            ? (int)msl.get_decoration(r.id, spv::DecorationLocation)
                            : -1;
                hasIdx = msl.has_decoration(r.id, spv::DecorationIndex);
                idx = hasIdx ? (int)msl.get_decoration(r.id, spv::DecorationIndex) : 0;
                break;
            }
            v.index = idx;
            // Nguồn có layout(location,index) là chân lý; glslang autoMap
            // location có thể dời output thứ hai sang location 1.
            int loc = v.hasExplicitLocation ? v.location : fromL;
            if (idx > 0 && loc != 0) {
                out->ok = false;
                if (error) *error = "SPIR-V adapter: dual-source index!=0 tại location " +
                                    std::to_string(loc);
                return false;
            }
            if (loc >= 0 && hasIdx) {
                std::string pat = "[[color(" + std::to_string(loc) + "), index(" +
                                  std::to_string(idx) + ")]]";
                std::string rep = "[[color(" + std::to_string(loc + idx) + ")]]";
                size_t q = 0;
                while ((q = out->msl.find(pat, q)) != std::string::npos) {
                    out->msl.replace(q, pat.size(), rep);
                    q += rep.size();
                }
            }
        }
    }

    // Re-emit (finalLocs): giữ ABI [[color(N+I)]] như converter cũ. Link đã
    // gán location/index cuối; SPIRV-Cross phát native [[color(N), index(I)]].
    if (isFragment && finalLocs) {
        for (auto& v : out->outputs) {
            if (v.location < 0) continue;
            for (int idx = 0; idx <= v.index; ++idx) {
                std::string pat = "[[color(" + std::to_string(v.location) + "), index(" +
                                  std::to_string(idx) + ")]]";
                std::string rep = "[[color(" + std::to_string(v.location + idx) + ")]]";
                size_t q = 0;
                while ((q = out->msl.find(pat, q)) != std::string::npos) {
                    out->msl.replace(q, pat.size(), rep);
                    q += rep.size();
                }
            }
        }
    }

    // Rewrite location thật: 2 pha qua sentinel để hoán vị 0↔1 không đè nhau.
    auto remap = [&](std::vector<GLSLVar>& vars, const auto& src,
                     const char* fmt, bool colorSingleSkip) {
        auto fromOf = [&](const std::string& name) -> int {
            for (auto& r : src)
                if (r.name == name)
                    return msl.has_decoration(r.id, spv::DecorationLocation)
                               ? (int)msl.get_decoration(r.id, spv::DecorationLocation)
                               : -1;
            // Member đã mở rộng ("cha.member..."): base của resource cha +
            // slot tích luỹ theo đường dẫn member trong struct SPIRV.
            size_t dot = name.find('.');
            if (dot != std::string::npos) {
                std::string parent = name.substr(0, dot);
                for (auto& r : src) {
                    if (r.name != parent) continue;
                    if (!msl.has_decoration(r.id, spv::DecorationLocation)) return -1;
                    int base = (int)msl.get_decoration(r.id, spv::DecorationLocation);
                    spirv_cross::TypeID cur = r.type_id;
                    int off = 0;
                    size_t p = dot + 1;
                    bool ok = true;
                    while (ok) {
                        size_t nd = name.find('.', p);
                        std::string seg = name.substr(p, nd == std::string::npos ? nd : nd - p);
                        const SPIRType& t = msl.get_type(cur);
                        if (t.basetype != SPIRType::Struct) { ok = false; break; }
                        size_t mi = 0;
                        bool found = false;
                        for (; mi < t.member_types.size(); ++mi) {
                            spirv_cross::TypeID mt = t.member_types[mi];
                            std::string mn = msl.get_member_name(cur, (uint32_t)mi);
                            if (mn.empty()) mn = "_" + std::to_string(mi);
                            if (mn == seg) { found = true; break; }
                            off += LocationSlotCount(msl, mt);
                        }
                        if (!found) { ok = false; break; }
                        cur = t.member_types[mi];
                        if (nd == std::string::npos) break;
                        p = nd + 1;
                    }
                    return ok ? base + off : -1;
                }
            }
            return -1;
        };
        auto skip = [&](const GLSLVar& v) {
            if (colorSingleSkip && !v.hasExplicitLocation && vars.size() <= 1) return true;
            return false;
        };
        int sentinel = 1000;
        for (auto& v : vars) {
            if (skip(v)) continue;
            int from = fromOf(v.name);
            if (from < 0) continue;
            out->msl = RewriteLocn(out->msl, fmt, from, sentinel++);
        }
        sentinel = 1000;
        for (auto& v : vars) {
            if (skip(v)) continue;
            int from = fromOf(v.name);
            if (from < 0) continue;
            out->msl = RewriteLocn(out->msl, fmt, sentinel++, v.location);
        }
    };
    if (!finalLocs) {
        if (isVertex) {
            remap(out->inputs, res.stage_inputs, "[[attribute(%d)]]", false);
            remap(out->outputs, res.stage_outputs, "[[user(locn%d)]]", false);
        } else if (isFragment) {
            remap(out->inputs, res.stage_inputs, "[[user(locn%d)]]", false);
            remap(out->outputs, res.stage_outputs, "[[color(%d)]]", true);
        }
    }

    // SPIRV-Cross cố tình KHÔNG gắn [[flat]] cho varying kiểu integer (Metal mặc
    // định flat cho integer). ABI cũ có attribute tường minh + test kiểm tra
    // chuỗi; gắn thêm (vô hại, integer vốn đã flat) để giữ đúng hình dạng MSL.
    {
        auto injectFlat = [&](std::vector<GLSLVar>& vars) {
            for (auto& v : vars) {
                if (v.interpolation != "flat") continue;
                // Tìm đúng `locn<N>` làm token số nguyên: ký tự ngay sau số
                // phải là non-digit (nếu không, locn1 sẽ khớp locn10).
                size_t q = 0;
                bool done = false;
                while (!done && (q = out->msl.find("[[user(locn", q)) != std::string::npos) {
                    size_t d0 = q + strlen("[[user(locn");
                    size_t d1 = d0;
                    while (d1 < out->msl.size() && std::isdigit((unsigned char)out->msl[d1])) ++d1;
                    if (d1 == d0 || d1 >= out->msl.size() ||
                        std::isdigit((unsigned char)out->msl[d1])) {
                        q = d0;
                        continue;
                    }
                    int cur = 0;
                    for (size_t k = d0; k < d1; ++k) cur = cur * 10 + (out->msl[k] - '0');
                    if (cur != v.location) { q = d1; continue; }
                    size_t e = out->msl.find("]]", q);
                    if (e == std::string::npos) break;
                    std::string grp = out->msl.substr(q, e + 2 - q);
                    if (grp.find("flat") == std::string::npos)
                        out->msl.insert(e + 2, " [[flat]]");
                    done = true;
                }
            }
        };
        if (isVertex) injectFlat(out->outputs);
        else injectFlat(out->inputs);
    }

    // Iris ENTITY shim: format UShort4 nhưng shader `in ivec3 iris_Entity`;
    // Metal Apple từ chối UShort4→signed. Khai uint4 + convert int3 ở entry
    // (giống converter cũ, gl_program.attribFill dùng cls=UINT).
    if (isVertex) {
        for (auto& a : out->inputs) {
            if (a.name != "iris_Entity" || a.glslType != "ivec3") continue;
            a.forceUnsignedAttr = true;
            const char* decl = "int3 iris_Entity [[attribute(";
            size_t q = out->msl.find(decl);
            if (q == std::string::npos) break;
            out->msl.replace(q, strlen("int3 iris_Entity"), "uint4 tglmt_attr_iris_Entity");
            // Thân hàm: `in.iris_Entity` → local `iris_Entity` (đã convert
            // uint4→int3 ở entry; đọc thẳng uint3 sẽ đổi dấu khi format âm).
            const std::string key = "in.iris_Entity";
            size_t r = 0;
            while ((r = out->msl.find(key, r)) != std::string::npos) {
                size_t e = r + key.size();
                if (e < out->msl.size() && IsIdentChar(out->msl[e], false)) {
                    r = e;
                    continue;
                }
                out->msl.replace(r, key.size(), "iris_Entity");
                r += std::string("iris_Entity").size();
            }
            size_t ep = out->msl.find(" TGLMT_vs(");
            size_t bo = (ep == std::string::npos) ? std::string::npos
                                                  : out->msl.find('{', ep);
            if (bo != std::string::npos) {
                out->msl.insert(
                    bo + 1,
                    "\n    int3 iris_Entity = int3(in.tglmt_attr_iris_Entity.xyz);\n");
            }
            break;
        }
    }

    // ---- GL clip z [-1,1] → Metal [0,1]: ĐÃ chuyển sang cơ chế chuẩn ----
    // fixup_clipspace (set_common_options ở đầu ConvertImpl) để SPIRV-Cross
    // tự chèn phép đổi z trong emit_fixup() cuối entry cho VS và TES.
    // Text-patch trước đây (chèn `z*0.5+w*0.5` trước mọi `return out;`)
    // đã bỏ: cùng ngữ nghĩa nhưng là sửa text sau compile, và vòng lặp
    // hai biến của nó dùng lại bodyClose cũ cho biến thứ hai — đúng lớp
    // lỗi stale-window đã gây lỗi tail-rewrite uniform.

    // ---- builtins ----
    // compile() đã gọi update_active_builtins(); gọi LẦN HAI sẽ throw với
    // gl_ClipDistance (array_size_literal bị biến đổi sau preprocess_op_codes).
    auto hasB = [&](spv::BuiltIn b, spv::StorageClass sc) {
        return msl.has_active_builtin(b, sc);
    };
    if (isVertex) {
        out->usesPointSize = hasB(spv::BuiltInPointSize, spv::StorageClassOutput);
        out->usesVertexID = hasB(spv::BuiltInVertexIndex, spv::StorageClassInput) ||
                            hasB(spv::BuiltInVertexId, spv::StorageClassInput);
        out->usesInstanceID = hasB(spv::BuiltInInstanceIndex, spv::StorageClassInput) ||
                              hasB(spv::BuiltInInstanceId, spv::StorageClassInput);
        out->usesClipDistance = hasB(spv::BuiltInClipDistance, spv::StorageClassOutput);
    } else if (isFragment) {
        out->usesFragCoord = hasB(spv::BuiltInFragCoord, spv::StorageClassInput);
        out->usesPointCoord = hasB(spv::BuiltInPointCoord, spv::StorageClassInput);
        out->usesFrontFacing = hasB(spv::BuiltInFrontFacing, spv::StorageClassInput);
        out->usesClipDistanceIn = hasB(spv::BuiltInClipDistance, spv::StorageClassInput);
        out->usesClipDistance = out->usesClipDistanceIn;
    }
    if (out->usesClipDistanceIn || out->usesClipDistance) {
        // Metal ABI chỉ có MỘT [[clip_distance]] (index 0). Quét MỌI chỉ số
        // xuất hiện (dạng phẳng gl_ClipDistance_N do SPIRV-Cross phát, dạng
        // gl_ClipDistance[N] trong MSL, và dạng access trong GLSL source):
        // nhiều chỉ số phân biệt, hoặc bất kỳ chỉ số >0, đều reject — chỉ
        // kiểm tra lần xuất hiện đầu như trước sẽ sót gl_ClipDistance[0]
        // đứng trước gl_ClipDistance[1]. Access có chỉ số động (không phải
        // literal) không kiểm chứng được cũng reject.
        std::set<int> clipIdx;
        bool clipDynamic = false;
        auto scanClip = [&](const std::string& s, bool flattened) {
            size_t p = 0;
            const std::string key = flattened ? "gl_ClipDistance_" : "gl_ClipDistance[";
            while ((p = s.find(key, p)) != std::string::npos) {
                size_t q = p + key.size();
                // Bỏ qua khai báo kiểu `float gl_ClipDistance[N]` (token
                // type đứng trước tên): đó là kích thước mảng, không phải
                // access. Access thật thường có `.` đứng trước (out./in.)
                // hoặc bắt đầu câu lệnh.
                bool decl = false;
                {
                    size_t b = p;
                    while (b > 0 && std::isspace((unsigned char)s[b - 1])) --b;
                    size_t e = b;
                    while (b > 0 && IsIdentChar(s[b - 1], false)) --b;
                    std::string pre = s.substr(b, e - b);
                    if (pre == "float" || pre == "int" || pre == "uint" ||
                        pre == "double" || pre == "half" || pre == "bool")
                        decl = true;
                }
                if (decl) { p = q; continue; }
                if (q < s.size() && std::isdigit((unsigned char)s[q])) {
                    int n = 0;
                    while (q < s.size() && std::isdigit((unsigned char)s[q])) {
                        n = n * 10 + (s[q] - '0');
                        ++q;
                    }
                    // Sau số ở dạng [N] phải đóng ngoặc; dạng _N ký tự sau
                    // phải non-identifier để không khớp _10 trong _100...
                    bool okForm = true;
                    if (!flattened && (q >= s.size() || s[q] != ']')) okForm = false;
                    if (flattened && q < s.size() && IsIdentChar(s[q], false)) okForm = false;
                    if (okForm) clipIdx.insert(n);
                } else if (!flattened) {
                    clipDynamic = true;
                }
                p = q;
            }
        };
        scanClip(out->msl, true);
        scanClip(out->msl, false);
        scanClip(StripCommentsAndStrings(text), false);
        bool bad = clipDynamic || clipIdx.size() > 1;
        for (int n : clipIdx)
            if (n > 0) bad = true;
        if (bad) {
            out->ok = false;
            if (error) {
                std::string found;
                for (int n : clipIdx) {
                    if (!found.empty()) found += ",";
                    found += std::to_string(n);
                }
                *error = "SPIR-V adapter: gl_ClipDistance chỉ hỗ trợ index 0 (Metal có 1 clip_distance); chỉ số thấy: " +
                         (found.empty() ? std::string("(động)") : found) +
                         (clipDynamic ? " + chỉ số động" : "");
            }
            return false;
        }
    }

    // ---- plain uniforms reflection ----
    for (auto& m : members) {
        GLSLVar u;
        u.name = m.name;
        u.glslType = m.glslType;
        u.mslType = m.mslType;
        u.arraySize = m.arraySize;
        u.uniformOffset = m.offset;
        u.uniformSize = m.size;
        u.mslBufferSlot = 16;
        u.mslSize = m.size;
        auto el = explicitLocs.find(m.name);
        if (el != explicitLocs.end() && el->second.location >= 0) {
            u.location = el->second.location;
            u.index = el->second.index;
            u.hasExplicitLocation = true;
        }
        out->uniforms.push_back(std::move(u));
    }

    // ---- samplers ----
    int sampTexCursor = 0;
    for (size_t k = 0; k < res.sampled_images.size(); ++k) {
        auto& r = res.sampled_images[k];
        const SPIRType& t = msl.get_type(r.base_type_id);
        // P3 (converter cũ): sampler1D → texture2d approx (storage w×1, y=0.5).
        // SPIRV-Cross mặc định phát texture1d khi msl_options.texture_1d
        // // không bật thì cũng emit texture2d — giữ chữ ký là texture2d.
        GLSLVar s;
        s.name = r.name;
        s.isSampler = true;
        // Sampler array: MỘT var với arraySize = số phần tử (tên theo GL
        // convention — link tự thêm "[0]" khi tra từng phần tử), slot chạy
        // liên tiếp đúng như MSLResourceBinding.count đã cấp ở vòng compile.
        int sampCnt = ResourceArrayCount(msl, r);
        s.arraySize = sampCnt > 1 ? sampCnt : 0;
        s.samplerSlot = sampTexCursor;
        s.mslTextureSlot = sampTexCursor;
        s.mslSamplerSlot = sampTexCursor;
        sampTexCursor += sampCnt;
        s.isShadow = t.image.depth > 0;
        s.isCube = t.image.dim == spv::DimCube;
        s.isArray = t.image.arrayed != 0;
        s.is3D = t.image.dim == spv::Dim3D;
        s.isBuffer = t.image.dim == spv::DimBuffer;
        s.is1D = t.image.dim == spv::Dim1D;
        if (s.is1D && s.isArray) {
            // sampler1DArray: converter cũ không có nhãn riêng — bỏ qua approx,
            // giữ texture2d_array ( Metal không có texture1d_array ở subset ABI).
        }
        s.sampleType = s.isShadow ? "float"
                       : t.basetype == SPIRType::Int ? "int"
                       : t.basetype == SPIRType::UInt ? "uint"
                                                      : "float";
        std::string base = s.isBuffer ? "texture_buffer"
                           : s.isCube ? "texturecube"
                           : s.is3D ? "texture3d"
                                    : "texture2d";
        if (s.isArray) base += "_array";
        if (s.isBuffer) {
            s.mslType = "texture_buffer<" + s.sampleType + ">";
        } else if (s.isShadow) {
            std::string depthBase = s.isCube ? (s.isArray ? "depthcube_array" : "depthcube")
                                             : (s.isArray ? "depth2d_array" : "depth2d");
            s.mslType = depthBase + "<float>";
        } else {
            s.mslType = base + "<" + s.sampleType + ">";
        }
        std::string gl;
        if (s.isBuffer) {
            gl = "samplerBuffer";
            if (s.sampleType == "int") gl = "isamplerBuffer";
            if (s.sampleType == "uint") gl = "usamplerBuffer";
        } else if (s.isShadow) {
            gl = s.isCube ? (s.isArray ? "samplerCubeArrayShadow" : "samplerCubeShadow")
                          : (s.isArray ? "sampler2DArrayShadow" : "sampler2DShadow");
        } else {
            gl = s.isCube ? "samplerCube" : s.is3D ? "sampler3D" : "sampler2D";
            if (s.isArray) gl = s.isCube ? "samplerCubeArray" : "sampler2DArray";
            if (s.sampleType == "int") gl = "i" + gl;
            if (s.sampleType == "uint") gl = "u" + gl;
        }
        s.glslType = gl;
        out->samplers.push_back(std::move(s));
        out->uniforms.push_back(out->samplers.back());
    }

    // ---- separate samplers (`uniform sampler s;`) ----
    // Bình thường desktop GLSL không có dạng này (glslang từ chối — D14.5b),
    // nhưng nếu SPIR-V có separate sampler thì reflection phải có mặt trong
    // out->samplers với slot đúng như binding đã cấp (sau sampled images),
    // thay vì chỉ đăng ký binding rồi mất dấu ở vòng compile.
    {
        int sepCursor = sampledSamplerCount;
        for (auto& r : res.separate_samplers) {
            GLSLVar s;
            s.name = r.name;
            s.isSeparateSampler = true;
            int cnt = ResourceArrayCount(msl, r);
            s.arraySize = cnt > 1 ? cnt : 0;
            s.samplerSlot = sepCursor;
            s.mslSamplerSlot = sepCursor;
            s.mslTextureSlot = -1;
            s.glslType = "sampler";
            sepCursor += cnt;
            out->samplers.push_back(std::move(s));
        }
    }

    // ---- blocks ----
    for (size_t bi = 0; bi < blocks.size(); ++bi) {
        auto& b = blocks[bi];
        bool storage = b.isStorage;
        const Resource* r = b.res;
        if (!r) {
            out->ok = false;
            if (error) *error = "SPIR-V adapter: không khớp block " + b.name;
            return false;
        }
        GLSLBlock blk;
        blk.name = b.name;
        blk.bufferSize = b.size;
        blk.binding = b.binding;
        blk.isStorage = storage;
        blk.mslBufferSlot = b.slot;
        const SPIRType& bt = msl.get_type(r->base_type_id);
        size_t off = 0;
        for (size_t mi = 0; mi < bt.member_types.size(); ++mi) {
            const SPIRType& mt = msl.get_type(bt.member_types[mi]);
            GLSLVar m;
            m.name = msl.get_member_name(r->base_type_id, mi);
            if (m.name.empty()) m.name = "_m" + std::to_string(mi);
            int arrSize = 0;
            if (!TypeFromMslText(msl, mt, &m.glslType, &m.mslType, &arrSize)) {
                m.glslType.clear();
                m.mslType = msl.get_name(bt.member_types[mi]);
            }
            m.arraySize = arrSize;
            m.uniformOffset = off;
            SizeAlign sa = MemberLayout(msl, bt, (uint32_t)mi, mt);
            if (sa.ok) {
                // DecorationOffset của SPIR-V là chân lý khi có (đúng layout
                // std140/std430 mà SPIRV-Cross đã phát); fallback AlignUp.
                if (msl.has_member_decoration(bt.self, mi, spv::DecorationOffset))
                    off = msl.get_member_decoration(bt.self, mi, spv::DecorationOffset);
                else
                    off = AlignUp(off, sa.align);
                m.uniformOffset = off;
                m.uniformSize = sa.size;
                off += sa.size;
            }
            blk.members.push_back(std::move(m));
        }
        out->blocks.push_back(std::move(blk));
        out->blockSlots.push_back({b.binding, b.slot, storage, b.name});
    }

    // ---- D-013b: image thuần (image2D...) ----
    // SPIRV-Cross phát `texture2d<T> name` (không access) — link path (P6g)
    // chỉ cần reflection {name, slot, binding}; access qualifier do glslang
    // giữ qua DecorationNonWritable/NonReadable → imageAccess cho backend.
    int imageTexCursor = nextTexture;
    for (auto& r : imageRes) {
        GLSLVar im;
        im.name = r.name;
        im.isImage = true;
        im.mslTextureSlot = imageTexCursor;
        imageTexCursor += ResourceArrayCount(msl, r);
        const SPIRType& t = msl.get_type(r.base_type_id);
        bool nonWritable = msl.has_decoration(r.id, spv::DecorationNonWritable);
        bool nonReadable = msl.has_decoration(r.id, spv::DecorationNonReadable);
        im.imageAccess = (nonWritable && !nonReadable) ? 'W'
                         : (nonReadable && !nonWritable) ? 'R' : 'B';
        auto el = explicitLocs.find(r.name);
        im.imageBinding = (el != explicitLocs.end()) ? el->second.binding : -1;
        // glslType từ source: text chứa "image2D <name>" — bóc tên trước name.
        im.glslType = "image2D";
        {
            size_t p = text.find(r.name);
            if (p != std::string::npos) {
                static const char* kImgs[] = {"image2D", "uimage2D", "iimage2D",
                                              "image3D", "uimage3D", "iimage3D",
                                              "imageCube", nullptr};
                for (int i = 0; kImgs[i]; ++i) {
                    size_t ls = text.rfind(kImgs[i], p);
                    if (ls != std::string::npos && p - ls == strlen(kImgs[i]) + 1) {
                        im.glslType = kImgs[i];
                        break;
                    }
                }
            }
        }
        im.mslType = "texture2d<" +
                     std::string(t.basetype == SPIRType::UInt ? "uint"
                                 : t.basetype == SPIRType::Int ? "int" : "float") +
                     ", " +
                     std::string(im.imageAccess == 'W' ? "access::write"
                                 : im.imageAccess == 'R' ? "access::read"
                                                         : "access::read_write") +
                     ">";
        out->images.push_back(std::move(im));
    }

    // ---- D-013b: atomic counters ----
    // SPIRV-Cross phát `device atomic_uint* name` với buffer binding riêng.
    // Reflection atomicSlots: slot = buffer SPIRV-Cross cấp. Đọc binding
    // decoration glslang autoMap đã gán; offset layout(offset=M) scan source.
    const std::string cleanText = StripCommentsAndStrings(text);
    int atomicOrdinal = 0;
    for (auto& r : res.atomic_counters) {
        auto ael = explicitLocs.find(r.name);
        int binding = (ael != explicitLocs.end() && ael->second.binding >= 0)
                          ? ael->second.binding
                          : 0; // GL default atomic counter binding = 0
        int offset = 0;
        {
            // Vị trí KHAI BÁO thật trên bản đã strip comment: occurrence của
            // tên nằm trong cùng câu lệnh với layout(...) chứa offset= (không
            // có ';' ở giữa) — tránh bắt layout của khai báo trước hoặc
            // tên trong comment.
            size_t p = 0;
            while ((p = cleanText.find(r.name, p)) != std::string::npos) {
                size_t after = p + r.name.size();
                bool leftOk = p == 0 || !IsIdentChar(cleanText[p - 1], false);
                bool rightOk = after >= cleanText.size() ||
                               !IsIdentChar(cleanText[after], false);
                if (!leftOk || !rightOk) { p = after; continue; }
                size_t lp = cleanText.rfind("layout", p);
                if (lp == std::string::npos) break;
                size_t le = cleanText.find(')', lp);
                if (le == std::string::npos || le >= p) { p = after; continue; }
                // Giữa ')' đóng layout và tên phải cùng một câu lệnh.
                size_t semi = cleanText.find(';', le);
                if (semi != std::string::npos && semi < p) { p = after; continue; }
                std::string lb = cleanText.substr(lp, le - lp);
                size_t op = lb.find("offset");
                if (op != std::string::npos && WordAt(lb, op, "offset")) {
                    size_t rp = op + 6;
                    while (rp < lb.size() && std::isspace((unsigned char)lb[rp])) ++rp;
                    if (rp < lb.size() && lb[rp] == '=') {
                        ++rp;
                        int v = 0; bool any = false;
                        while (rp < lb.size() && std::isdigit((unsigned char)lb[rp])) {
                            v = v * 10 + (lb[rp] - '0'); ++rp; any = true;
                        }
                        if (any) offset = v;
                    }
                }
                break;
            }
        }
        GLSLVar ac;
        ac.name = r.name;
        ac.isAtomicCounter = true;
        ac.atomicBinding = binding;
        ac.atomicOffset = offset;
        // Slot thật do vòng compile đã cấp (đã bỏ qua reserved/tess) —
        // không tự suy lại từ nextAtomicSlot vì công thức đó sai khi có
        // slot bị bỏ qua.
        ac.mslBufferSlot = (atomicOrdinal < (int)atomicAssignedSlots.size())
                               ? atomicAssignedSlots[atomicOrdinal]
                               : -1;
        ++atomicOrdinal;
        ac.glslType = "atomic_uint";
        ac.mslType = "device atomic_uint*";
        out->atomicCounters.push_back(std::move(ac));
    }
    // D-014: SPIRV-Cross KHÔNG phát parameter cho atomic counter (MSL không
    // hỗ trợ StorageClassAtomicCounter) — nó chỉ emit `&ac` trong thân. Bổ
    // sung param `device atomic_uint& ac [[buffer(N)]]` và bỏ cast thread
    // (sai address space) để Metal compile được. Slot lấy từ reflection
    // mslBufferSlot, không scan text (param do ta thêm).
    if (!out->atomicCounters.empty()) {
        std::string atomicParams;
        for (auto& ac : out->atomicCounters) {
            atomicParams += ",\n    device atomic_uint& " + ac.name +
                            " [[buffer(" + std::to_string(ac.mslBufferSlot) + ")]]";
            out->atomicSlots.push_back(
                {ac.name, ac.atomicBinding, ac.atomicOffset, ac.mslBufferSlot});
        }
        // Thay cast `(thread atomic_uint*)&<name>` theo tên DÀI TRƯỚC và chỉ
        // khi ký tự ngay sau tên là non-identifier — nếu không, `&ac` sẽ phá
        // `&ac2` (ac là tiền tố của ac2).
        std::vector<size_t> order(out->atomicCounters.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
            return out->atomicCounters[a].name.size() >
                   out->atomicCounters[b].name.size();
        });
        for (size_t oi : order) {
            const std::string& nm = out->atomicCounters[oi].name;
            const std::string bad = "(thread atomic_uint*)&" + nm;
            size_t q = 0;
            while ((q = out->msl.find(bad, q)) != std::string::npos) {
                size_t e = q + bad.size();
                if (e < out->msl.size() && IsIdentChar(out->msl[e], false)) {
                    q = e;
                    continue;
                }
                out->msl.replace(q, bad.size(), "(&" + nm + ")");
                q += nm.size() + 3;
            }
        }
        const std::string anchor = "constant TGLMTUniforms& tglmt_u [[buffer(16)]]";
        size_t ap = out->msl.find(anchor);
        if (ap != std::string::npos)
            out->msl.insert(ap + anchor.size(), atomicParams);
    }
    // Slot cho image: SPIRV-Cross cấp texture index — bóc từ MSL text.
    for (auto& im : out->images) {
        std::string pat = "texture2d<" ;
        size_t best = std::string::npos;
        size_t p = 0;
        while ((p = out->msl.find(im.name, p)) != std::string::npos) {
            // Tìm khai báo param `[[,] texture2d<...> name [[texture(N)]]`
            size_t decl = out->msl.rfind("texture2d<", p);
            if (decl == std::string::npos) { p += im.name.size(); continue; }
            size_t tex = out->msl.find("[[texture(", p);
            size_t lineEnd = out->msl.find('\n', p);
            if (tex != std::string::npos && (lineEnd == std::string::npos || tex < lineEnd)) {
                size_t d = tex + strlen("[[texture(");
                int slot = 0; bool any = false;
                while (d < out->msl.size() && std::isdigit((unsigned char)out->msl[d])) {
                    slot = slot * 10 + (out->msl[d] - '0'); ++d; any = true;
                }
                if (any) { best = (size_t)slot; break; }
            }
            p += im.name.size();
        }
        (void)best;
        // Link path P6g tự gán slot = samplerCount + index nếu không có;
        // để im.imageBinding giữ layout binding, slot để backend gán như cũ.
    }
    // FS output <4 component (SDV khai `out vec3` khắp nơi vào buffer RGBA):
    // GL điền phần thiếu = (0,0,1); Metal bắt buộc khớp component với
    // attachment ⇒ PSO creation fail hàng loạt ("fragment shader color
    // output does not have enough components") và cả pack trắng màn hình.
    // Pad type của field trong TGLMT_FOut lên vec4 + bọc mọi gán
    // `out.<field> =` bằng constructor vec4(expr, <pad>) đúng luật GL.
    if (isFragment) {
        struct PadField {
            std::string name, vec4Type, pad, swizzle;
        };
        auto padFor = [](const std::string& ty, PadField& pf) -> bool {
            if (ty == "float")  { pf.vec4Type = "float4"; pf.pad = "0.0, 0.0, 1.0"; pf.swizzle = "x"; }
            else if (ty == "float2") { pf.vec4Type = "float4"; pf.pad = "0.0, 1.0"; pf.swizzle = "xy"; }
            else if (ty == "float3") { pf.vec4Type = "float4"; pf.pad = "1.0"; pf.swizzle = "xyz"; }
            else if (ty == "half")   { pf.vec4Type = "half4";  pf.pad = "0.0, 0.0, 1.0"; pf.swizzle = "x"; }
            else if (ty == "half2")  { pf.vec4Type = "half4";  pf.pad = "0.0, 1.0"; pf.swizzle = "xy"; }
            else if (ty == "half3")  { pf.vec4Type = "half4";  pf.pad = "1.0"; pf.swizzle = "xyz"; }
            else return false;
            return true;
        };
        std::vector<PadField> pads;
        std::vector<std::pair<size_t, size_t>> declSpans; // (pos,len) của type token
        std::vector<std::string> declTypes;
        {
            size_t blk = out->msl.find("struct TGLMT_FOut");
            if (blk != std::string::npos) {
                size_t ob = out->msl.find('{', blk);
                size_t cb = (ob == std::string::npos) ? std::string::npos
                                                     : out->msl.find("};", ob);
                if (ob != std::string::npos && cb != std::string::npos) {
                    size_t p = ob + 1;
                    while (p < cb) {
                        size_t semi = out->msl.find(';', p);
                        if (semi == std::string::npos || semi > cb) break;
                        std::string decl = out->msl.substr(p, semi - p);
                        size_t col = decl.find("[[color");
                        if (col != std::string::npos) {
                            // token đầu = type, ident cuối trước [[ = tên field
                            size_t t0 = decl.find_first_not_of(" \t\r\n", 0);
                            size_t t1 = decl.find_first_of(" \t\r\n", t0);
                            size_t n1 = col;
                            while (n1 > t1 && std::isspace((unsigned char)decl[n1 - 1])) --n1;
                            size_t n0 = n1;
                            while (n0 > t1 && IsIdentChar(decl[n0 - 1], false)) --n0;
                            bool isArray = (n1 < col && decl[n1] == '[');
                            if (!isArray && t0 < t1 && n0 > t1) {
                                std::string ty = decl.substr(t0, t1 - t0);
                                PadField pf;
                                pf.name = decl.substr(n0, n1 - n0);
                                if (padFor(ty, pf)) {
                                    pads.push_back(pf);
                                    declSpans.push_back({p + t0, t1 - t0});
                                    declTypes.push_back(pf.vec4Type);
                                }
                            }
                        }
                        p = semi + 1;
                    }
                }
            }
        }
        // Đổi type khai báo (từ cuối lên đầu để giữ offset).
        for (size_t i = declSpans.size(); i-- > 0;) {
            out->msl.replace(declSpans[i].first, declSpans[i].second, declTypes[i]);
        }
        // Bọc gán `out.<field> =` / `op=` (quét từ cuối lên đầu mỗi field).
        for (auto& pf : pads) {
            std::string needle = "out." + pf.name;
            size_t limit = std::string::npos;
            for (;;) {
                size_t q = out->msl.rfind(needle, limit);
                if (q == std::string::npos) break;
                size_t after = q + needle.size();
                if (q > 0 && IsIdentChar(out->msl[q - 1], false)) {
                    if (q == 0) break;
                    limit = q - 1; continue;
                }
                size_t r = after;
                while (r < out->msl.size() && std::isspace((unsigned char)out->msl[r])) ++r;
                if (r < out->msl.size() && out->msl[r] == '.') { if (q == 0) break; limit = q - 1; continue; }
                char op = 0;
                size_t opEnd = 0;
                if (r < out->msl.size() && out->msl[r] == '=') { opEnd = r + 1; op = '='; }
                else if (r + 1 < out->msl.size() &&
                         (out->msl[r] == '+' || out->msl[r] == '-' ||
                          out->msl[r] == '*' || out->msl[r] == '/') &&
                         out->msl[r + 1] == '=' &&
                         (r + 2 >= out->msl.size() || out->msl[r + 2] != '=')) {
                    op = out->msl[r]; opEnd = r + 2;
                } else { if (q == 0) break; limit = q - 1; continue; }
                if (opEnd < out->msl.size() && out->msl[opEnd] == '=') { if (q == 0) break; limit = q - 1; continue; }
                // Tìm ';' kết thúc (đếm ngoặc, bỏ qua comment/string/char).
                size_t e = opEnd;
                int depth = 0;
                bool found = false;
                while (e < out->msl.size()) {
                    char ch = out->msl[e];
                    if (ch == '/' && e + 1 < out->msl.size() && out->msl[e + 1] == '/') {
                        size_t nl = out->msl.find('\n', e); e = (nl == std::string::npos) ? out->msl.size() : nl;
                        continue;
                    }
                    if (ch == '/' && e + 1 < out->msl.size() && out->msl[e + 1] == '*') {
                        size_t ce = out->msl.find("*/", e + 2); e = (ce == std::string::npos) ? out->msl.size() : ce + 2;
                        continue;
                    }
                    if (ch == '"' || ch == '\'') {
                        ++e;
                        while (e < out->msl.size() && out->msl[e] != ch) {
                            if (out->msl[e] == '\\') ++e;
                            ++e;
                        }
                        ++e; continue;
                    }
                    if (ch == '(' || ch == '[' || ch == '{') ++depth;
                    else if (ch == ')' || ch == ']' || ch == '}') --depth;
                    else if (ch == ';' && depth == 0) { found = true; break; }
                    ++e;
                }
                if (!found) break;
                size_t rhs0 = opEnd;
                while (rhs0 < e && std::isspace((unsigned char)out->msl[rhs0])) ++rhs0;
                size_t rhs1 = e;
                while (rhs1 > rhs0 && std::isspace((unsigned char)out->msl[rhs1 - 1])) --rhs1;
                std::string rhs = out->msl.substr(rhs0, rhs1 - rhs0);
                std::string stmt;
                if (op == '=') {
                    stmt = needle + " = " + pf.vec4Type + "(" + rhs + ", " + pf.pad + ");";
                } else {
                    stmt = needle + " = " + pf.vec4Type + "(" + needle + "." + pf.swizzle +
                           ", " + pf.pad + ") " + std::string(1, op) + " " +
                           pf.vec4Type + "(" + rhs + ", " + pf.pad + ");";
                }
                out->msl.replace(q, e + 1 - q, stmt);
                limit = q - 1;
                if (limit == std::string::npos) break;
            }
        }
    }
    return true;
#endif
}

bool ConvertGLSLtoMSLSpirv(const std::string& glsl, uint32_t stage, GLSLConvertResult* out,
                           std::string* error,
                           const std::vector<std::pair<uint32_t, uint32_t>>* specValues) {
    // SPIRV-Cross ném exception khi SPIR-V/MSL không hợp lệ — chặn ở ranh
    // giới này, không để exception bay qua C ABI/caller.
    try {
        return ConvertImpl(glsl, stage, nullptr, nullptr, specValues, out, error);
    } catch (const std::exception& e) {
        if (out) out->ok = false;
        if (error) *error = std::string("SPIRV-Cross: ") + e.what();
        return false;
    } catch (...) {
        if (out) out->ok = false;
        if (error) *error = "SPIRV-Cross: exception không xác định";
        return false;
    }
}

bool ReemitMSLFromSpirv(const std::string& glsl, const std::vector<uint32_t>& spirv,
                        uint32_t stage, const GLSLConvertResult& finalLocs,
                        GLSLConvertResult* out, std::string* error) {
    try {
        return ConvertImpl(glsl, stage, &spirv, &finalLocs, nullptr, out, error);
    } catch (const std::exception& e) {
        if (out) out->ok = false;
        if (error) *error = std::string("SPIRV-Cross: ") + e.what();
        return false;
    } catch (...) {
        if (out) out->ok = false;
        if (error) *error = "SPIRV-Cross: exception không xác định";
        return false;
    }
}

} // namespace tglmt
