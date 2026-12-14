// gl_context_api.cpp — public C ABI cho tạo/quản lý GL context (versioned).
//
// Xem include/tglmt/gl_context_api.h. Tất cả state OpenGL nằm trong
// tglmt::Context; ở đây chỉ là lớp vỏ C ABI (không exception/STL qua biên).
#include "tglmt/gl_context_api.h"
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "tglmt/VersionGate.h"
#include <cstdio>
#include <cstring>
#include <new>
#include <string>

using tglmt::Context;
using tglmt::GlProfile;

// Bảng alias→extension sinh bởi tools/gen_ext_aliases.py
// (gl_ext_aliases_gen.cpp, từ gl.xml <extension>): tên hàm extension →
// extension liệt kê nó + con trỏ hàm wrapper.
namespace tglmt {
struct ExtAliasEntry { const char* fn; const char* ext; void* ptr; };
extern const ExtAliasEntry kExtAliasTable[];
extern const unsigned int kExtAliasCount;
bool tglmt_extension_advertised(const char* ext);
} // namespace tglmt

// Extension của một entry point có được advertise (cho context hiện tại —
// TGLMT hiện quảng cáo cùng một tập kExts cho mọi context) không?
// 1) Tra bảng sinh từ gl.xml (chính xác).
// 2) Fallback có kiểm chứng: suy tên extension từ hậu tố vendor + tên hàm
//    CamelCase→snake_case rồi đối chiếu tập đã advertise; không khớp cả hai
//    ứng viên ⇒ false (fail-closed, đúng tinh thần T0.7).
static bool ExtensionAdvertisedForFn(const char* name) {
    // (1) Bảng sinh: các entry cùng tên liên tiếp (đã sắp xếp theo fn).
    int lo = 0, hi = (int)tglmt::kExtAliasCount - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int c = std::strcmp(name, tglmt::kExtAliasTable[mid].fn);
        if (c == 0) {
            for (int i = mid; i >= 0 && std::strcmp(name, tglmt::kExtAliasTable[i].fn) == 0; --i)
                if (tglmt::tglmt_extension_advertised(tglmt::kExtAliasTable[i].ext)) return true;
            for (int i = mid + 1; i < (int)tglmt::kExtAliasCount &&
                     std::strcmp(name, tglmt::kExtAliasTable[i].fn) == 0; ++i)
                if (tglmt::tglmt_extension_advertised(tglmt::kExtAliasTable[i].ext)) return true;
            return false; // có trong bảng nhưng không ext nào được advertise
        }
        if (c < 0) hi = mid - 1; else lo = mid + 1;
    }
    // (2) Suy từ hậu tố: glFooBAR → ứng viên GL_foo / GL_BAR_foo (snake_case).
    if (std::strncmp(name, "gl", 2) != 0) return false;
    static const char* const kVendor[] = {
        "INTEL", "APPLE", "ANGLE", "SGIS", "SGIX", "MESA", "3DFX",
        "ARB", "EXT", "OES", "KHR", "AMD", "ATI", "NV", "WIN", "IBM", "ARM", "IMG"};
    const char* rest = name + 2;
    size_t restLen = std::strlen(rest);
    const char* suffix = nullptr;
    size_t suffixLen = 0;
    for (const char* s : kVendor) {
        size_t sl = std::strlen(s);
        if (restLen > sl && std::strcmp(rest + restLen - sl, s) == 0) {
            suffix = s; suffixLen = sl; break;
        }
    }
    if (!suffix) return false;
    // CamelCase → snake_case (chữ hoa đầu cụm → _x, còn lại thường).
    char snake[128];
    size_t o = 0;
    for (size_t i = 0; i + suffixLen < restLen && o + 2 < sizeof(snake); ++i) {
        char ch = rest[i];
        if (ch >= 'A' && ch <= 'Z') {
            if (i > 0) snake[o++] = '_';
            snake[o++] = (char)(ch - 'A' + 'a');
        } else {
            snake[o++] = ch;
        }
    }
    snake[o] = '\0';
    char cand[160];
    std::snprintf(cand, sizeof(cand), "GL_%s_%s", suffix, snake);
    if (tglmt::tglmt_extension_advertised(cand)) return true;
    std::snprintf(cand, sizeof(cand), "GL_%s", snake);
    return tglmt::tglmt_extension_advertised(cand);
}

