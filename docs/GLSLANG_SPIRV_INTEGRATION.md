# Tích hợp glslang + SPIRV-Cross — đối chiếu docs chính thức

Đối chiếu 2026-12-12 giữa `src/gl/glsl_to_msl_spirv.cpp` và tài liệu chính thức.
Mục tiêu: dùng đúng API chuẩn của upstream, chỉ tự chế (text-patch) khi upstream
không có cơ chế cho ABI nội bộ của TGLMT.

## Nguồn đã đọc

| Nguồn | Lấy từ |
|---|---|
| glslang README (mục *Programmatic Interfaces*, ví dụ C++) | https://github.com/KhronosGroup/glslang (raw README) |
| `ShaderLang.h` (vendored, ghim `9dbe42fa`) | `third_party/glslang/glslang/Public/ShaderLang.h` |
| SPIRV-Cross README (Reflection API, *Clip-space conventions*, security note) | https://github.com/KhronosGroup/SPIRV-Cross (raw README) |
| `spirv_msl.hpp` / `spirv_glsl.hpp` (vendored, ghim `57e4efcc`) | `third_party/SPIRV-Cross/` |
| SPIR-V spec | https://registry.khronos.org/SPIR-V/specs/unified1/SPIRV.html (chỉ đối chiếu các điểm dưới; bản đầy đủ không vendored vì dung lượng) |

Hai điểm ngữ nghĩa quan trọng từ docs:

1. **SPIRV-Cross không phải validator** (README, *Security note*): nó kỳ vọng
   SPIR-V hợp lệ. SPIR-V của ta do glslang sinh ra ngay trong tiến trình nên
   không cần `spirv-val` cho đường này; chỉ cần nếu sau này nạp SPIR-V ngoài
   (`GL_ARB_gl_spirv`, ngoài phạm vi hiện tại).
2. **OpenGL client → SPIR-V 1.0 là chuẩn** (glslang `StandAlone.cpp`:
   `EShTargetOpenGL_450 → EShTargetSpv_1_0`). Không phải thiếu sót.

## glslang: trình tự chuẩn vs hiện tại

Trình tự chuẩn (README + `ShaderLang.h`): `TShader(stage)` →
`setStrings` → `setEnvInput(source, stage, client, 100)` →
`setEnvClient(client, target)` → `setEnvTarget(EShTargetSpv, ...)` →
`parse` → `TProgram::addShader/link` (+ `mapIO` khi auto-map) →
`GlslangToSpv`. `InitializeProcess()` đúng một lần/process.

Hiện tại (`glsl_to_msl_spirv.cpp`): đủ trình tự trên, `setAutoMapBindings/
Locations(true)` + `mapIO()` có chạy (kết quả auto-map sau đó bị ghi đè bằng
binding/location tổng hợp của adapter — xem dưới).

**Sai lệch đã sửa (2026-12-12):** tham số version của `setEnvInput` là
*phiên bản ngữ nghĩa của client OpenGL* (ARB_gl_spirv), mẫu chuẩn luôn truyền
`100`. Code cũ truyền `#version` GLSL (330–460) → tiền tố `#define GL_SPIRV 460`
sai ngữ nghĩa. Đã đổi thành `100`; `#version` GLSL vẫn đi vào `parse()`.

Giới hạn còn lại (chấp nhận được, đã ghi trong code): không dùng `Includer`
API (caller tiền-inline `#moj_import` như Blaze3D), `forwardCompatible=false`,
resource limits lấy từ template của glslang (chỉ atomic được nâng lên khớp
desktop GL 4.6), `FinalizeProcess()` không bao giờ gọi (dylib không unload).

## SPIRV-Cross: chuẩn vs hiện tại

Chuẩn (README): dựng `CompilerMSL(spirv)` → `set_msl_options(...)` →
(mtuỳ chọn) sửa decoration bằng `set_decoration` → `compile()` → reflection
bằng `get_shader_resources()` / `get_active_interface_variables()`.
Resource binding MSL khai bằng `add_msl_resource_binding`.

Đã sửa theo chuẩn trong phiên này:

