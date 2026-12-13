# DECISIONS — TGLMT

Quyết định kiến trúc đã **chốt**. Không mở lại trừ khi có bằng chứng kỹ thuật
mới (kèm đo đạc). Mỗi quyết định ghi: ngày, nội dung, lý do, bằng chứng.

---

## A1–A10 — Chiến lược tổng thể (chủ sở hữu chốt 2026-11-11)

| # | Quyết định | Bằng chứng / ghi chú |
|---|---|---|
| A1 | **Dịch thẳng OpenGL 1.0–4.6 → Metal trong MỘT tầng.** Không dùng Mesa, Zink, MoltenVK, ANGLE, hay state tracker của bên thứ ba. **ĐÃ ĐẢO NGƯỢC PHẦN SHADER 2026-11-20 (xem D-013):** đường biên dịch shader được dùng **glslang + SPIRV-Cross** (GLSL→SPIR-V→MSL). Phần còn lại (OpenGL API → Metal, state, fixed-function) vẫn tự viết. | TGLMT tự viết OpenGL→Metal. Shader: D-013. Nguồn gốc: `other/prompt.md` §1.2 (LỊCH SỬ SỬA 2026-11-11), sửa 2026-11-20. |
| A2 | **Không có lớp trung gian bên ngoài.** IR/ABI nội bộ của TGLMT được phép (chi tiết hiện thực), nhưng không được chèn một OpenGL-implementation khác vào đường chạy. | `other/prompt.md` §1.2, §7 Layer 5. |
| A3 | **GLU: CÓ** trong phạm vi. **GLUT: KHÔNG** — GLUT là thư viện tiện ích, không phải OpenGL API. | `other/prompt.md` §1.2, §7 Layer 7.1. |
| A4 | **Đóng gói CẢ `.dylib` LẪN `.xcframework`.** Không phân phối qua App Store. | `other/prompt.md` §1.2, §15.2. |
| A5 | **Phạm vi chỉ là OpenGL Desktop.** OpenGL ES / ESSL không thuộc phạm vi, không phải phương án thay thế. | `other/prompt.md` §1.2, §3. |
| A6 | **Geometry shader BẮT BUỘC phải emulation.** Không được kết luận `HARDWARE_LIMITED` cho GS chỉ vì Metal không có GS stage. | `other/prompt.md` §1.2, §8.3, §11.2. Thiết kế emulation: `docs/LEGACY_TO_METAL_MAPPING.md` / `docs/METAL_FEATURE_MAPPING.md` (H19). |
| A7 | **Port Metal layer sang metal-cpp nếu hiệu năng tương đương hoặc tốt hơn — phải đo được.** | Chưa đo ⇒ chưa chốt. Hiện dùng Objective-C++ (`src/metal/AppleMetalBridge.mm`, ARC). |
| A8 | **Shader compile: runtime MSL vs precompile+cache — chọn theo số đo benchmark.** | Chưa đo ⇒ chưa chốt. Hiện: runtime compile (`src/gl/glsl_to_msl.cpp`). |
| A9 | **Reference cho differential testing: Minecraft, game OpenGL thật, và test do AI tự viết theo spec.** Không cần Mesa. | `other/prompt.md` §9.5. |
| A10 | **Chỉ những gì thực sự là OpenGL mới vào phạm vi (kể cả GLU).** | `other/prompt.md` §1.2. |

---

## D-001 — Registry Khronos là nguồn chân lý duy nhất cho API/enum/state-token

**Ngày:** 2026-11-11. **Trạng thái:** chốt.

Toàn bộ prototype, enum, và ranh giới (version, profile) của entry point được
sinh tự động từ `docs/khronos/gl.xml` (vendored Khronos OpenGL-Registry), theo
semantics chính thức của `xml/reg.py` PASS 1: `<require>`/`<remove>` có hoặc
không thuộc `profile="core"`, xử lý theo thứ tự version tăng dần, last-write-wins.

**Lý do:** trước đây dự án mang ba bản sao độc lập của cùng một phép tính, mỗi
bản có một lỗi riêng ⇒ con số "698 hàm core" thực chất là *core ∪
compatibility-only*. Số đúng cho GL 4.6 **Core Profile** là **657**; số cho
**Compatibility Profile** là **1048**.

**Bằng chứng:**
- `tools/gl46_catalog.py` (đơn vị suy luận dùng chung) — mô tả lỗi B1/B2.
- `tools/gen_version_inventory.py` — sinh `data/version_inventory.json`,
  tự kiểm tra 657 / 42 / 1048.
- `tools/gen_version_gate.py` — sinh `src/gl/gl_version_gate_gen.cpp`
  (1048 entry, mỗi entry một mask 38 bit = 19 version × 2 profile).
- `docs/OPENGL_VERSION_MATRIX.md`, `docs/OPENGL_PROFILE_MATRIX.md`.

---

## D-002 — Context có version + profile; entry point được gate theo (version, profile)

**Ngày:** 2026-11-11. **Trạng thái:** chốt (đã implement + test).

Một GL context của TGLMT mang `(major, minor, profile, flags)`. Profile:
`Legacy` (GL 1.0–3.1, registry chưa có khái niệm profile), `Core` (≥ 3.2),
`Compatibility` (≥ 3.2).

Mọi entry point của C ABI đi qua **version-gate**: nếu entry point không tồn
tại trong (version, profile) của context hiện tại ⇒ **GL_INVALID_OPERATION**
(GL 4.6 Core spec §2.3) và lời gọi **không được thực thi**.

