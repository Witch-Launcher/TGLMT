// test_pipeline_key_depthfmt.cpp — PipelineKey phải chứa depthFmt.
//
// PipelineOpts.depthFmt được truyền xuống bridge (chọn MTL depth attachment
// format trong PSO descriptor) nhưng KHÔNG nằm trong Context::PipelineKey:
// hai draw cùng program/format/stencil-bool nhưng khác depth format thật
// (Depth32Float vs Depth24Stencil8) sẽ hit nhầm PSO cũ. Hôm nay bất biến
// "depthFmt suy ra duy nhất từ (depth, stencil)" cứu nó (chỉ có 2 depth
// format tồn tại), nhưng thêm format thứ ba là tái dùng nhầm PSO im lặng.
// Test khoá bất biến: key khác depthFmt ⇒ !=; giống ⇒ ==.
//
// Không cần GPU (thuần struct). Trước fix: file không biên dịch được vì
// PipelineKey chưa có field depthFmt.
#include "tglmt/Context.h"
#include "test_util.h"

using namespace tglmt;

int main() {
    Context::PipelineKey a;
    Context::PipelineKey b;
    a.depth = true;
    b.depth = true;
    a.depthFmt = metal::PixelFormat::Depth32Float;
    b.depthFmt = metal::PixelFormat::Depth32Float;
    TGLMT_CHECK(a == b, "cùng depthFmt ⇒ key bằng nhau");

    b.depthFmt = metal::PixelFormat::Depth24Stencil8;
    TGLMT_CHECK(!(a == b), "khác depthFmt ⇒ key khác (trước fix: vẫn ==, hit nhầm PSO)");

    b.depthFmt = metal::PixelFormat::Invalid;
    TGLMT_CHECK(!(a == b), "depthFmt Invalid khác Depth32Float ⇒ key khác");

    return TGLMT_RESULT;
}