1. **Clip-space**: `CompilerGLSL::Options.vertex.fixup_clipspace = true` qua
   `set_common_options()` — SPIRV-Cross tự chèn phép đổi GL `[-w,w]` → Metal
   `[0,w]` trong `emit_fixup()` cuối entry (cho VS và TES; TCS bị guard
   `capture_output_to_buffer` bỏ qua nên không sai). Thay text-patch tự chèn
   trước `return out;` (vòng lặp cũ còn giữ lỗi stale-window cho biến thứ hai).
2. **`texture_1D_as_2D = true`** trong MSL options: reflection của adapter luôn
   khai `sampler1D` là `texture2d` (approx converter cũ) nên MSL phải phát
   `texture2d`; mặc định của SPIRV-Cross phát `texture1d` thật → lệch type
   với thứ draw bind.
3. **`RewriteLocn` dạng gộp**: pattern cũ đòi đủ suffix `)]]` nên
   `[[user(locn6), flat]]` bị bỏ qua im lặng (ngược comment). Đã chấp nhận
   cả dạng `),`.

Vẫn tự chế (không có API tương đương, giữ nguyên — đã ghi lý do trong code):

| Text-patch | Vì sao không dùng API chuẩn |
|---|---|
| Gom plain uniform vào `constant TGLMTUniforms& [[buffer(16)]]` | SPIRV-Cross không có API gộp nhiều uniform thành một buffer; glslang `setGlobalUniformBlockName` chỉ áp với Vulkan-relaxed. Đây là ABI nội bộ đã chốt (D-014). |
| Chèn param atomic counter + bỏ cast `(thread atomic_uint*)` | Backend MSL discrete không phát entry-param cho `AtomicCounter` dù đã đăng ký binding chuẩn bằng `add_msl_resource_binding`. |
| Đổi tên entry/struct `main0_*` → `TGLMT_*` | Có API chuẩn `rename_entry_point`/`set_name` chưa dùng — ứng viên dọn dẹp sau (rủi ro thấp, chưa làm đợt này). |
| Hạ `[[color(N), index(I)]]` → `[[color(N+I)]]` | Lựa chọn ABI link hiện tại (dual-source blending thật chưa bật). |
| Shim `iris_Entity` int3→uint4 | Quyết định vertex-format nội bộ, SPIRV-Cross phát đúng `ivec3` theo GLSL. |

Binding/location: adapter ghi đè decoration bằng khóa tổng hợp riêng
(block `100000+slot`, sampled `200000+k`, image `300000+k`, atomic `320000+k`)
thay vì giữ binding auto-map của glslang — có chủ đích để tránh va chạm
slot nội bộ 17–30 của SPIRV-Cross (pass 2 reserve). API chuẩn để dời slot nội
bộ là `Options.*_buffer_index` (`spirv_msl.hpp`); chưa dùng vì đường draw hiện
chưa bind được swizzle/view-mask/dynamic-offsets (shader cần chúng bị fail
rõ ở adapter).

## Kiểm chứng

- `tests/unit/test_spirv_adapter_docs_fixes.cpp`: khóa 3 mục đã sửa
  (fixup chuẩn, không còn text-patch clip-z, sampler1D→texture2d).
  FAIL 3 assert trước fix → PASS sau. Nhãn `REFERENCE_ONLY`.
- Corpus + coverage + tess raw (Null): PASS trong `ctest` build-work
  143 passed + 86 skipped / 229 (`REFERENCE_ONLY`).
- Metal macOS (`OTHER_GPU`): device-suite 78/78, tess draw/cull/quad/clip-distance,
  stride4, cube-orientation, copy-tex, texupload, texture suites PASS.
  Hai test tess còn FAIL từ trước phiên này (xem PROGRESS 2026-12-12):
  `test_tess_vs_capture_apple` (reflection TES mất varying inactive sau
  keepActive của phiên 2026-12-10 (2) → rơi legacy) và
  `test_tess_raw_input_apple` (chưa rõ nguyên nhân) — đã bisect loại trừ
  các thay đổi của phiên này.