**Quy tắc tạo context** (GL 4.6 Core spec App. E, App. K §K.3.3.66, §22.2):
- version ∈ 1.0 … 4.6;
- Core/Compatibility chỉ hợp lệ từ 3.2; `Legacy` chỉ hợp lệ dưới 3.2 ⇒ yêu cầu
  mâu thuẫn bị **từ chối** (trả `NULL`), không tự ý ép về profile khác;
- Compatibility + FORWARD_COMPATIBLE ⇒ mâu thuẫn ⇒ từ chối;
- NO_ERROR chỉ hợp lệ kèm DEBUG.

**Bằng chứng:**
- `include/tglmt/VersionGate.h`, `src/core/VersionGate.cpp` (runtime check).
- `src/gl/gl_version_gate_gen.cpp` (bảng sinh tự động).
- `include/tglmt/gl_context_api.h`, `src/gl/gl_context_api.cpp` (public C ABI).
- Test: `tests/unit/test_context_version.cpp` → PASS (187/187 ctest xanh).

---

## D-003 — Version-gate đặt ở lớp C ABI, không ở lớp C++ nội bộ

**Ngày:** 2026-11-11. **Trạng thái:** chốt.

`include/tglmt/gl_c_api.h` là **API công khai** của thư viện (1049 prototype
`extern "C"`). Lớp `tglmt::gl::` (C++) là lớp nội bộ, không gate.

**Lý do:** app dùng `dlopen`/`dlsym` và link trực tiếp vào symbol `glXxx`
phẳng; gate ở đó mới bao phủ đúng bề mặt API công khai. Đặt gate trong 1049
hàm C++ nội bộ sẽ là thay đổi lớn, rủi ro cao, và không cần thiết.

**Hệ quả bắt buộc:** test kiểm tra version-gate **phải** gọi qua
`gl_c_api.h`, không gọi `tglmt::gl::`.

---

## D-004 — Fixed-function state tách riêng khỏi StateTracker

**Ngày:** 2026-11-11. **Trạng thái:** chốt.

State fixed-function (matrix stack, current vertex attributes, immediate mode)
nằm trong `Context::legacy` (`include/tglmt/LegacyState.h`), **không** nhét vào
`StateTracker`.

**Lý do:** `StateTracker` là state của đường modern programmable pipeline đang
chạy production (Minecraft). Thêm state legacy vào đó làm rủi ro hồi quy và
làm pipeline-key cache phải mang theo state không liên quan. Tách riêng cho
phép đường modern không bị ảnh hưởng khi triển khai legacy.

---

## D-005 — Bảng enum tách `gl46_types.h` (core) và `gl_legacy_types.h` (compat-only)

**Ngày:** 2026-11-11. **Trạng thái:** chốt.

`include/tglmt/gl46_types.h` = enum của GL 4.6 **Core Profile** (1376).
`include/tglmt/gl_legacy_types.h` = enum chỉ có ở Compatibility Profile (428
enum, ví dụ `GL_QUADS`, `GL_ACCUM`, `GL_COMPILE`, `GL_LIGHT0`, `GL_MODULATE`).

**Lý do:** giữ nghĩa gốc của `gl46.h` ("Core 4.6"), đồng thời cho phép
implement legacy mà không làm mờ ranh giới core/compat — vốn là điều bị cấm
trong đặc tả.

**Bằng chứng:** `tools/gen_gl_headers.py` (sinh cả hai), `src/gl/gl_get.cpp`
(`CompatOnlyPname` → `GL_INVALID_ENUM` ở Core Profile).

---

## D-006 — Enum và state phải lấy TỪ HEADER SINH TỰ ĐỘNG, không viết tay

**Ngày:** 2026-11-12. **Trạng thái:** chốt.

Mọi hằng số enum dùng trong code phải lấy từ `include/tglmt/gl46_types.h`
(core) hoặc `include/tglmt/gl_legacy_types.h` (compat-only) — hai header này
do `tools/gen_gl_headers.py` sinh từ `docs/khronos/gl.xml`.

**Lý do:** session 2026-11-12 phát hiện **8 enum sai** trong code fixed-function
mới viết vì đặt số bằng tay:

| Enum | Sai | Đúng (registry) |
|---|---|---|
| `GL_SMOOTH` | 0x8DDA | 0x1D01 |
| `GL_FLAT` | 0x8DDB | 0x1D00 |
| `GL_REPLACE` | 0x8001 | 0x1E01 |
| `GL_SUBTRACT` | 0x800A | 0x84E7 |
| `GL_DOT3_RGB` | 0x8570 | 0x86AE (`0x8570` là `GL_COMBINE`) |
| `GL_EYE_LINEAR` / `GL_OBJECT_LINEAR` | đảo | 0x2400 / 0x2401 |
| `GL_CONSTANT/LINEAR/QUADRATIC_ATTENUATION` | 0x0B47-49 | 0x1207-1209 |
| `GL_COLOR_INDEXES` | 0x8D56 | 0x1603 |

Hậu quả thực tế: `glShadeModel(GL_FLAT)` trả `GL_INVALID_ENUM`;
`glTexEnvi(..., GL_REPLACE)` bị từ chối; attenuation query trả sai giá trị.

**Bằng chứng:** registry `docs/khronos/gl.xml` (giá trị ở cột `value` của
thẻ `<enum>`), đối chiếu bằng script trong `tools/`.

**Hệ quả bắt buộc:** mọi PR mới thêm entry point fixed-function phải dùng
macro từ header; reviewer phải reject code có số hex viết tay cho enum GL.

