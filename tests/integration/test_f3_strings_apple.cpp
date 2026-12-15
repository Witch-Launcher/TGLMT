// test_f3_strings_apple.cpp — Chuỗi F3 trên backend Metal thật:
//   GL_RENDERER = "DuyAnh662, Za_d626, Apple GPU <chip>, Metal <tầng>, iOS/macOS <ver>"
//   GL_VERSION  = "4.6 TLGMT, build <số bản dựng>"
// Tên chip/tầng/OS lấy từ MTLDevice + NSProcessInfo nên chỉ assert cấu trúc,
// không assert giá trị cụ thể theo máy. Thiếu MTL device → SKIP (77).
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"
#include "tglmt_buildinfo.h"

#include <cstdio>
#include <cstring>
#include <string>

using namespace tglmt;
using namespace tglmt::gl;

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_f3_strings_apple SKIP: no MTL device\n");
        return 77;
    }
    while (glGetError() != GL_NO_ERROR) {
    }

    const char* ren = (const char*)glGetString(0x1F01 /*GL_RENDERER*/);
    TGLMT_CHECK(ren != nullptr, "GL_RENDERER != nullptr");
    std::string r = ren ? ren : "";
    printf("[f3] renderer=%s\n", r.c_str());
    TGLMT_CHECK(r.rfind("DuyAnh662, Za_d626, ", 0) == 0,
                "renderer mở đầu \"DuyAnh662, Za_d626, \"");
    TGLMT_CHECK(r.find(", Metal ") != std::string::npos,
                "renderer chứa \", Metal <tầng>\"");
    TGLMT_CHECK(r.find(", iOS ") != std::string::npos ||
                    r.find(", macOS ") != std::string::npos,
                "renderer chứa \", iOS <ver>\" (hoặc macOS khi chạy harness Mac)");

    const char* ver = (const char*)glGetString(0x1F02 /*GL_VERSION*/);
    TGLMT_CHECK(ver != nullptr, "GL_VERSION != nullptr");
    std::string v = ver ? ver : "";
    printf("[f3] version=%s\n", v.c_str());
    TGLMT_CHECK(v.rfind("4.6 ", 0) == 0, "version bắt đầu \"4.6 \"");
    TGLMT_CHECK(v.find("TLGMT, build ") != std::string::npos,
                "version chứa \"TLGMT, build \"");
    TGLMT_CHECK(v.find(TGLMT_BUILD_STRING) != std::string::npos,
                "version chứa số bản dựng thật");

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
