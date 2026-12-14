// gl_draw.cpp — Draw calls → MTLRenderCommandEncoder.drawPrimitives/drawIndexed.
// Spec §10.4. Metal NDC z 0..1 (convert trong shader), y-flip ở viewport.
#include "tglmt/gl46.h"
#include "tglmt/Context.h"
#include "tglmt/LegacyBeginEnd.h"
#include "tglmt/GLAppleDraw.h"
using namespace tglmt;

// Client-side vertex arrays (Compatibility Profile) — định nghĩa ở
// src/gl/gl_legacy_clientarrays.cpp (spec GL 4.2C §2.8, PDF p.58–75).
namespace tglmt { namespace gl {
bool LegacyClientArrayDrawApplies(const Context& c);
bool LegacyDrawClientArrays(Context& c, GLenum mode, GLint first, GLsizei count,
                             GLenum indexType, const void* indexData,
                             GLint baseVertex);
} }

// GL 4.6 §10.1: các primitive type hợp lệ cho mode của Draw*.
static bool IsValidPrimitiveMode(GLenum m, const Context& c) {
    switch (m) {
        case 0x0000: // POINTS
        case 0x0001: // LINES
        case 0x0002: // LINE_LOOP
        case 0x0003: // LINE_STRIP
        case 0x0004: // TRIANGLES
        case 0x0005: // TRIANGLE_STRIP
        case 0x0006: // TRIANGLE_FAN
        case 0x000A: // LINES_ADJACENCY
        case 0x000B: // LINE_STRIP_ADJACENCY
        case 0x000C: // TRIANGLES_ADJACENCY
        case 0x000D: // TRIANGLE_STRIP_ADJACENCY
        case 0x000E: // PATCHES
            return true;
        case 0x0007: // QUADS — chỉ Compatibility Profile (≥3.2) và mọi context <3.2
            return c.glProfile != GlProfile::Core || c.glMajor < 3 ||
                   (c.glMajor == 3 && c.glMinor < 2);
        default:
            return false;
    }
}
// GL 4.6 §10.4.2: type hợp lệ cho DrawElements.
static bool IsValidIndexType(GLenum t) {
    return t == 0x1401 /*UNSIGNED_BYTE*/ || t == 0x1403 /*UNSIGNED_SHORT*/ ||
           t == 0x1405 /*UNSIGNED_INT*/;
}
static metal::PrimitiveType ToPrim(GLenum m, Context& c) {
    switch (m) {
        case 0x0000: return metal::PrimitiveType::Point;
        case 0x0001: return metal::PrimitiveType::Line;
        case 0x0002: return metal::PrimitiveType::LineStrip;
        case 0x0003: return metal::PrimitiveType::LineStrip; // LINE_STRIP
        case 0x0004: return metal::PrimitiveType::Triangle;
        case 0x0005: return metal::PrimitiveType::TriangleStrip;
        case 0x0006: return metal::PrimitiveType::Fan;
        case 0x0007: return metal::PrimitiveType::Triangle; // QUADS: mở rộng ở EmitDraw
        case 0x000E: return metal::PrimitiveType::Patches;
        // Adjacency: map về topology gốc cho trace encoder. LƯU Ý: grouping
        // đỉnh kề (adjacency vertices) bị mất ở đường này — chỉ assembly
        // đúng khi có GS đọc mode gốc (EmitDraw truyền `mode` nguyên bản
        // xuống AppleDrawGL). Không có GS, draw adjacency vẽ theo topology
        // gốc với mọi đỉnh (kém đúng hơn GL thật, nhưng không sinh lỗi giả).
        case 0x000A: return metal::PrimitiveType::Line;          // LINES_ADJACENCY
        case 0x000B: return metal::PrimitiveType::LineStrip;     // LINE_STRIP_ADJACENCY
        case 0x000C: return metal::PrimitiveType::Triangle;      // TRIANGLES_ADJACENCY
        case 0x000D: return metal::PrimitiveType::TriangleStrip; // TRIANGLE_STRIP_ADJACENCY
        default: c.errors.Record(0x0500); return metal::PrimitiveType::Triangle;
    }
}
static metal::IndexType ToIndex(GLenum t, Context& c) {
    if (t == 0x1401) return metal::IndexType::UInt16; // UNSIGNED_BYTE → expand CPU lên U16
    if (t == 0x1403) return metal::IndexType::UInt16; // UNSIGNED_SHORT
    if (t == 0x1405) return metal::IndexType::UInt32; // UNSIGNED_INT
    c.errors.Record(0x0500); return metal::IndexType::UInt32;
}
static size_t IndexElemSize(GLenum t) {
    if (t == 0x1401) return 1;
    if (t == 0x1403) return 2;
    return 4;
}
// Đọc index thứ k (0-based) từ shadow EBO hoặc client pointer. Trả false nếu vượt biên.
// Hỗ trợ UBYTE (0x1401) cho vanilla (MC dùng UBYTE cho một số chunk/quad).
static bool ReadIndex(Context& c, GLuint ebo, const void* cli, GLenum type,
                      size_t byteOff, GLsizei k, uint32_t& out) {
    size_t elem = IndexElemSize(type);
    if (cli) {
        const uint8_t* p = (const uint8_t*)cli + (size_t)k * elem;
        if (elem == 1) out = *p;
        else if (elem == 2) { uint16_t v; memcpy(&v, p, 2); out = v; }
        else { uint32_t v; memcpy(&v, p, 4); out = v; }
        return true;
    }
    Context::BufferView bv = c.SyncBuffer(ebo);
    if (!bv.p) return false;
    size_t at = byteOff + (size_t)k * elem;
    if (at + elem > bv.size) return false;
    const uint8_t* p = bv.p + at;
    if (elem == 1) out = *p;
    else if (elem == 2) out = (uint32_t)(p[0] | (p[1] << 8));
    else out = (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
    return true;
}
// Mở rộng UBYTE indices thành U16 buffer tạm (Metal chỉ có U16/U32).
// Trả buffer rỗng khi type không phải UBYTE.
static std::vector<uint8_t> ExpandUByteIndices(const uint8_t* src, GLsizei count) {
    std::vector<uint8_t> out((size_t)count * 2);
    for (GLsizei i = 0; i < count; ++i) {
        out[(size_t)i * 2] = src[i];
        out[(size_t)i * 2 + 1] = 0;
    }
    return out;
}

// ARB_pipeline_statistics_query — đếm software (xem Context::PipeStats).
// Số primitive submit cho Metal tính theo mode + count, đúng cách driver desktop
// tính GL_PRIMITIVES_SUBMITTED_ARB (input primitives, TRƯỚC expansion của GS).
// Bảng theo spec §10.1 (primitive assembly): strip/fan đếm n-2 (hoặc n-1),
// adjacency n/4 & n/6, LOOP khép kín.
static uint64_t PrimCount(GLenum mode, GLsizei count) {
    switch (mode) {
        case 0x0000: return (uint64_t)count;                             // POINTS
        case 0x0001: return (uint64_t)count / 2;                         // LINES
        case 0x0002:                                                     // LINE_LOOP
            if (count < 2) return 0;
            return (count == 2) ? 1u : (uint64_t)count;                  // n>=3: n cạnh khép
        case 0x0003: return count >= 2 ? (uint64_t)count - 1 : 0;        // LINE_STRIP
        case 0x0004: return (uint64_t)count / 3;                         // TRIANGLES
        case 0x0007: return (uint64_t)count / 4;                         // QUADS
        case 0x0005:                                                     // TRIANGLE_STRIP
        case 0x0006: return count >= 3 ? (uint64_t)count - 2 : 0;        // TRIANGLE_FAN
        case 0x000A: return (uint64_t)count / 4;                         // LINES_ADJACENCY
        case 0x000B: return count >= 4 ? (uint64_t)count - 3 : 0;        // LINE_STRIP_ADJACENCY (spec: n≥4 → n−3)
        case 0x000C: return (uint64_t)count / 6;                         // TRIANGLES_ADJACENCY
        case 0x000D: return count >= 6 ? (uint64_t)(count - 4) / 2 : 0;  // TRIANGLE_STRIP_ADJACENCY (spec)
        case 0x000E: {                                                   // PATCHES: count / patchVertices
            GLint pv = Context::Current().state.PatchVertices();
            return (uint64_t)count / (uint64_t)(pv > 0 ? pv : 1);
        }
        default: return (uint64_t)count / 3;
    }
}

static bool XfbDrawModeCompatible(GLenum beginMode, GLenum drawMode) {
    switch (beginMode) {
        case 0x0000: return drawMode == 0x0000; // POINTS
        case 0x0001: // LINES
            return drawMode == 0x0001 || drawMode == 0x0002 || drawMode == 0x0003 ||
                   drawMode == 0x000A || drawMode == 0x000B;
        case 0x0004: // TRIANGLES
            return drawMode == 0x0004 || drawMode == 0x0005 || drawMode == 0x0006 ||
                   drawMode == 0x000C || drawMode == 0x000D;
        case 0x0007: // QUADS (Compatibility)
            return drawMode == 0x0007;
        default: return false;
    }
}

static void EmitDraw(GLenum mode, GLsizei count, GLenum type, const void* idx, GLsizei inst = 1,
                     GLint baseVertex = 0, GLuint baseInstance = 0, GLint first = 0) {
    Context& c = Context::Current();
    // Spec GL 2.1 §2.6.3: lệnh draw KHÔNG được phép trong glBegin/glEnd.
    if (LegacyCheckBeginEndAllowed(c, "glDrawArrays")) return;
    if (count < 0 || inst < 0) { c.errors.Record(0x0501); return; }
    // GL 4.6 §10.4: "An INVALID_ENUM error is generated if mode is not one of
    // the primitive types defined in section 10.1" và (DrawElements) "if type is
    // not UNSIGNED_BYTE, UNSIGNED_SHORT or UNSIGNED_INT".
    // Validate TRƯỚC mọi thứ (kể cả count==0) và DỪNG draw — trước đây:
    //  • mode lạ → ToPrim ghi INVALID_ENUM nhưng vẫn vẽ bằng Triangle;
    //  • type lạ → ToIndex() chỉ được gọi trong `if (enc)` nên đường Metal
    //    (đường dùng thật) KHÔNG hề sinh lỗi, draw bị bỏ âm thầm.
    if (!IsValidPrimitiveMode(mode, c)) { c.errors.Record(0x0500); return; }
    if (type != 0 && !IsValidIndexType(type)) { c.errors.Record(0x0500); return; }
    if (count == 0) return; // no-op đúng spec (không encode draw-0)
    // Spec §13.2: draw mode phải tương thích với primitive mode của
    // glBeginTransformFeedback khi XFB đang active và không pause.
    {
        GLuint xid = c.state.BoundXFB();
        auto xit = c.xfbs.find(xid);
        if (xit != c.xfbs.end() && xit->second.active && !xit->second.paused &&
            !XfbDrawModeCompatible(xit->second.primitiveMode, mode)) {
            c.errors.Record(0x0502); // GL_INVALID_OPERATION
            return;
        }
    }
    // inst == 0 hợp lệ theo spec (no-op, 0 instance) — sau khi đã validate
    // mode/type/XFB ở trên thì early-return KHÔNG lỗi, thay vì gọi xuống
    // đường encode với instanceCount=0 (không an toàn ở Metal).
    if (inst == 0) return;
    if (c.conditionalRender.active) {
        auto qit = c.queries.find(c.conditionalRender.query);
        if (qit == c.queries.end() || qit->second.active) return; // deleted/invalid: skip
        const bool noWait = c.conditionalRender.mode == 0x8E14 || c.conditionalRender.mode == 0x8E16;
        GLint ok = 0;
        if (noWait && !qit->second.ready) return;
        // BY_REGION is conservatively treated as whole-query (no scissor-region query).
        tglmt::gl::glGetQueryObjectiv(c.conditionalRender.query, 0x8866 /*QUERY_RESULT*/, &ok);
        if (!ok) return;
    }
    // ---- Compatibility Profile: CLIENT-SIDE VERTEX ARRAYS (GL 4.2C §2.8) ----
    // Khi KHÔNG có program object trong use + profile cho phép fixed-function
    // + client array (GL_VERTEX_ARRAY) đang bật ⇒ đỉnh lấy từ client array
    // (spec 4.2C p.66: DrawArrays tương đương Begin(mode); ArrayElement(i);
    // End(); p.67: DrawElements tương đương Begin(mode);
    // ArrayElement(indices[i]); End()).
    // Đường draw legacy dựng vertex buffer + index buffer (layout 6×float4)
    // rồi gọi AppleDrawGL ⇒ có lighting/fog/texenv như immediate mode.
    // Instanced draw KHÔNG đi đường này (client array không có divisor).
    if (inst == 1 && tglmt::gl::LegacyClientArrayDrawApplies(c)) {
        tglmt::gl::LegacyDrawClientArrays(c, mode, first, count, type, idx,
                                          baseVertex);
        return;
    }
    // GL_QUADS (Compatibility/pre-3.2): Metal không có quad → khai triển
    // (a,b,c,d) → (a,b,c)(a,c,d) thành index list rồi vẽ TRIANGLES.
    // Phần dư count%4 bị loại theo spec §10.4.2. Hạn chế đã biết: GS (nếu có)
    // nhận tam giác thay vì quad — GS+QUADS không tồn tại trong app thật.
    if (mode == 0x0007) {
        if (type == 0 && first < 0) { c.errors.Record(0x0501); return; }
        const GLsizei nquad = count / 4;
        if (nquad == 0) return;
        std::vector<uint32_t> quadIdx;
        quadIdx.reserve((size_t)nquad * 6);
        bool okQ = true;
        if (type == 0) {
            for (GLsizei q = 0; q < nquad; ++q) {
                const uint32_t b = (uint32_t)(first + q * 4);
                quadIdx.push_back(b);     quadIdx.push_back(b + 1); quadIdx.push_back(b + 2);
                quadIdx.push_back(b);     quadIdx.push_back(b + 2); quadIdx.push_back(b + 3);
            }
        } else {
            GLuint eboQ = 0;
            auto vaoItQ = c.vaos.find(c.state.BoundVAO());
            if (vaoItQ != c.vaos.end()) eboQ = vaoItQ->second.elementBuffer;
            if (!eboQ) eboQ = c.state.BoundBuffer(0x8893);
            const void* cliQ = eboQ ? nullptr : idx;
            const size_t byteOffQ = eboQ ? (size_t)idx : 0;
            if (!cliQ && (eboQ == 0 || c.buffers.find(eboQ) == c.buffers.end())) {
                c.errors.Record(0x0502); return;
            }
            for (GLsizei q = 0; q < nquad * 4 && okQ; q += 4) {
                uint32_t a4[4] = {0, 0, 0, 0};
                for (int k = 0; k < 4; ++k)
                    if (!ReadIndex(c, eboQ, cliQ, type, byteOffQ, (GLsizei)(q + k), a4[k])) { okQ = false; break; }
                if (!okQ) break;
                quadIdx.push_back(a4[0]); quadIdx.push_back(a4[1]); quadIdx.push_back(a4[2]);
                quadIdx.push_back(a4[0]); quadIdx.push_back(a4[2]); quadIdx.push_back(a4[3]);
            }
        }
        if (!okQ) { c.errors.Record(0x0501); return; }
        c.pipeStats.vertsSubmitted += (uint64_t)count * (uint64_t)inst;
        c.pipeStats.primsSubmitted += (uint64_t)nquad * (uint64_t)inst;
        c.pipeStats.vsInvocations += (uint64_t)count * (uint64_t)inst;
        bool isAppleQ = c.device && !c.device->isNull();
        if (!isAppleQ) {
            auto ibQ = c.device->newBufferWithBytes(quadIdx.data(),
                                                    quadIdx.size() * 4, metal::StorageMode::Shared);
            if (ibQ) {
                auto encQ = c.device->makeEncoder();
                if (encQ) encQ->drawIndexed(metal::PrimitiveType::Triangle,
                                            (uint32_t)quadIdx.size(), metal::IndexType::UInt32,
                                            ibQ.get(), 0, (uint32_t)inst);
            }
        } else {
            ++c.appleStats.traceSkipped;
        }
        AppleDrawGL(0x0004 /*TRIANGLES*/, (GLsizei)quadIdx.size(), 0x1405 /*UNSIGNED_INT*/,
                    quadIdx.data(), true, 0, 0, inst, baseVertex, baseInstance, 0);
        return;
    }
    // Software pipeline-statistics (spec §18.4.2): đếm draw hợp lệ đã submit
    // (qua gate count/inst). VS invocations = input vertices — CHƯA nhân expansion
    // của GS vì GS chưa có đường thật (P6); số này đúng tuyệt đối với mọi
    // program không có GS, tức là toàn bộ Minecraft + Sodium.
    auto prim = ToPrim(mode, c);
    c.pipeStats.vertsSubmitted += (uint64_t)count * (uint64_t)inst;
    c.pipeStats.primsSubmitted += PrimCount(mode, count);
    c.pipeStats.vsInvocations += (uint64_t)count * (uint64_t)inst;
    // Deferred full: Apple path bỏ trace-encoder thừa (1 GL → 1 Metal thay vì 2 encoders).
    // Null backend giữ trace để unit test so khớp hành vi.
    bool isApple = c.device && !c.device->isNull();
    std::shared_ptr<metal::IEncoder> enc;
    if (!isApple) enc = c.device->makeEncoder();
    else ++c.appleStats.traceSkipped;
    // type==0: glDrawArrays (non-indexed). type!=0: glDrawElements* (indexed) —
    // KỂ CẢ khi idx==nullptr vì đó là byte-offset 0 vào EBO (spec §10.4)!
    // (Bug cũ: offset 0 bị nhầm thành non-indexed → đọc lố VBO. macOS thoát nhờ
    // zero-padding, iOS đọc trúng rác → neon. Đã đối chiếu spec + ảnh thiết bị.)
    if (type == 0) {
        if (first < 0) { c.errors.Record(0x0501); return; }
        if (enc) enc->drawPrimitives(prim, (uint32_t)first, (uint32_t)count, (uint32_t)inst);
        // M5b: encode GPU thật song song với trace (thiếu điều kiện → trace-only)
        AppleDrawGL(mode, count, 0, nullptr, false, 0, 0, inst, 0, baseInstance, first);
    } else {
        // index buffer: nếu idx là offset vào ELEMENT_ARRAY_BUFFER thì dùng buffer đó,
        // ngược lại (client pointer) thì upload tạm — đúng spec §10.4
        GLuint ebo = 0;
        auto vaoIt = c.vaos.find(c.state.BoundVAO());
        if (vaoIt != c.vaos.end()) ebo = vaoIt->second.elementBuffer;
        if (!ebo) ebo = c.state.BoundBuffer(0x8893); // ELEMENT_ARRAY_BUFFER
        // Không EBO mà idx==nullptr: không có nguồn index (client pointer NULL) →
        // INVALID_OPERATION thay vì đọc bừa/đoán (đúng GL hơn drawPrimitives cũ).
        if (!idx && (ebo == 0 || c.buffers.find(ebo) == c.buffers.end())) {
            c.errors.Record(0x0502);
            return;
        }
        std::shared_ptr<metal::IBuffer> ib;
        size_t off = 0;
        auto it = c.buffers.find(ebo);
        const void* cliPtr = nullptr; // non-null khi dùng client pointer
        bool shadowUpload = false;    // true: ib là temp, offset gốc giữ trong origOff
        size_t origOff = 0;
        // UBYTE (0x1401): Metal không có → expand CPU lên U16 ngay tại đây.
        // Giữ type gốc cho ReadIndex/restart, nhưng trace/GPU dùng U16.
        GLenum effType = type;
        std::vector<uint8_t> ubExpand; // giữ sống trong suốt EmitDraw
        const void* effCliPtr = nullptr;
        if (type == 0x1401) effType = 0x1403;
        // Deferred full: Apple path không cần ib trace (AppleDrawGL tự suy từ
        // shadow/GPU + ring). Bỏ hết newBufferWithBytes ở đây → 0 alloc/draw.
        // Chỉ giữ ubExpand CPU (UBYTE→U16) vì AppleDrawGL cần U16.
        // Apple path vẫn cần off/cliPtr/effCliPtr/origOff để truyền cho AppleDrawGL.
        if (isApple) {
            auto itA = c.buffers.find(ebo);
            if (itA != c.buffers.end() && itA->second.gpu && type != 0x1401) {
                off = (size_t)idx;
            } else if (ebo && itA != c.buffers.end()) {
                size_t elem = IndexElemSize(type);
                size_t at = (size_t)idx;
                Context::BufferView bv = c.SyncBuffer(ebo); // shadow có thể rỗng (P1)
                if (!bv.p || at + (size_t)count * elem > bv.size) { c.errors.Record(0x0501); return; }
                if (type == 0x1401) {
                    ubExpand = ExpandUByteIndices(bv.p + at, count);
                    effCliPtr = ubExpand.data();
                    off = 0; shadowUpload = true; origOff = at;
                } else {
                    off = 0; shadowUpload = true; origOff = at;
                }
            } else if (ebo == 0 || itA == c.buffers.end()) {
                // client pointer path (EBO rỗng): AppleDrawGL đọc trực tiếp từ idx
                if (type == 0x1401) {
                    ubExpand = ExpandUByteIndices((const uint8_t*)idx, count);
                    cliPtr = idx; effCliPtr = ubExpand.data();
                } else {
                    cliPtr = idx;
                }
                off = 0;
            }
        } else {
            if (it != c.buffers.end() && it->second.gpu && type != 0x1401) { ib = it->second.gpu; off = (size_t)idx; }
            else if (ebo && it != c.buffers.end()) {
            // EBO có shadow nhưng chưa có gpu buffer: upload shadow vùng cần vẽ
            size_t elem = IndexElemSize(type);
            size_t at = (size_t)idx;
            Context::BufferView bv = c.SyncBuffer(ebo);
            if (!bv.p || at + (size_t)count * elem > bv.size) { c.errors.Record(0x0501); return; }
            if (type == 0x1401) {
                ubExpand = ExpandUByteIndices(bv.p + at, count);
                ib = c.device->newBufferWithBytes(ubExpand.data(), ubExpand.size(), metal::StorageMode::Shared);
                off = 0; shadowUpload = true; origOff = at;
                // cliPtr giữ null để restart đọc từ shadow gốc qua ReadIndex
            } else {
                ib = c.device->newBufferWithBytes(bv.p + at,
                                                  (size_t)count * elem, metal::StorageMode::Shared);
                off = 0;
                shadowUpload = true;
                origOff = at;
            }
        } else {
            size_t elem = IndexElemSize(type);
            if (type == 0x1401) {
                ubExpand = ExpandUByteIndices((const uint8_t*)idx, count);
                ib = c.device->newBufferWithBytes(ubExpand.data(), ubExpand.size(), metal::StorageMode::Shared);
                cliPtr = idx; effCliPtr = ubExpand.data();
                off = 0;
            } else {
                ib = c.device->newBufferWithBytes(idx, (size_t)count * elem, metal::StorageMode::Shared);
                cliPtr = idx;
                off = 0;
            }
        }
        }
        // Primitive restart (spec §10.3.5, Metal không có): tách strip/fan tại
        // restart index thành nhiều draw con — hành vi raster hệt nhau.
        // A11/vanilla: chunk strip ít dùng restart, nhưng MC block outline có thể dùng.
        bool restart = c.state.IsEnabled(0x8F9D) || c.state.IsEnabled(0x8D69);
        bool stripish = (prim == metal::PrimitiveType::LineStrip ||
                         prim == metal::PrimitiveType::TriangleStrip ||
                         prim == metal::PrimitiveType::Fan);
        uint32_t rIdx = 0xFFFFFFFFu;
        if (type == 0x1401) rIdx = 0xFFu;
        else if (type == 0x1403) rIdx = 0xFFFFu;
        if (c.state.IsEnabled(0x8F9D)) {
            uint32_t custom = rIdx;
            if (c.state.GetShadow(0x8F9E, &custom, 4)) rIdx = custom;
        }
        // UBYTE restart so sánh trên giá trị gốc 8-bit (rIdx đã là 0xFF/custom&0xFF)
        if (restart && stripish && (type == 0x1401 || type == 0x1403 || type == 0x1405)) {
            GLsizei runStart = 0;
            auto flushRun = [&](GLsizei s, GLsizei n) {
                if (n <= 0) return;
                size_t elem = IndexElemSize(effType);
                if (cliPtr) {
                    const void* runPtr = (type == 0x1401)
                        ? (const void*)((const uint8_t*)effCliPtr + (size_t)s * 2)
                        : (const void*)((const uint8_t*)cliPtr + (size_t)s * IndexElemSize(type));
                    if (enc) enc->drawIndexed(prim, (uint32_t)n, ToIndex(effType, c), ib.get(),
                                     (type == 0x1401) ? (size_t)s * 2 : (size_t)s * IndexElemSize(type),
                                     (uint32_t)inst);
                    AppleDrawGL(mode, n, effType, runPtr,
                                true, 0, 0, inst, baseVertex, baseInstance, 0);
                } else {
                    // EBO-bound: ib đã là expanded-U16 hoặc shadow-upload; offset tính theo effType
                    size_t runOff;
                    if (type == 0x1401) runOff = (size_t)s * 2; // expanded buffer từ 0
                    else runOff = off + (size_t)s * IndexElemSize(type);
                    if (enc) enc->drawIndexed(prim, (uint32_t)n, ToIndex(effType, c), ib.get(),
                                     runOff, (uint32_t)inst);
                    size_t base = (type == 0x1401) ? 0 : (shadowUpload ? origOff : off);
                    size_t gpuOff = (type == 0x1401) ? (size_t)s * 2 : base + (size_t)s * IndexElemSize(type);
                    AppleDrawGL(mode, n, effType, nullptr, true, gpuOff, ebo,
                                inst, baseVertex, baseInstance, 0);
                }
            };
            for (GLsizei k = 0; k < count; ++k) {
                uint32_t v = 0;
                size_t byteOff = cliPtr ? 0 : off;
                const void* cli = cliPtr ? cliPtr : nullptr;
                // với EBO-bound: đọc từ shadow (byteOff = offset trong buffer)
                if (!cli) {
                    if (!ReadIndex(c, ebo, nullptr, type, off, k, v)) { c.errors.Record(0x0501); return; }
                } else if (!ReadIndex(c, 0, cli, type, 0, k, v)) { c.errors.Record(0x0501); return; }
                (void)byteOff;
                if (v == rIdx) { flushRun(runStart, k - runStart); runStart = k + 1; }
            }
            flushRun(runStart, count - runStart);
        } else {
            size_t traceOff = (type == 0x1401) ? 0 : off;
            if (enc) enc->drawIndexed(prim, (uint32_t)count, ToIndex(effType, c), ib.get(), traceOff, (uint32_t)inst);
            if (type == 0x1401) {
                // UBYTE đã expand sang U16 trong ubExpand; phải dùng effCliPtr,
                // eboId=0 — nếu trả ebo gốc AppleDrawGL đọc U16 tại offset cũ
                // (Voxy cull: firstIndex 196608 → cube index 36B).
                AppleDrawGL(mode, count, effType, effCliPtr, true, 0, 0,
                            inst, baseVertex, baseInstance, 0);
            } else {
                AppleDrawGL(mode, count, effType, cliPtr ? idx : nullptr, true,
                            cliPtr ? 0 : (shadowUpload ? origOff : off),
                            cliPtr ? 0 : ebo, inst, baseVertex, baseInstance, 0);
            }
        }
    }
    if (enc) enc->endEncoding();
    // XFB: Apple capture varying thật trong AppleDrawGL; Null backend chỉ có
    // trace nên vẫn đếm số đỉnh tại đây.
    GLuint xfb = c.state.BoundXFB();
    auto xit = c.xfbs.find(xfb);
    // Apple backend capture varying thật trong AppleDrawGL (và tự tăng count
    // theo từng chunk). Null backend chỉ có trace nên vẫn đếm tại đây.
    if (c.device->isNull() && xfb && xit != c.xfbs.end() &&
        xit->second.active && !xit->second.paused)
    {
        xit->second.capturedCount += (uint32_t)count * (uint32_t)(inst > 0 ? inst : 1);
        c.pipeStats.xfbPrimsWritten += PrimCount(mode, count) * (uint64_t)inst;
    }
}

namespace tglmt::gl {
void glDrawArrays(GLenum m, GLint f, GLsizei c) { EmitDraw(m, c, 0, nullptr, 1, 0, 0, f); }
void glDrawArraysInstanced(GLenum m, GLint f, GLsizei c, GLsizei n) { EmitDraw(m, c, 0, nullptr, n, 0, 0, f); }
void glDrawArraysInstancedBaseInstance(GLenum m, GLint f, GLsizei c, GLsizei n, GLuint b) { EmitDraw(m, c, 0, nullptr, n, 0, b, f); }
void glDrawElements(GLenum m, GLsizei c, GLenum t, const void* i) { EmitDraw(m, c, t, i); }
void glDrawElementsInstanced(GLenum m, GLsizei c, GLenum t, const void* i, GLsizei n) { EmitDraw(m, c, t, i, n); }
void glDrawElementsBaseVertex(GLenum m, GLsizei c, GLenum t, const void* i, GLint b) { EmitDraw(m, c, t, i, 1, b); }
void glDrawElementsInstancedBaseVertex(GLenum m, GLsizei c, GLenum t, const void* i, GLsizei n, GLint b) { EmitDraw(m, c, t, i, n, b); }
void glDrawElementsInstancedBaseInstance(GLenum m, GLsizei c, GLenum t, const void* i, GLsizei n, GLuint b) { EmitDraw(m, c, t, i, n, 0, b); }
void glDrawElementsInstancedBaseVertexBaseInstance(GLenum m, GLsizei c, GLenum t, const void* i, GLsizei n, GLint bv, GLuint bi) { EmitDraw(m, c, t, i, n, bv, bi); }
// GL 4.6 §10.4: DrawRangeElements là "restricted form of DrawElements" —
// ràng buộc nằm ở PHÍA CALLER (mọi index phải nằm trong [start,end]); spec
// nói rõ "implementations are not required to check for this". Nên KHÔNG được
// lọc index (lọc sẽ vẽ sai hình so với GL thật).
// Lỗi bắt buộc: INVALID_VALUE nếu end < start, hoặc count < 0.
// (glDrawRangeElements chỉ còn ở EXT; glDrawRangeElementsBaseVertex là core 3.2+.)
void glDrawRangeElements(GLenum m, GLuint s, GLuint e, GLsizei c, GLenum t, const void* i) {
    Context& ctx = Context::Current();
    if (e < s || c < 0) { ctx.errors.Record(0x0501); return; }
    EmitDraw(m, c, t, i);
}
void glDrawRangeElementsBaseVertex(GLenum m, GLuint s, GLuint e, GLsizei c, GLenum t,
                                   const void* i, GLint b) {
    Context& ctx = Context::Current();
    if (e < s || c < 0) { ctx.errors.Record(0x0501); return; }
    EmitDraw(m, c, t, i, 1, b);
}
// Đọc indirect command: nếu DRAW_INDIRECT_BUFFER bound thì `ind` là byte-offset
// vào buffer đó (spec §10.4), ngược lại là host pointer. Vanilla chunk multidraw
// dùng buffer-bound; Sodium indirect-count dùng PARAMETER_BUFFER.
static bool ReadArraysCmd(const void* ind, GLuint* count, GLuint* inst, GLuint* first, GLuint* baseInst) {
    Context& c = Context::Current();
    GLuint dib = c.state.BoundBuffer(0x8F3F); // DRAW_INDIRECT_BUFFER
    struct Cmd { GLuint count, instanceCount, first, baseInstance; };
    if (dib) {
        c.SyncComputeWritesTo(dib); // indirect commands có thể do compute ghi
        Context::BufferView bv = c.SyncBuffer(dib);
        if (!bv.p) { c.errors.Record(0x0502); return false; }
        size_t at = (size_t)ind;
        if (at + sizeof(Cmd) > bv.size) { c.errors.Record(0x0501); return false; }
        Cmd k; memcpy(&k, bv.p + at, sizeof(k));
        *count = k.count; *inst = k.instanceCount; *first = k.first; *baseInst = k.baseInstance;
        return true;
    }
    const Cmd* k = (const Cmd*)ind;
    if (!k) { c.errors.Record(0x0501); return false; }
    *count = k->count; *inst = k->instanceCount; *first = k->first; *baseInst = k->baseInstance;
    return true;
}
static bool ReadElementsCmd(const void* ind, GLuint* count, GLuint* inst, GLuint* firstIdx,
                            GLint* baseVtx, GLuint* baseInst) {
    Context& c = Context::Current();
    GLuint dib = c.state.BoundBuffer(0x8F3F);
    struct Cmd { GLuint count, instanceCount, firstIndex, baseVertex, baseInstance; };
    if (dib) {
        c.SyncComputeWritesTo(dib); // Voxy cmdgen.comp ghi thẳng drawCallBuffer
        Context::BufferView bv = c.SyncBuffer(dib);
        if (!bv.p) { c.errors.Record(0x0502); return false; }
        size_t at = (size_t)ind;
        if (at + sizeof(Cmd) > bv.size) { c.errors.Record(0x0501); return false; }
        Cmd k; memcpy(&k, bv.p + at, sizeof(k));
        *count = k.count; *inst = k.instanceCount; *firstIdx = k.firstIndex;
        *baseVtx = (GLint)k.baseVertex; *baseInst = k.baseInstance;
        return true;
    }
    const Cmd* k = (const Cmd*)ind;
    if (!k) { c.errors.Record(0x0501); return false; }
    *count = k->count; *inst = k->instanceCount; *firstIdx = k->firstIndex;
    *baseVtx = (GLint)k->baseVertex; *baseInst = k->baseInstance;
    return true;
}
void glDrawArraysIndirect(GLenum m, const void* ind) {
    GLuint count = 0, inst = 1, first = 0, baseInst = 0;
    if (!ReadArraysCmd(ind, &count, &inst, &first, &baseInst)) return;
    EmitDraw(m, (GLsizei)count, 0, nullptr, (GLsizei)inst, 0, baseInst, (GLint)first);
}
void glDrawElementsIndirect(GLenum m, GLenum t, const void* ind) {
    GLuint count = 0, inst = 1, firstIdx = 0, baseInst = 0; GLint baseVtx = 0;
    if (!ReadElementsCmd(ind, &count, &inst, &firstIdx, &baseVtx, &baseInst)) return;
    { // chẩn đoán Voxy cull: instanceCount/offset lớn bất thường
        static int n = 0;
        if (n < 12) {
            ++n;
            fprintf(stderr, "[TGLMT] elsIndirect#%d mode=0x%x type=0x%x count=%u inst=%u first=%u bv=%d bi=%u\n",
                    n, m, t, count, inst, firstIdx, baseVtx, baseInst);
            fflush(stderr);
        }
    }
    // firstIndex là số index (element), phải nhân elemSize ra byte-offset (bug cũ truyền nguyên)
    size_t elem = IndexElemSize(t);
    EmitDraw(m, (GLsizei)count, t, (const void*)(firstIdx * elem),
             (GLsizei)inst, baseVtx, baseInst);
}
void glMultiDrawArrays(GLenum m, const GLint* f, const GLsizei* c, GLsizei n) {
    if (n < 0) { Context::Current().errors.Record(0x0501); return; }
    // Deferred full: N sub-draws chung 1 pendingEncoder (batching). Đếm để test chứng minh.
    for (GLsizei i = 0; i < n; ++i) { EmitDraw(m, c ? c[i] : 0, 0, nullptr, 1, 0, 0, f ? f[i] : 0); Context::Current().appleStats.multidrawBatched++; }
}
void glMultiDrawElements(GLenum m, const GLsizei* c, GLenum t, const void* const* idx, GLsizei n) {
    if (n < 0) { Context::Current().errors.Record(0x0501); return; }
    for (GLsizei i = 0; i < n; ++i) { EmitDraw(m, c ? c[i] : 0, t, idx ? idx[i] : nullptr); Context::Current().appleStats.multidrawBatched++; }
}
void glMultiDrawElementsBaseVertex(GLenum m, const GLsizei* c, GLenum t, const void* const* idx, GLsizei n, const GLint* b) {
    if (n < 0) { Context::Current().errors.Record(0x0501); return; }
    for (GLsizei i = 0; i < n; ++i) { EmitDraw(m, c ? c[i] : 0, t, idx ? idx[i] : nullptr, 1, b ? b[i] : 0); Context::Current().appleStats.multidrawBatched++; }
}
void glMultiDrawArraysIndirect(GLenum m, const void* ind, GLsizei dc, GLsizei s) {
    Context& c = Context::Current();
    if (dc < 0) { c.errors.Record(0x0501); return; }
    if (s < 0) { c.errors.Record(0x0501); return; } // stride âm (trước cast sang size_t)
    // stride 0 = tight 16 byte; stride !=0 phải >=16 (spec). Bug cũ vứt stride.
    size_t stride = (s == 0) ? 16 : (size_t)s;
    if (s != 0 && stride < 16) { c.errors.Record(0x0501); return; }
    GLuint dib = c.state.BoundBuffer(0x8F3F);
    for (GLsizei i = 0; i < dc; ++i) {
        const void* cmd;
        if (dib) cmd = (const void*)(uintptr_t)((size_t)ind + i * stride);
        else cmd = (const void*)((const uint8_t*)ind + i * stride);
        glDrawArraysIndirect(m, cmd);
    }
}
void glMultiDrawElementsIndirect(GLenum m, GLenum t, const void* ind, GLsizei dc, GLsizei s) {
    Context& c = Context::Current();
    if (dc < 0) { c.errors.Record(0x0501); return; }
    if (s < 0) { c.errors.Record(0x0501); return; } // stride âm (trước cast sang size_t)
    size_t stride = (s == 0) ? 20 : (size_t)s;
    if (s != 0 && stride < 20) { c.errors.Record(0x0501); return; }
    GLuint dib = c.state.BoundBuffer(0x8F3F);
    for (GLsizei i = 0; i < dc; ++i) {
        const void* cmd;
        if (dib) cmd = (const void*)(uintptr_t)((size_t)ind + i * stride);
        else cmd = (const void*)((const uint8_t*)ind + i * stride);
        glDrawElementsIndirect(m, t, cmd);
    }
}
void glMultiDrawArraysIndirectCount(GLenum m, const void* ind, GLintptr doff, GLsizei md, GLsizei s) {
    // ARB_indirect_parameters: drawcount đọc từ PARAMETER_BUFFER tại doff
    Context& c = Context::Current();
    if (md < 0 || doff < 0) { c.errors.Record(0x0501); return; }
    if (s < 0) { c.errors.Record(0x0501); return; } // stride âm (trước cast sang size_t)
    size_t stride = (s == 0) ? 16 : (size_t)s;
    if (s != 0 && stride < 16) { c.errors.Record(0x0501); return; }
    GLuint pb = c.state.BoundBuffer(0x80EE); // PARAMETER_BUFFER
    if (!pb) { c.errors.Record(0x0502); return; } // thiếu parameter buffer ⇒ INVALID_OPERATION (trước đây vẽ maxdrawcount lệnh)
    GLsizei dc = md;
    if (pb) c.SyncComputeWritesTo(pb); // draw count do compute/atomic ghi
    Context::BufferView pv = c.SyncBuffer(pb);
    if (pv.p && (size_t)doff + 4 <= pv.size) memcpy(&dc, pv.p + doff, 4);
    else if (pb) { c.errors.Record(0x0502); return; }
    if (dc < 0) dc = 0;
    if (dc > md) dc = md;
    GLuint dib = c.state.BoundBuffer(0x8F3F);
    for (GLsizei i = 0; i < dc; ++i) {
        const void* cmd = dib ? (const void*)(uintptr_t)(i * stride)
                              : (const void*)((const uint8_t*)ind + i * stride);
        // khi DIB bound, `ind` là offset cơ sở: cộng thêm
        if (dib && ind) cmd = (const void*)(uintptr_t)((size_t)ind + i * stride);
        glDrawArraysIndirect(m, cmd);
    }
}
void glMultiDrawElementsIndirectCount(GLenum m, GLenum t, const void* ind, GLintptr doff, GLsizei md, GLsizei s) {
    Context& c = Context::Current();
    if (md < 0 || doff < 0) { c.errors.Record(0x0501); return; }
    if (s < 0) { c.errors.Record(0x0501); return; } // stride âm (trước cast sang size_t)
    size_t stride = (s == 0) ? 20 : (size_t)s;
    if (s != 0 && stride < 20) { c.errors.Record(0x0501); return; }
    GLuint pb = c.state.BoundBuffer(0x80EE);
    if (!pb) { c.errors.Record(0x0502); return; } // thiếu parameter buffer ⇒ INVALID_OPERATION
    GLsizei dc = md;
    if (pb) c.SyncComputeWritesTo(pb); // Voxy prep/cmdgen ghi drawCountCallBuffer
    Context::BufferView pv = c.SyncBuffer(pb);
    if (pv.p && (size_t)doff + 4 <= pv.size) memcpy(&dc, pv.p + doff, 4);
    else if (pb) { c.errors.Record(0x0502); return; }
    if (dc < 0) dc = 0;
    if (dc > md) dc = md;
    GLuint dib = c.state.BoundBuffer(0x8F3F);
    {
        static int n = 0;
        if (n < 12) {
            ++n;
            fprintf(stderr, "[TGLMT] mdiCount#%d md=%d dc=%d doff=%lld stride=%zu pb=%u dib=%u ind=%p\n",
                    n, md, dc, (long long)doff, stride, pb, dib, ind);
            fflush(stderr);
        }
    }
    for (GLsizei i = 0; i < dc; ++i) {
        const void* cmd = dib ? (const void*)(uintptr_t)(i * stride)
                              : (const void*)((const uint8_t*)ind + i * stride);
        if (dib && ind) cmd = (const void*)(uintptr_t)((size_t)ind + i * stride);
        glDrawElementsIndirect(m, t, cmd);
    }
}
void glDrawTransformFeedback(GLenum m, GLuint id) {
    Context& c = Context::Current();
    auto it = c.xfbs.find(id);
    if (it == c.xfbs.end()) { c.errors.Record(0x0502); return; }
    if (it->second.active) { c.errors.Record(0x0502); return; } // spec: XFB phải không active
    // Metal không có TF native: vẽ lại đúng số đỉnh đã capture (buffer-capture emulation).
    // Tính varying thật cần M5b thực thi program — capturedCount hiện được cập nhật ở
    // glEndTransformFeedback từ số draw đã trace trong phiên active (xấp xỉ đúng thứ tự).
    EmitDraw(m, (GLsizei)it->second.capturedCount, 0, nullptr);
}
void glDrawTransformFeedbackInstanced(GLenum m, GLuint id, GLsizei n) {
    Context& c = Context::Current();
    auto it = c.xfbs.find(id);
    if (it == c.xfbs.end()) { c.errors.Record(0x0502); return; }
    if (it->second.active) { c.errors.Record(0x0502); return; }
    EmitDraw(m, (GLsizei)it->second.capturedCount, 0, nullptr, n);
}
void glDrawTransformFeedbackStream(GLenum m, GLuint id, GLuint s) {
    (void)s;
    if (s != 0) Context::Current().LogDebug(0,0,0,0,
        "glDrawTransformFeedbackStream: stream>0 dùng chung capturedCount (M5b tách stream)");
    glDrawTransformFeedback(m, id);
}
void glDrawTransformFeedbackStreamInstanced(GLenum m, GLuint id, GLuint s, GLsizei n) {
    (void)s; glDrawTransformFeedbackInstanced(m, id, n); // truyền n (trước đây bỏ rơi)
}
void glPrimitiveRestartIndex(GLuint i) { Context::Current().state.SetShadow(0x8F9E, &i, 4); }
void glPatchParameterfv(GLenum p, const GLfloat* v) {
    Context& c = Context::Current();
    if (!v) return;
    if (p == 0x8E74 /*PATCH_DEFAULT_OUTER_LEVEL*/) {
        c.state.SetShadow(p, v, 4 * sizeof(GLfloat));
        c.state.SetPatchDefaultOuter(v);
    } else if (p == 0x8E73 /*PATCH_DEFAULT_INNER_LEVEL*/) {
        c.state.SetShadow(p, v, 2 * sizeof(GLfloat)); // spec chỉ đọc 2 float
        c.state.SetPatchDefaultInner(v);
    } else {
        c.errors.Record(0x0500); // GL_INVALID_ENUM
    }
}
void glPatchParameteri(GLenum p, GLint v) {
    Context& c = Context::Current();
    if (p != 0x8E72 /*PATCH_VERTICES*/) { c.errors.Record(0x0500); return; }
    if (v <= 0 || v > 32 /*GL_MAX_PATCH_VERTICES*/) { c.errors.Record(0x0501); return; }
    c.state.SetShadow(p, &v, sizeof(v));
    c.state.SetPatchVertices(v);
}
} // namespace tglmt::gl