---

## D-007 — Bảng "state chỉ có ở Compatibility Profile" phải SINH TỰ ĐỘNG, có xử lý ALIAS

**Ngày:** 2026-11-12. **Trạng thái:** chốt.

`tools/gen_compat_tables.py` sinh `src/gl/gl_compat_tables_gen.cpp`:
- **enable cap** compat-only (48) ⇒ ở Core Profile `glEnable`/`glDisable`/
  `glIsEnabled` sinh `GL_INVALID_ENUM` (GL 4.6 Core §17.1 + App. E.2.2).
- **pname** compat-only (189) ⇒ `glGetIntegerv`/`glGetFloatv` sinh
  `GL_INVALID_ENUM` ở Core (GL 4.6 Core §22.1 + App. E.2.2).

**Bằng chứng:** nguồn là `docs/khronos/gl.xml` + bộ phân tích version/profile
dùng chung với `tools/gen_version_inventory.py` (semantics reg.py PASS 1) — không
có bảng viết tay nào ở đây.

**ALIAS — bắt buộc xử lý:** registry dùng CÙNG giá trị enum cho cap core và
cap compat-only:

| Giá trị | Tên compat-only | Tên core |
|---|---|---|
| 0x3000–0x3005 | `GL_CLIP_PLANE0..5` | `GL_CLIP_DISTANCE0..5` |
| 0x0D32 | `GL_MAX_CLIP_PLANES` | `GL_MAX_CLIP_DISTANCES` |

⇒ **mọi giá trị có alias core phải bị LOẠI khỏi bảng reject.** Nếu không,
`glEnable(GL_CLIP_DISTANCE0)` ở Core Profile sẽ trả `GL_INVALID_ENUM` ⇒ hỏng
app dùng shader thật (test `test_device_suite_apple` đã bắt được lỗi này khi
bảng viết tay đầu tiên được thêm).

**Quy ước khớp tên lệnh:** khi so khớp entry point với danh sách cấm/được
phép phải so **TÊN LỆNH** (base + hậu tố kiểu), KHÔNG so tiền tố — nếu so
tiền tố thì `glColorMaterial` sẽ khớp base `glColor` (lệnh được phép) và bị
bỏ qua. Xem `NameIs`/`IsTypeSuffix` trong `src/gl/gl_legacy_beginend.cpp`.

## D-008 — Geometry shader: EMULATE bằng MSL compute kernel, không kết luận HARDWARE_LIMITED

**Ngày:** 2026-11-15. **Trạng thái:** chốt.

**Bối cảnh.** Metal **không có** geometry shader stage. A6 trong `AGENTS.md`
quy định: *"Geometry shader BẮT BUỘC phải emulation. Không được kết luận
HARDWARE_LIMITED cho GS chỉ vì Metal không có GS stage."*

**Trạng thái trước:** GS **link OK** nhưng draw im lặng không vẽ
(`src/gl/gl_apple_draw.cpp` từ chối) ⇒ vi phạm chính sách "fail rõ tại link
thay vì link OK nhưng vẽ sai/câm" (xem phần tessellation cùng file).

**Quyết định.** Dịch GS thành **MSL compute kernel** + draw buffer mở rộng:
- `gl_in[]` ← capture buffer (dùng chung đường tess capture);
- `EmitVertex()` → ghi vertex hiện tại vào buffer mở rộng (bộ đếm atomic);
- `EndPrimitive()` → ghi index + ranh giới primitive (có cả EndPrimitive
  **ngầm** cuối shader theo GLSL 3.20 §8.10);
- vertex shader **passthrough** đọc buffer mở rộng → FS.

**Ranh giới:** phần chưa hỗ trợ (`gl_Layer`/layered rendering, XFB + GS,
`invocations > 1`, input adjacency, `gl_ClipDistance`, …) **phải fail RÕ TẠI
LINK** với log nói rõ — **không** bao giờ link-OK-rồi-vẽ-câm.

**Bằng chứng:** `src/gl/gl_geometry_emulation.cpp`, `src/gl/gl_program.cpp`
(link), `src/gl/gl_apple_draw.cpp` (draw), `docs/GEOMETRY_SHADER_EMULATION.md`,
`tests/unit/test_geometry_emulation.cpp` (có **ca pixel thật**).

**Nhãn môi trường:** `REFERENCE_ONLY` (Null backend) — **chưa** phải `A11_DEVICE`.

---

## D-009 — Tối ưu dịch shader: MSL phải BYTE-IDENTICAL, và cổng đối chiếu bắt buộc

**Ngày:** 2026-11-15. **Trạng thái:** chốt.

**Bối cảnh.** Người dùng yêu cầu *"tối ưu tốc độ dịch shader sao cho giữ nguyên
behavior OpenGL Desktop đã thiết kế sau khi compile"*.

**Quyết định.**
1. **Mọi tối ưu phải giữ MSL byte-identical.** Không "gần đúng", không "cùng
   nghĩa" — cùng **byte**. Lý do: MSL là hợp đồng với app (layout attribute,
   vị trí `user(locnN)`, thứ tự phát biểu, tên helper) và với linker Metal.
2. **Cổng đối chiếu bắt buộc, hai tầng:**
   - `bench_translate --dump <dir>` ⇒ `diff -rq` trên corpus 86 shader;
   - `ctest -j8` toàn bộ (đặc biệt `tests/unit/test_pack_regressions.cpp`).
   Không tầng nào thay được tầng nào: corpus Minecraft **không** phủ hết —
   lỗi "nhân bản text" trong `RewriteIdents` chỉ bị cổng (1) bắt, còn guard
   sai trên `PromoteBoolVecMix` chỉ bị `test_pack_regressions` bắt.
