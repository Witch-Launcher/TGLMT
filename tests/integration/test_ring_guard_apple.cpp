// test_ring_guard_apple.cpp — Guard tái dùng ring buffer (uniform/UBO/index)
// lệch 1 CB.
//
// RingAlloc ghi mốc ringUsedGen[slot] = cbCommitted HIỆN TẠI — tức trước khi
// CB chứa dữ liệu ring đó được commit (gen CB đọc thật = mốc ghi + 1).
// NextFrame reset cursor khi ringUsedGen <= cbCompleted: khi completed ==
// mốc ghi (CB đọc thật CHƯA xong) guard vẫn cho reset ⇒ upload frame sau
// ghi đè vùng ring mà CB đang bay còn đọc ⇒ uniform/UBO bị xé (ColorModulator
// của pass khác đè lên ⇒ ám màu: trắng→cyan; SpriteAnimationInfo hỏng ⇒
// sprite atlas không cập nhật đúng tick).
//
// Test xác định (không phụ thuộc tốc độ GPU): alloc ở slot S, ép
// cbCompleted == mốc đã ghi (CB đọc gen mốc+1 chưa xong), quay 16 frame,
// alloc lại cùng slot: offset phải TIẾP TỤC (64), không reset về 0.
//
// Cần MTL device thật (RingAlloc trả nullptr trên Null) → SKIP (77) ở Null.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "test_util.h"

#include <cstdio>

using namespace tglmt;
using namespace tglmt::gl;

int main() {
    Context ctx("apple");
    Context::MakeCurrent(&ctx);
    if (ctx.device->isNull()) {
        printf("test_ring_guard_apple SKIP: no MTL device\n");
        return 77;
    }
    TGLMT_CHECK(ctx.cbCommitted != nullptr && ctx.cbCompleted != nullptr,
                "counters CB đã gắn");

    // Alloc đầu ở slot hiện tại.
    auto first = ctx.RingAlloc(64, 16);
    TGLMT_CHECK(first.first != nullptr, "RingAlloc đầu cấp được buffer");
    if (!first.first) return TGLMT_RESULT;
    TGLMT_CHECK(first.second == 0, "alloc đầu ở offset 0");
    const uint64_t slot = ctx.frameSeq % Context::kRingFrames;
    const uint64_t recorded = ctx.ringUsedGen[slot];
    printf("[ring] slot=%llu recorded=%llu committed=%llu\n", (unsigned long long)slot,
           (unsigned long long)recorded,
           (unsigned long long)ctx.cbCommitted->load(std::memory_order_relaxed));
    TGLMT_CHECK(recorded == ctx.cbCommitted->load(std::memory_order_relaxed),
                "mốc ringUsedGen == cbCommitted tại lúc alloc (tiền điều kiện)");

    // Ép "CB đọc dữ liệu ring này (gen recorded+1) chưa execute xong":
    // completed dừng ở recorded.
    ctx.cbCompleted->store(recorded);

    // Quay đủ 1 vòng slot (16 frame): NextFrame xét slot S đúng 1 lần.
    for (size_t i = 0; i < Context::kRingFrames; ++i) ctx.NextFrame();
    TGLMT_CHECK(ctx.frameSeq % Context::kRingFrames == slot,
                "đã quay về đúng slot S (tiền điều kiện)");

    auto second = ctx.RingAlloc(64, 16);
    TGLMT_CHECK(second.first != nullptr, "RingAlloc lần hai cấp được buffer");
    printf("[ring] second offset=%zu (kỳ vọng 64 nếu không reset sớm)\n", second.second);
    TGLMT_CHECK(second.second == 64,
                "cursor KHÔNG reset khi CB đọc ring chưa xong (trước fix: reset về 0, ghi đè vùng đang bay)");

    // Khôi phục: cho GPU "xong" rồi quay vòng nữa ⇒ reset được phép.
    ctx.cbCompleted->store(ctx.cbCommitted->load(std::memory_order_relaxed) + 2);
    for (size_t i = 0; i < Context::kRingFrames; ++i) ctx.NextFrame();
    auto third = ctx.RingAlloc(64, 16);
    TGLMT_CHECK(third.first != nullptr && third.second == 0,
                "khi CB đã xong thật thì reset cursor về 0 (hành vi cũ giữ nguyên)");

    Context::MakeCurrent(nullptr);
    return TGLMT_RESULT;
}
