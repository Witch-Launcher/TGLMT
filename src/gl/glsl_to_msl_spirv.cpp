// GLSLToMSLSpirv — đường dịch GLSL → MSL bằng glslang + SPIRV-Cross (D-013).
//
// Triết lý: KHÔNG tự parse GLSL, KHÔNG tự dịch biểu thức. glslang sinh SPIR-V
// (đúng ngữ nghĩa GLSL), SPIRV-Cross sinh MSL (đúng layout Metal). Phần duy
// nhất TGLMT làm là *chuẩn hoá ABI* để link/draw path hiện có không phải đổi:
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
        size_t open = q, close = q + 1;
        int d = 1;
        while (close < src.size() && d > 0) {
            if (src[close] == '{') ++d;
            else if (src[close] == '}') --d;
            ++close;
        }
        if (d != 0) break;
        size_t r = close;
        while (r < src.size() && std::isspace((unsigned char)src[r])) ++r;
        if (r < src.size() && IsIdentChar(src[r], true)) {
            while (r < src.size() && IsIdentChar(src[r], false)) ++r;
            while (r < src.size() && std::isspace((unsigned char)src[r])) ++r;
        }
        if (r >= src.size() || src[r] != ';') { p = close; continue; }
        std::string key = name + "|" + src.substr(open, close - open);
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
                                    // nuốt #line của include (hai bản trùng vẫn khớp).
                                    size_t s = src.rfind('\n', nb);
                                    s = (s == std::string::npos) ? 0 : s + 1;
                                    while (s < nb && std::isspace((unsigned char)src[s])) ++s;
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
    GlslEnv e;
    size_t p = 0;
    while ((p = src.find("#version", p)) != std::string::npos) {
        bool lineStart = true;
        for (size_t i = p; i > 0; --i) {
            char c = src[i - 1];
            if (c == '\n') break;
            if (!std::isspace((unsigned char)c)) { lineStart = false; break; }
        }
        if (!lineStart) { p += 8; continue; }
        size_t q = p + 8;
        while (q < src.size() && (src[q] == ' ' || src[q] == '\t')) ++q;
        int v = 0;
        while (q < src.size() && std::isdigit((unsigned char)src[q])) {
            v = v * 10 + (src[q] - '0');
            ++q;
        }
        if (v <= 0) { p += 8; continue; }
        e.version = v;
        e.hasVersion = true;
        size_t eol = src.find('\n', q);
        std::string tail = src.substr(q, eol == std::string::npos ? std::string::npos : eol - q);
        e.core = tail.find("core") != std::string::npos;
        return e;
    }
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
        for (auto mid : t.member_types) {
            SizeAlign m = LayoutOf(msl, msl.get_type(mid));
            if (!m.ok) return m;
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
        if (qe == q || s.compare(qe, suffix.size(), suffix) != 0) { p = q; continue; }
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

size_t MatchBrace(const std::string& s, size_t open) {
    int d = 0;
    for (size_t i = open; i < s.size(); ++i) {
        if (s[i] == '{') ++d;
        else if (s[i] == '}') {
            if (--d == 0) return i;
        }
    }
    return std::string::npos;
}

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

static bool ConvertImpl(const std::string& glsl, uint32_t stage,
                        const std::vector<uint32_t>* prebuiltSpirv,
                        const GLSLConvertResult* finalLocs,
                        GLSLConvertResult* out, std::string* error) {
#if !TGLMT_HAS_SPIRV_PATH
    (void)glsl;
    (void)stage;
    (void)prebuiltSpirv;
    (void)finalLocs;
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
        shader.setEnvInput(glslang::EShSourceGlsl, lang, glslang::EShClientOpenGL, defaultVersion);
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

    CompilerMSL msl(spirv);
    CompilerMSL::Options mo;
    // MSL 2.2: tối thiểu để SPIRV-Cross phát calculate_unclamped_lod cho
    // textureQueryLod (MSL 2.0 bị từ chối "only supported on MSL 2.2 and up").
    // iOS 16 trên A11 hỗ trợ MSL 3.x nên 2.2 luôn khả dụng; tính năng 2.2-only
    // khác (textureQueryLod…) nằm trong đường dịch chính từ giờ.
    mo.msl_version = CompilerMSL::Options::make_msl_version(2, 2);
    mo.argument_buffers = false;
    mo.enable_point_size_builtin = true;
    // D-014 Phase 3: TCS chạy như compute kernel. multi_patch_workgroup loại
    // stage_in và dùng spvIn/spvOut/spvIndirectParams/spvTessLevel (buffer
    // 22/28/29/26). TES dùng raw buffer input (spvIn 22, spvPatchIn 20) thay
    // cho [[stage_in]]; engine bind buffer TCS output vào đúng slot.
    if (isTessControl) mo.multi_patch_workgroup = true;
    if (isTessEval) mo.raw_buffer_tese_input = true;
    msl.set_msl_options(mo);

    ShaderResources res = msl.get_shader_resources();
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
    // nữa. SPIRV-Cross phát MSL đầy đủ cho cả ba (device T* / device
    // atomic_uint* / texture2d<..., access::RW>); reflection điền ở CUỐI hàm
    // (sau khi out->msl có text) theo hợp đồng blockSlots / atomicSlots /
    // images mà link path đã dùng.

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
    std::vector<BlockOut> blocks;
    std::set<std::string> blockParamNames;
    const std::map<std::string, SrcLoc> explicitLocs = ScanExplicitLocations(text);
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
        for (auto& r : res.stage_inputs) {
            const GLSLVar* fv = findVar(finalLocs->inputs, r.name);
            if (fv && fv->location >= 0)
                msl.set_decoration(r.id, spv::DecorationLocation, (uint32_t)fv->location);
        }
        for (auto& r : res.stage_outputs) {
            const GLSLVar* fv = findVar(finalLocs->outputs, r.name);
            if (fv && fv->location >= 0)
                msl.set_decoration(r.id, spv::DecorationLocation, (uint32_t)fv->location);
            if (!isVertex && fv && fv->index > 0)
                msl.set_decoration(r.id, spv::DecorationIndex, (uint32_t)fv->index);
        }
    } else {
        auto seedTempLocations = [&](const auto& vars) {
            for (size_t i = 0; i < vars.size(); ++i) {
                auto el = explicitLocs.find(vars[i].name);
                int loc = (el != explicitLocs.end() && el->second.location >= 0)
                              ? el->second.location
                              : kTempLocBase + (int)i;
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
        nextSlot = slot + 1;
        return slot;
    };
    for (auto& r : res.uniform_buffers) addBlock(r, false, nextBufferSlot());
    for (auto& r : res.storage_buffers) addBlock(r, true, nextBufferSlot());
    if (nextSlot > 31) {
        if (error) *error = "SPIR-V adapter: quá nhiều buffer block (>30)";
        return false;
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
        rb.count = 1;
        rb.msl_texture = (uint32_t)k;
        rb.msl_sampler = (uint32_t)k;
        msl.add_msl_resource_binding(rb);
    }
    // D-014: image/sampler tách/atomic slot tường minh — không phụ thuộc thứ tự
    // text MSL và không đụng internal buffer index của SPIRV-Cross (22..30).
    int nextTexture = (int)res.sampled_images.size();
    std::vector<Resource> imageRes(res.storage_images.begin(), res.storage_images.end());
    imageRes.insert(imageRes.end(), res.separate_images.begin(), res.separate_images.end());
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
        rb.count = 1;
        rb.msl_texture = (uint32_t)(nextTexture + (int)k);
        rb.msl_sampler = 0;
        msl.add_msl_resource_binding(rb);
    }
    int nextSampler = (int)res.sampled_images.size();
    for (size_t k = 0; k < res.separate_samplers.size(); ++k) {
        auto& r = res.separate_samplers[k];
        uint32_t binding = (uint32_t)(310000 + k);
        msl.set_decoration(r.id, spv::DecorationBinding, binding);
        spirv_cross::MSLResourceBinding rb;
        rb.stage = stageModel;
        rb.basetype = SPIRType::Sampler;
        rb.desc_set = 0;
        rb.binding = binding;
        rb.count = 1;
        rb.msl_texture = 0;
        rb.msl_sampler = (uint32_t)(nextSampler + (int)k);
        msl.add_msl_resource_binding(rb);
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
        if (isTessControl || isTessEval) {
            int slot = nextAtomicSlot;
            while (slot >= 20 && slot <= 30) ++slot;
            nextAtomicSlot = slot + 1;
            rb.msl_buffer = (uint32_t)slot;
        } else {
            // Giữ nguyên công thức cũ cho VS/FS/compute (test raw ABI 17/18).
            rb.msl_buffer = (uint32_t)(nextAtomicSlot + (int)k);
        }
        rb.msl_texture = 0;
        rb.msl_sampler = 0;
        msl.add_msl_resource_binding(rb);
    }
    if (isTessControl || isTessEval) {
        if (nextAtomicSlot > 31) {
            if (error) *error = "SPIR-V adapter: quá nhiều buffer (block+atomic >31)";
            return false;
        }
    } else if (nextAtomicSlot + (int)res.atomic_counters.size() > 31) {
        if (error) *error = "SPIR-V adapter: quá nhiều buffer (block+atomic >31)";
        return false;
    }

    std::string mslText;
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
    std::vector<Param> params = SplitParams(mslText.substr(open + 1, close - open - 1));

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
    auto bufferIndex = [](const std::string& attr) -> int {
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
    auto typeIsBlock = [&](const std::string& typeText) {
        for (auto& b : blocks)
            if (!b.name.empty() && typeText == b.name) return true;
        return false;
    };
    for (auto& p : params) {
        // D-014 Phase 3: buffer I/O nội bộ do SPIRV-Cross sinh cho tess không
        // phải uniform rời; giữ nguyên param và slot.
        if ((isTessControl || isTessEval) &&
            (p.name == "spvOut" || p.name == "spvIn" ||
             p.name == "spvPatchOut" || p.name == "spvPatchIn" ||
             p.name == "spvTessLevel" || p.name == "spvIndirectParams")) {
            kept.push_back(p.text);
            continue;
        }
        bool isUniform = false;
        int bi = bufferIndex(p.attr);
        if (bi >= 0) {
            // Chỉ block (theo tên tham số / tên struct) được giữ; mọi arg
            // buffer khác là uniform rời (SSBO/image đã bị từ chối ở trên).
            // KHÔNG dùng buffer index: uniform rời do SPIRV-Cross cấp index
            // động, có thể trùng dải slot 17+.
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
        if (varType->basetype == SPIRType::Boolean && varType->vecsize == 1) m.isBool = true;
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
    mslText.replace(open + 1, close - open - 1, newSig);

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
    for (auto& m : members) {
        std::string to = "tglmt_u." + m.name;
        if (m.isBool) to = "(tglmt_u." + m.name + " != 0)";
        ReplaceIdent(mslText, bodyOpen + 1, bodyClose, m.name, to);
    }

    // ---- location: explicit từ source, còn lại 900+ ----
    auto locOf = [&](const std::string& name, int ordinal) -> SrcLoc {
        auto it = explicitLocs.find(name);
        if (it != explicitLocs.end() && it->second.location >= 0) return it->second;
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
                size_t q = out->msl.find("[[user(locn" + std::to_string(v.location));
                if (q == std::string::npos) continue;
                size_t e = out->msl.find("]]", q);
                if (e == std::string::npos) continue;
                std::string grp = out->msl.substr(q, e + 2 - q);
                if (grp.find("flat") != std::string::npos) continue;
                out->msl.insert(e + 2, " [[flat]]");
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

    // ---- GL clip z [-1,1] → Metal [0,1] ----
    // Converter cũ hạ z cuối VS bằng z*0.5 + w*0.5; thiếu bước này thì z âm bị
    // clip mất / z dương lệch depth test (test depth-copy fail) — Metal NDC z
    // là [0,1], GL là [-1,1]. gl_Position chỉ được ghi trong entry (stage-out
    // không truyền vào helper) nên chèn trước MỌI `return out;` của VS là đủ.
    if (isVertex) {
        size_t ep = out->msl.find(" TGLMT_vs(");
        size_t bo = (ep == std::string::npos) ? std::string::npos : out->msl.find('{', ep);
        size_t bc = (bo == std::string::npos) ? std::string::npos
                                              : MatchBrace(out->msl, bo);
        if (bo != std::string::npos && bc != std::string::npos &&
            out->msl.find("out.gl_Position", bo) < bc) {
            const std::string ret = "return out;";
            std::vector<size_t> hits;
            size_t p = bo + 1;
            while ((p = out->msl.find(ret, p)) != std::string::npos && p < bc) {
                hits.push_back(p);
                p += ret.size();
            }
            const std::string conv =
                "out.gl_Position.z = out.gl_Position.z * 0.5 + out.gl_Position.w * 0.5;\n    ";
            for (size_t i = hits.size(); i-- > 0;) out->msl.insert(hits[i], conv);
        }
    }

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
        // Metal ABI cũ chỉ đặt 1 clip distance; >1 thì fallback.
        size_t p = out->msl.find("gl_ClipDistance[");
        if (p != std::string::npos) {
            p += strlen("gl_ClipDistance[");
            int n = 0;
            while (p < out->msl.size() && std::isdigit((unsigned char)out->msl[p])) {
                n = n * 10 + (out->msl[p] - '0');
                ++p;
            }
            if (n > 1) {
                out->ok = false;
                if (error) *error = "SPIR-V adapter: gl_ClipDistance > 1";
                return false;
            }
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
    for (size_t k = 0; k < res.sampled_images.size(); ++k) {
        auto& r = res.sampled_images[k];
        const SPIRType& t = msl.get_type(r.base_type_id);
        // P3 (converter cũ): sampler1D → texture2d approx (storage w×1, y=0.5).
        // SPIRV-Cross mặc định phát texture1d khi msl_options.texture_1d
        // // không bật thì cũng emit texture2d — giữ chữ ký là texture2d.
        GLSLVar s;
        s.name = r.name;
        s.isSampler = true;
        s.samplerSlot = (int)k;
        s.mslTextureSlot = (int)k;
        s.mslSamplerSlot = (int)k;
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
            SizeAlign sa = LayoutOf(msl, mt);
            if (sa.ok) {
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
    int imageOrdinal = 0;
    for (auto& r : imageRes) {
        GLSLVar im;
        im.name = r.name;
        im.isImage = true;
        im.mslTextureSlot = nextTexture + imageOrdinal++;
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
    int atomicOrdinal = 0;
    for (auto& r : res.atomic_counters) {
        auto ael = explicitLocs.find(r.name);
        int binding = (ael != explicitLocs.end() && ael->second.binding >= 0)
                          ? ael->second.binding
                          : 0; // GL default atomic counter binding = 0
        int offset = 0;
        {
            size_t p = text.find(r.name);
            if (p != std::string::npos) {
                size_t lp = text.rfind("layout", p);
                if (lp != std::string::npos) {
                    size_t le = text.find(')', lp);
                    if (le != std::string::npos && le < p) {
                        std::string lb = text.substr(lp, le - lp);
                        size_t op = lb.find("offset");
                        if (op != std::string::npos) {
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
                    }
                }
            }
        }
        GLSLVar ac;
        ac.name = r.name;
        ac.isAtomicCounter = true;
        ac.atomicBinding = binding;
        ac.atomicOffset = offset;
        ac.mslBufferSlot = nextAtomicSlot + atomicOrdinal++;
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
            const std::string bad = "(thread atomic_uint*)&" + ac.name;
            size_t q = 0;
            while ((q = out->msl.find(bad, q)) != std::string::npos) {
                out->msl.replace(q, bad.size(), "(&" + ac.name + ")");
                q += ac.name.size() + 3;
            }
            out->atomicSlots.push_back(
                {ac.name, ac.atomicBinding, ac.atomicOffset, ac.mslBufferSlot});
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
    return true;
#endif
}

bool ConvertGLSLtoMSLSpirv(const std::string& glsl, uint32_t stage, GLSLConvertResult* out,
                           std::string* error) {
    return ConvertImpl(glsl, stage, nullptr, nullptr, out, error);
}

bool ReemitMSLFromSpirv(const std::string& glsl, const std::vector<uint32_t>& spirv,
                        uint32_t stage, const GLSLConvertResult& finalLocs,
                        GLSLConvertResult* out, std::string* error) {
    return ConvertImpl(glsl, stage, &spirv, &finalLocs, out, error);
}

} // namespace tglmt