3. **Chỉ tối ưu khi đo được.** Mỗi tối ưu phải kèm số đo trước/sau; hướng đã
   thử mà **chậm hơn** (`unordered_set` trong `RenameLocalShadowUniforms`) thì
   **hoàn tác**, không giữ.

**Bằng chứng:** `docs/SHADER_TRANSLATION_PERFORMANCE.md`,
`reports/SHADER_TRANSLATION_BENCHMARK.md`, `benchmarks/baseline/translate.json`
vs `benchmarks/optimized/translate.json` (−15,8 %).

---

## D-010 — Agent không tạo build dir riêng (chỉ dùng syntax-check)

**Ngày:** 2026-11-15. **Trạng thái:** chốt.

**Bối cảnh.** Mỗi agent tạo một build dir riêng (~2 GB) ⇒ **đầy phân vùng**,
task bị dừng giữa chừng. Đã dọn phân vùng chính 4,1 GB → 9,1 GB trống.

**Quyết định.** Agent **không** tạo build dir. Thay vào đó:
`tools/agent_syntax_check.sh <file.cpp>` (compile `-fsyntax-only` với đúng cờ
của dự án) để tự bắt lỗi cú pháp ngay trong file mình viết; **build + ctest
chạy tập trung** ở main agent. Benchmark dùng chung `build-bench` (Release)
đã cấu hình sẵn — **không** tạo thêm.

**Bằng chứng:** `tools/agent_syntax_check.sh` (script trong repo),
`docs/SHADER_TRANSLATION_PERFORMANCE.md` §1 (ghi chú đĩa).


## D-011 — Kiến trúc "built-in pass tự đăng ký" cho GLSL (và mọi converter viết lại text)

**Ngày:** 2026-11-16. **Trạng thái:** chốt.

**Bối cảnh.** `src/gl/glsl_to_msl.cpp` là file đơn ~13k dòng. Nhiều nhóm built-in
GLSL (§7 built-in variables, §8 built-in functions) cần được implement song song.
Sửa chung một file ⇒ xung đột (và 12 tool tạo ~13 build dir làm đầy đĩa — xem D-010).

**Quyết định.**
1. Mỗi nhóm built-in nằm ở **file riêng** `src/gl/glsl_builtins_<group>.cpp`,
   **tự đăng ký** qua static initializer (`RegisterGLSLBuiltinPass` / `RegisterGLSLSourcePass`).
   Registry (`src/gl/glsl_builtins_registry.cpp`) sort theo id ⇒ thứ tự chạy ỔN ĐỊNH.