extern "C" {

TGLMTContext* tglmtCreateContextAttribs(const TGLMTContextAttribs* attribs) {
    TGLMTContextAttribs a;
    if (attribs) a = *attribs;
    else { a.majorVersion = 4; a.minorVersion = 6; a.profile = TGLMT_PROFILE_AUTO;
           a.flags = 0; a.backend = nullptr; }

    const char* backend = (a.backend && a.backend[0]) ? a.backend : "null";
    Context* ctx = new (std::nothrow) Context(backend);
    if (!ctx) return nullptr;

    // Profile AUTO: Core nếu version >= 3.2, Legacy nếu < 3.2.
    int prof = a.profile;
    if (prof == TGLMT_PROFILE_AUTO) {
        prof = (a.majorVersion > 3 || (a.majorVersion == 3 && a.minorVersion >= 2))
                   ? TGLMT_PROFILE_CORE
                   : TGLMT_PROFILE_LEGACY;
    }
    GlProfile p = GlProfile::Legacy;
    switch (prof) {
        case TGLMT_PROFILE_CORE: p = GlProfile::Core; break;
        case TGLMT_PROFILE_COMPATIBILITY: p = GlProfile::Compatibility; break;
        case TGLMT_PROFILE_LEGACY:
        default: p = GlProfile::Legacy; break;
    }
    if (!ctx->SetVersionProfile(a.majorVersion, a.minorVersion, p, a.flags)) {
        delete ctx;
        return nullptr;
    }
    return reinterpret_cast<TGLMTContext*>(ctx);
}

void tglmtDestroyContext(TGLMTContext* c) {
    Context* ctx = reinterpret_cast<Context*>(c);
    if (!ctx) return;
    if (Context::CurrentPtr() == ctx) Context::MakeCurrent(nullptr);
    delete ctx;
}

void tglmtMakeCurrent(TGLMTContext* c) {
    Context::MakeCurrent(reinterpret_cast<Context*>(c));
}

TGLMTContext* tglmtGetCurrentContext(void) {
    return reinterpret_cast<TGLMTContext*>(Context::CurrentPtr());
}

int tglmtGetContextAttribs(TGLMTContext* c, TGLMTContextAttribs* out) {
    Context* ctx = reinterpret_cast<Context*>(c);
    if (!ctx || !out) return 0;
    out->majorVersion = ctx->glMajor;
    out->minorVersion = ctx->glMinor;
    out->profile = (int)ctx->glProfile;
    out->flags = ctx->glContextFlags;
    out->backend = ctx->backendName.c_str();
    return 1;
}

const char* tglmtGetVersionString(void) {
    return reinterpret_cast<const char*>(tglmt::gl::glGetString(0x1F02 /*GL_VERSION*/));
}

void* tglmtGetProcAddress(const char* name) {
    if (!name) return nullptr;
    Context* ctx = Context::CurrentPtr();
    // Tìm trong bảng export C ABI (sinh ở gl_c_exports.cpp).
    int lo = 0, hi = tglmt::kTglmtProcCount - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int c = std::strcmp(name, tglmt::kTglmtProcTable[mid].name);
        if (c == 0) {
            void* fn = tglmt::kTglmtProcTable[mid].fn;
            if (!fn) return nullptr;
            int gi = tglmt::FindVersionGateIndex(name);
            if (gi >= 0) {
                // Entry point core/compat: gate theo (version, profile) của
                // context hiện tại (GLX_ARB_get_proc_address: "NULL if not
                // supported"). Không có context ⇒ vẫn trả con trỏ (hành vi cũ
                // cho đường resolve core không cần context).
                if (ctx && !tglmt::VersionGateAllows(gi, ctx->glVersionSlot,
                                                     ctx->glProfile)) {
                    // Extension fallback (đúng GLX/WGL getProcAddress): hàm
                    // core của version cao hơn vẫn lấy được khi extension
                    // tương ứng được advertise cho context hiện tại. Thiếu
                    // nhánh này: context 3.3 của MC khiến LWJGL nhận
                    // capability glClearTexImage = 0 → Iris GlImage.setup
                    // NPE khi gọi (Solas chết lúc tạo pipeline). Biến thể
                    // EXT (glClearTexImageEXT→GL_EXT_clear_texture) có trong
                    // bảng alias sinh từ gl.xml; core name cũng tra trực tiếp.
                    if (ExtensionAdvertisedForFn(name)) return fn;
                    std::string extName = std::string(name) + "EXT";
                    if (ExtensionAdvertisedForFn(extName.c_str())) return fn;
                    return nullptr;
                }
                return fn;
            }
            // Entry point extension (không có trong bảng gate — T0.7): chỉ
            // trả con trỏ khi extension của nó ĐƯỢC ADVERTISE cho context
            // hiện tại. Không context / không suy được extension / không
            // advertise ⇒ nullptr (fail-closed: trả con trỏ cho extension
            // không có là nói dối với app).
            if (!ctx) return nullptr;
            return ExtensionAdvertisedForFn(name) ? fn : nullptr;
        }
        if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    // Không có trong bảng export C ABI: tra bảng alias sinh từ gl.xml. Chỉ
    // trả con trỏ wrapper khi extension được advertise cho context hiện tại.
    if (ctx) {
        int elo = 0, ehi = (int)tglmt::kExtAliasCount - 1;
        while (elo <= ehi) {
            int mid = (elo + ehi) / 2;
            int c = std::strcmp(name, tglmt::kExtAliasTable[mid].fn);
            if (c == 0) {
                if (!ExtensionAdvertisedForFn(name)) return nullptr;
                return tglmt::kExtAliasTable[mid].ptr;
            }
            if (c < 0) ehi = mid - 1;
            else elo = mid + 1;
        }
    }
    return nullptr;
}

}  // extern "C"