2. `glsl_to_msl.cpp` có **một điểm gắn duy nhất** cho body rewrite (đoạn "PASS DỊCH
   BUILT-IN GLSL", sau §"ConvertGLSLtoMSL") và một điểm cho source-level pass
   (`src = RunGLSLSourcePasses(...)`).
3. Pass có thể **thêm** biến input/output/uniform vào `ctx` (`inputs`/`outputs`/
   `uniforms` + `nextTempLocation`); converter tự sinh lại layout (uniformBufferSize)
   sau khi pass chạy.
4. Tín hiệu của pass: sửa `*ctx.body` / `*ctx.helpers` / `*ctx.mslExtra`.

**Cấm:** không rewrite text của nhóm khác; không đoán mò — phải chứng minh được
bằng biên dịch Metal thật (cổng `tests/shaders/test_glsl_coverage.cpp`).
- PASS = converter ok **và** MSL **biên dịch được** bằng `xcrun -sdk macosx metal -c` —
  convert "không lỗi" mà MSL không biên dịch được = hỏng âm thầm (bug thật phát hiện
  nhờ cổng này).
- Cổng này là **bộ lọc** về Metal `xcrun -sdk macosx metal -c`; mọi case GLSL phải giữ
  được.

**Bằng chứng:** `include/tglmt/GLSLBuiltins.h`, `include/tglmt/GLSLTextUtil.h`,
`src/gl/glsl_builtins_registry.cpp`, `tests/shaders/glsl_coverage_cases.h`,
`tests/shaders/test_glsl_coverage.cpp`, `docs/GLSL_VERSION_MATRIX.md` (pending update).

---

## D-012 — CMakeLists: test phải link OBJECT library, không phải archive tĩnh

**Ngày:** 2026-11-16. **Trạng thái:** chốt.

**Bối cảnh.** Test link `tglmt` (archive tĩnh) + lld ⇒ các object chỉ chứa
static-init registration của builtin pass (`src/gl/glsl_builtins_*.cpp`) bị lld
LOẠI (không symbol nào được tham chiếu) ⇒ mọi pass là NO-OP trong binary test ⇒
test đỏ oan / xanh giả.

**Quyết định.** Test link `tglmt_objs` (OBJECT library) + `-framework Metal
Foundation QuartzCore`. Runtime shared library không bị ảnh hưởng.

**Bằng chứng:** CMakeLists.txt thay đổi; test `test_glsl_coverage` chuyển từ
"đỏ oan" sang PASS thật sau sửa.

---

## D-013 — ĐẢO NGƯỢC A1 (phần shader): dùng glslang + SPIRV-Cross để dịch GLSL

**Ngày:** 2026-11-20. **Trạng thái:** chốt (chủ sở hữu xác nhận đảo ngược A1).

**Bối cảnh.** Translator GLSL→MSL tự viết (`src/gl/glsl_to_msl.cpp`, ~13 000
dòng) là một bộ **string-rewrite char-by-char** (~30 hàm `Rewrite*`/`Expand*`),
không có AST. Với shader đơn giản (aquarium, corpus vanilla) nó qua; nhưng với
shaderpacks **Iris thật** (macro lồng nhiều tầng, struct varying mảng, overload,
`#if`, swizzle phức tạp) các pass text chồng chéo phá cú pháp ⇒ **gần như mọi
shaderpack đều lỗi** khi chạy trên A11. Test coverage hiện tại
(`glsl_coverage_cases.h`, corpus vanilla 89 shader) chỉ chứng minh "dịch qua +
Metal compile được", **không** phủ shaderpack production ⇒ test xanh nhưng Iris
đỏ. Đây là lý do chủ sở hữu yêu cầu đổi hướng.

**Quyết định.** Đường biên dịch shader chuyển sang **glslang** (GLSL → SPIR-V,
compiler chuẩn của Khronos) + **SPIRV-Cross** (SPIR-V → MSL), cả hai đã có sẵn
dưới dạng git submodule ở `third_party/glslang` và `third_party/SPIRV-Cross`.

**Ranh giới (giữ nguyên tinh thần A2 — không chèn OpenGL-implementation khác):**
1. glslang/SPIRV-Cross **chỉ** dùng cho việc biên dịch shader (GLSL→MSL). Toàn bộ
   OpenGL API → Metal, state tracker, fixed-function pipeline, version-gate vẫn
   do TGLMT tự viết.
2. Đây **không** phải MoltenVK/Zink/ANGLE: không có lớp OpenGL-implementation
   trung gian; SPIR-V là IR **nội bộ của bước shader**, không lộ ra đường chạy
   API.
3. Hợp đồng `GLSLConvertResult` (`include/tglmt/GLSLConverter.h`) và **layout
   MSL** (`TGLMT_vs`/`TGLMT_fs`, `struct TGLMTUniforms [[buffer(16)]]`,
   varyings `[[user(locnN)]]`, `[[stage_in]]`) phải **giữ nguyên** để link/draw
   path (`gl_program.cpp`, `gl_apple_draw.cpp`) không phải đổi. Module bridge
   chịu trách nhiệm sinh lại toàn bộ reflection từ SPIRV-Cross.

**Chiến lược triển khai (giảm rủi ro):**
- Ưu tiên **vertex + fragment** (chiếm ~tuyệt đại đa số shaderpack). Compute/tess/GS
  dùng translator cũ làm fallback ban đầu ⇒ không hồi quy các test hiện có.
- Chọn đường theo stage: bridge SPIR-V nếu nó hỗ trợ stage đó **và** dịch
  thành công; nếu không ⇒ fallback translator cũ (đánh dấu trong log).
- Cổng đúng đắn: dịch **cùng** một shader bằng cả hai đường, so sánh MSL
  (Metal compile được + reflection khớp), và (khi có) pixel trên A11 với Iris.

**Hệ quả bắt buộc:**
- Không xoá `glsl_to_msl.cpp` (giữ làm fallback + cho stage chưa chuyển).
- Mọi thay đổi layout MSL từ SPIRV-Cross phải phản ánh đúng vào
  `GLSLConvertResult` (uniform offset align16, sampler slot, block slot…).

**Nhãn môi trường khi báo cáo:** đường SPIR-V mới là `NONE` cho tới khi chạy
thật trên A11 với Iris; **không** được ghi `FULLY_IMPLEMENTED` chỉ vì Metal
compile được.

**Bằng chứng (2026-11-20):** `third_party/glslang`, `third_party/SPIRV-Cross`,
module bridge `src/gl/glsl_to_msl_spirv.cpp` (mặc định; fallback
`TGLMT_SPIRV_SHADER=0`). `ctest` **216/216 PASS** với `TGLMT_APPLE_METAL=ON` —
nhãn **`OTHER_GPU`** (Intel UHD 630/Metal 3), gồm `test_device_suite_apple`
78/78; corpus `build-spirv/run_corpus.py` **79/79 OK**. **NOT_VERIFIED:** A11
thật + shaderpack Iris thật (chưa có log/ảnh từ thiết bị) ⇒ không ghi
`FULLY_IMPLEMENTED`.

### D-013b — SPIR-V là đường duy nhất cho VS/FS, bỏ fallback tự viết khỏi runtime (2026-11-23)

**Quyết định.** `glCompileShader` cho VERTEX/FRAGMENT chỉ đi
`ConvertGLSLtoMSLSpirv()`; adapter từ chối shader → `COMPILE_STATUS=false` +
infoLog chi tiết. Không còn rơi về converter tự viết `glsl_to_msl.cpp` trong
runtime. `TGLMT_SPIRV_SHADER=0` giờ là opt-out tường minh báo lỗi (không còn
đường nào thay thế).

**Vì sao.** Fallback "âm thầm" che các bug của adapter: shaderpack Iris thất bại
không kèm log đủ để mở rộng adapter. Đường duy nhất ép mọi dạng shader phải được
adapter xử lý hoặc lỗi rõ ràng — đúng triết lý D-013.

**Mở rộng adapter (điều kiện để bỏ fallback):**
- image thuần → `out->images` + imageAccess/imageBinding
  (`glsl_to_msl_spirv.cpp:1506+`);
- atomic counters → `out->atomicCounters`/`atomicSlots`;
- SSBO → đường block chung (`blockSlots` `isStorage`);
- sampler1D → `is1D=true` (approx texture2d như converter cũ);
- struct-bool uniform → không từ chối;
- MSL 2.2 (thay 2.0): textureQueryLod phát `calculate_unclamped_lod`.

**Giữ nguyên:** converter tự viết vẫn dùng cho TCS/TES/GS-emulation/compute
(`gl_program.cpp:777`, VS-capture `:564`, XFB `:1006`, `:1723`) — chuyển sang
SPIR-V là việc riêng, không nằm trong D-013b.

**Bằng chứng (2026-11-23):** `test_shader_corpus` 7/7; `test_glsl_coverage`
324/324; 8 test glsl_builtin/legacy PASS; `test_regression_shader_semantics`
PASS (R4 textureQueryLod); corpus Minecraft **79/79 OK** (probe + `xcrun metal`).
`test_converter_proof`/`test_spirv_chain_apple` SKIP "no MTL device" ⇒ pixel
path **NOT_VERIFIED** trên máy build; phải chạy lại trên `A11_DEVICE`/`OTHER_GPU`.

### D-014 — ABI hybrid packed+raw, re-emit MSL lúc link, fallback converter cũ cho legacy/compat/subroutine (2026-11-27)

**Quyết định.** Đường VS/FS core ≥330 dùng glslang → SPIR-V → SPIRV-Cross,
nhưng ABI tài nguyên là **hybrid**:
- Plain uniform (non-block) gom vào `constant TGLMTUniforms& tglmt_u
  [[buffer(16)]]`, layout MSL, reflection-driven; **không** hardcode tên game.
- UBO/SSBO/atomic counter dùng buffer slot raw bắt đầu **17** (tối đa 31
  buffer entries/stage trên A11/Apple4).
- Texture/sampler dùng slot raw: texture **0..95**, sampler **0..15**.
- Image tách dùng texture slot sau sampled images; sampler tách dùng sampler
  slot sau sampled images; atomic counter dùng buffer slot sau block.
- Argument buffer **chưa** dùng; chỉ là fallback tương lai khi >31 buffer.
  A11 là argument-buffer tier 1: sampler vẫn 16, writable image trong argument
  buffer không hỗ trợ.

**Re-emit lúc link.** Adapter compile lần đầu sinh SPIR-V + MSL tạm (location
900+). `glLinkProgram` tính location cuối (attribute/varying/MRT), rồi gọi
`ReemitMSLFromSpirv()` với SPIR-V đã lưu + reflection cuối; MSL được sinh lại
với `[[attribute(N)]]`/`[[user(locnN)]]`/`[[color(N)]]` đúng, ghi đè
`pr.vertexMSL`/`pr.fragmentMSL` trước khi Apple backend compile pipeline.
- Với dual-source, re-emit vẫn hạ `[[color(N), index(I)]]` →
  `[[color(N+I)]]` để giữ ABI engine hiện tại (chưa bật dual-source blending
  thật trên Metal).
- Struct/entry giữ tên `TGLMT_VIn/FIn/VOut/FOut`/`TGLMT_vs`/`TGLMT_fs` để
  `gl_program.cpp` và test hiện có không phải đổi.

**Fallback.** Giữ converter cũ `glsl_to_msl.cpp` cho:
- GLSL <330 / compatibility profile;
- `subroutine` (glslang từ chối khi sinh SPIR-V);
- compute khi adapter raw thất bại (đường raw đã bật cho compute phổ thông);
- tess (Phase 3 sẽ chuyển sau);
- `TGLMT_SPIRV_SHADER=0` (opt-out tường minh).
Lỗi shader thật (cú pháp/feature) **không** fallback; báo COMPILE_STATUS=false
+ infoLog. Điều này thay đổi D-013b (D-013b bỏ fallback hoàn toàn).

**Compatibility shim bắt buộc (đã có):**
- `NormalizeVersion`: đưa `#version` đầu tiên lên đầu, bỏ `#version` lặp trong
  `#moj_import`; Blaze3D/Iris prepend `#define` trước `#version`.
- `DedupeIdenticalUniformBlocks`: glslang từ chối block trùng y hệt.
- `DedupeIdenticalFunctions`: glslang từ chối function trùng y hệt
  (`rendertype_end_portal.vsh` import `projection.glsl` 2 lần).

**Compute raw (2026-11-27).** Adapter nhận stage `0x91B9`: plain uniform vẫn
slot 16, UBO/SSBO 17+, sampled image 0.., storage image sau sampled, atomic sau
block; entry `TGLMT_cs`, `localSize` đọc từ execution mode. Link
`gl_program.cpp` đã điền `computeMSL`/`computeLocalSize`/`computeBlockSlots`/
`computeImages`/`computeAtomics`/`computeUBSize`; `gl_compute.cpp` bind theo slot
raw. Compute không có location nên không re-emit. Nếu adapter lỗi, compute quay
về converter cũ (không fail cứng).

**Phase 3 raw tess subset (2026-11-27).** TCS/TES core ≥330 đi SPIR-V khi
thỏa subset; ngoài subset fallback cả VS/TCS/TES/FS về converter cũ:
- TCS dùng `msl_options.multi_patch_workgroup = true`, entry `TGLMT_tcs`;
  buffer nội bộ SPIRV-Cross: `spvIn` 22, `spvPatchOut` 27, `spvOut` 28,
  `spvTessLevel` 26, `spvIndirectParams` 29.
- TES dùng `msl_options.raw_buffer_tese_input = true`, entry `TGLMT_tes`;
  `spvIn` 22, `spvPatchIn` 20, factor 26; không `[[stage_in]]`.
- Adapter tính `tessOutStride`/`tessPatchOutStride`/`tessInStride`/
  `tessPatchInStride` từ `base_type_id` + `spv::DecorationPatch`; TCS quad
  factor phải patch sang `MTLTriangleTessellationFactorsHalf` + inside scalar;
  TES `spvIn[gl_PrimitiveID * 0]` → `* N`; TES output → FS input remap theo tên.
- Raw tess yêu cầu **cả TCS và TES raw**; một stage raw/một legacy ⇒
  recompile cả 4 stage legacy.
- **Resource raw tess** (2026-11-27): TCS/TES nhận plain uniform 16, UBO/SSBO/
  atomic buffer **17..19**, sampler/image raw. Adapter **reserve 20..30** cho
  buffer nội bộ SPIRV-Cross; quá 3 buffer block/atomic → fallback legacy.
  Link dùng chung đường resource của tess legacy (`tcsUniforms`/`tesUniforms`,
  `tcsSamplers`/`tesSamplers`, `tcsShaderBlocks`/`tesShaderBlocks`,
  `tcsImages`/`tesImages`, `tcsAtomics`/`tesAtomics`); draw bind theo stage.
- Subset hiện tại **reject** (fallback legacy): isolines; mixed ABI; TCS/TES
  lệch stride hoặc patch layout; capture field lạ/array; hết slot capture.
- Raw draw nằm trong `AppleDrawTess` (không còn hàm riêng): non-indexed/indexed
  `GL_PATCHES`; TCS dispatch `(totalPatches,1,1)` threads `(outputCP,1,1)`;
  bind `spvOut` 28, `spvPatchOut` 27, indirect 29, factor 26; TES bind `spvIn`
  22, `spvPatchIn` 20, factor 26; `drawPatches(outputCP,0,totalPatches)`.

**D14.7c — raw tess VS capture/gl_in/gl_out/clip/indexed (2026-11-28).**
- VS capture kernel nhận thêm `device TGLMT_TCIn* [[buffer(slot)]]` ở slot
  trống **17..27**; link chèn struct + field từ `_out`
  (`gl_program.cpp:648`); draw cấp `rawIn` và bind slot capture + TCS
  `spvIn` 22 (`gl_apple_draw.cpp:1119,1268,1296`).
- `gl_in.length()` (chỉ TCS/TES) rewrite thành `gl_PatchVerticesIn` trước
  glslang; TES link patch `gl_PatchVerticesIn = 0` → `outCP`
  (`glsl_to_msl_spirv.cpp:996`, `gl_program.cpp:949`).
- Bỏ guard reject `gl_in`/`gl_out`/`gl_ClipDistance` và `rawTess && indexed`;
  SPIRV-Cross phát buffer/attribute, draw bind tương ứng.
- Stride interstage parse trực tiếp struct MSL (`TGLMT_TCOut/TCIn/TEIn`,
  alias `main0_patchOut/patchIn`); lệch stride/patch → ép cả 4 stage legacy
  (`glsl_to_msl_spirv.cpp:406,525,1750`, `gl_program.cpp:844`).
- Image reflection bỏ memory/precision qualifier sau `uniform`; glslang
  atomic limits nâng lên 8 binding / 16384 byte (`SpirvResources`).
- **Bằng chứng:** `ctest -j8` **221/221 PASS**; 13/13 test tess trên macOS
  `OTHER_GPU` PASS; `test_tess_raw_input_apple`, `test_tess_vs_capture_apple`
  (raw assertion), tri/quad CP3→CP5, cull/clip raw đều PASS. Fallback còn:
  isolines, mixed ABI, stride/patch mismatch, capture field lạ/array, hết slot.
  **NOT_VERIFIED:** A11 + Iris thật; `test_tess_spacing_apple` raw.

**D14.8 preflight argument-table limits (2026-11-28).** Trước khi làm argument
buffer fallback, chặn sớm hai giới hạn Metal ảnh hưởng trực tiếp app:
- Mỗi stage có **16 sampler** và **96 texture** entry. Link đếm slot thực tế
  từ reflection (`CountStageTableUse`) và fail `GL_LINK_STATUS=false` với
  infoLog `HARDWARE_LIMITED` nếu vượt; không để Metal compiler abort.
- `GL_MAX_TEXTURE_IMAGE_UNITS` đổi **32 → 16** (sampler table); texture-only
  vẫn được phép tới 96. `GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS` giữ 48.
- Preflight chạy cho VS/FS, TCS/TES, compute và geometry trước khi compile MSL
  (`gl_program.cpp:727,1253,1394,1453,2002`).
- **Chưa làm:** argument buffer fallback khi >31 buffer; `GL_MAX_UNIFORM_BUFFER_BINDINGS`
  vẫn 36 và converter vẫn từ chối slot >30. Đây là phần còn lại của D14.8.
- **Bằng chứng:** `test_argument_table_limits` PASS (16 sampler link OK;
  17 sampler fail với `HARDWARE_LIMITED`; 96/97 texture helper; query 16);
  `ctest -j8` **222/222 PASS**; `test_argument_table_limits` PASS trên macOS
  GPU (`OTHER_GPU`). A11 chưa chạy.

**D14.5b — separate sampler KHÔNG áp dụng cho desktop GL.** `uniform sampler s;`
và `uniform texture2D t;` là cú pháp Vulkan GLSL/HLSL; glslang từ chối ở desktop
GLSL (`unexpected IDENTIFIER`). Desktop GL dùng combined `sampler2D` +
`glBindSampler` (đã có trong draw path). Không thêm list riêng cho desktop.

**Bằng chứng (2026-11-27):**
- `ctest -j8` trong `build-work` (Debug, Null backend, `TGLMT_GLSLANG_SPIRV_CROSS=ON`):
  **218/218 PASS** — nhãn `REFERENCE_ONLY`.
- `test_compute_spirv_raw` PASS: plain uniform 16, SSBO 17, atomic 18,
  sampled image 0, storage image 1; `localSize=8x4x2`; MSL `TGLMT_cs` compile
  `xcrun -sdk macosx metal -x metal -std=metal3.0` OK.
- `test_raw_abi_slots` PASS: SSBO/atomic cùng `binding=0` không còn đè nhau
  (block 17, image texture 1, atomic buffer 18); MSL compile `xcrun metal` OK.
- `test_mc_corpus`: **35/35 cặp, 40 biến thể, 0 convertFail, 0 linkFail**;
  `test_mc_terrain_ubo_real`, `test_dual_source`, `test_subroutine_api`,
  `test_compute_query_indirect`, `test_uniform_loc_reflection`: PASS.
- 70 file MSL (35 VS + 35 FS) từ corpus sau re-emit location cuối:
  **70/70 compile bằng `xcrun -sdk macosx metal -x metal -std=metal3.0`**.
- `build-metal-lib` (`TGLMT_APPLE_METAL=ON`, tests OFF): build thư viện PASS.
- **Phase 3 raw tess:** `test_tess_spirv_raw` PASS; `test_tess_draw_apple` raw
  E2E PASS trên macOS (`OTHER_GPU`, pixel giữa đỏ);
  `test_tess_raw_resources_apple` PASS (raw TCS: plain uniform + sampler + UBO
  + SSBO + atomic + image; raw TES: plain uniform + sampler + UBO + image);
  12 test tess (`draw/patch/quad/tri_cp/spacing/cull/mrt_msaa_depth/
  vs_capture/clip/instance_id/gl_in_basevertex/raw_resources`) PASS trên macOS;
  `ctest -j8` build-work **220/220 PASS** — nhãn `REFERENCE_ONLY`.
- **NOT_VERIFIED:** chạy pipeline/GPU trên A11 thật; Iris shaderpack thật;
  dual-source blending thật; storage image/atomic binding trong draw path
  (reflection đã có, draw chưa dùng hết); compute đặc biệt (specialization
  constant local size, shared memory/barrier phức tạp) chưa phủ test; raw tess
  cho spacing/isolines chưa kiểm chứng; raw tess trên A11/Iris thật.


## D-015 — Routing shader theo stage+version, platform iOS, third_party đóng băng (2026-12-10)

**Trạng thái:** chốt (thay thế cách phân loại fallback bằng substring của
D-014; phần còn lại của D-014 giữ nguyên).

**Quyết định.**
1. **Routing không bao giờ suy từ chuỗi lỗi của glslang.** Parse
   `#version`/profile/subroutine từ source trước khi gọi SPIRV:
   - `<330`/compatibility/subroutine → handmade (glslang không xuất SPIR-V
     cho các dạng này; geometry emulation cũng dùng handmade frontend).
   - VS/FS core ≥330 → SPIRV-only; lỗi adapter là lỗi cứng
     (`COMPILE_STATUS=false`), không fallback lặng.
   - TCS/TES/compute core ≥330 → SPIRV-Cross trước; adapter thiếu subset
     hợp lệ (gl_InstanceID trong tess, gl_in block) → fallback handmade có
     log, link ép cả chương trình về legacy khi trộn ABI (D-014 giữ nguyên).
2. **SPIRV-Cross platform theo target build**: iOS khi `TARGET_OS_IPHONE`,
   macOS còn lại; MSL version giữ 2.2 (floor đã kiểm chứng, không nâng khi
   chưa có capability query/A11 thật).
3. **Internal-param của SPIRV-Cross** (spvDrawIndex, spvBufferSizeConstants,
   spvSwizzleConstants, spvViewMask, spvDynamicOffsets, buffer tess nội bộ)
   là một phần của ABI: adapter giữ nguyên trong entry, reserve slot, ghi
   vào reflection để draw bind; loại nào draw chưa bind được thì compile
   fail rõ, không phát MSL thiếu buffer.
4. **third_party đóng băng bằng submodule** (glslang 9dbe42fa, SPIRV-Cross
   57e4efcc). CMake thiếu thư mục khi `TGLMT_GLSLANG_SPIRV_CROSS=ON` →
   FATAL_ERROR, không im lặng rơi về handmade. Static `.a` phải tự chứa
   (libtool merge) và .dylib không export symbol glslang/spirv_cross.
5. **CTest**: test skip trả exit 77 + `SKIP_RETURN_CODE 77`; skip không bao
   giờ được tính là PASS ở lượt chạy Null.

**Bằng chứng (2026-12-10):** `ctest` build-work 222/222 (139 passed + 83
skipped thật, `REFERENCE_ONLY`); device-suite 78/78 + tess/blend/
argument-limits PASS trên macOS GPU (`OTHER_GPU`); `nm` .dylib 0 symbol
spirv_cross/glslang; link standalone bằng .a merge PASS. Chưa chạy A11.
