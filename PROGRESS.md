# PROGRESS.md — TGLMT

Trạng thái công việc. **Cập nhật cuối mỗi session** (đọc `AGENTS.md` §3).
Mọi khẳng định phải có bằng chứng `file:line`, test ID, output thật.

## Session 2026-11-18c — GLSL→MSL bằng glslang + SPIRV-Cross (git submodules)

### Quyết định và dependency
- User directive: đổi từ frontend tự viết sang **glslang + SPIRV-Cross**, dùng
  git submodule. Ghi nhận `docs/DECISIONS.md` **D-013**, `AGENTS.md` A11,
  `docs/compiler/ADR/ADR-007-glslang-spirv-cross.md` (supersedes ADR-001).
- Submodule shallow: `third_party/glslang` @ `9dbe42fa448cb2ac35845f4a39244e4aa1f775ad`,
  `third_party/SPIRV-Cross` @ `57e4efcc84112abcd426dc5ec248b5339bee04f2`;
  `.gitmodules` đã có.
- `CMakeLists.txt`: option `TGLMT_GLSLANG_SPIRV_CROSS` (ON) + `glslang`,
  `glslang-default-resource-limits`, `spirv-cross-msl/core/glsl`; include path
  lấy từ target glslang. Static `libtglmt.a` trên Apple merge archive bằng
  `libtool -static` POST_BUILD (self-contained, không cần app link thêm lib).

### Backend mới (`src/compiler/backend/glslang/GlslangBackend.cpp`)
- `CreateGlslangCompiler()`: `TShader` (EShClientOpenGL, target OpenGL 4.50,
  SPIR-V 1.0) → parse → `TProgram::link` → `mapIO` → `GlslangToSpv` →
  `spirv_cross::CompilerMSL` (MSL 2.0) → MSL; reflection từ
  `get_shader_resources()`; diagnostics `GLS-001/002/003`.
- Chuẩn hóa source trước parse (tương thích preprocessor thực tế):
  - dời `#define`/`#extension` trước `#version` xuống sau `#version`;
  - bỏ `#version` lặp từ `#moj_import` đã inline;
  - dedupe uniform/buffer block và function body trùng hệt (import lặp).
- Giữ SPIR-V trong `ShaderCompileResult::spirv`; `linkProgram` hợp nhất tên
  varying VS-output + FS-input, gán location theo tên (không theo thứ tự khai
  báo) rồi **emit lại MSL** cho cả stage. `ProgramLinkResult::stages` trả stage
  đã re-emit. Điều này sửa lỗi VS/FS khai báo varying khác thứ tự hoặc VS có
  output không dùng → location vẫn khớp.

### Test mới / chạy thật
| Test | Kết quả |
|---|---|
| `tests/integration/test_glslang_spirv_cross_corpus.cpp` | 79/79 shader emit MSL và `xcrun -sdk macosx metal -c` PASS (16.37s, 8 worker) |
| `tests/unit/test_glslang_stage_io.cpp` | PASS; varying lệch thứ tự + `aUnused` output: location VS output == FS input sau link |
| `test_mc_corpus` với `TGLMT_NEW_COMPILER_SHADOW=1 TGLMT_GLSLANG_SHADOW=1` | PASS (`pairs=35 ok=35 variants=40 linkFail=0`), không còn shadow diagnostic |
| `test_compiler_msl_metal_corpus` (frontend tự viết) | 79/79 PASS (14.60s) |
| `test_compiler_new_pipeline_corpus` | 79 file / 158 biến thể PASS |
| `test_compiler_link_interface` | PASS |

- Shadow chọn backend bằng env `TGLMT_GLSLANG_SHADOW=1` (`src/gl/gl_shader.cpp`
  `MakeShadowCompiler()`), vẫn cần `TGLMT_NEW_COMPILER_SHADOW=1`.
- iOS: `cmake -S . -B build-iphoneos -DCMAKE_TOOLCHAIN_FILE=apps/aquarium/ios_toolchain.cmake
  -DTGLMT_BUILD_TESTS=OFF` + build PASS; `build-iphoneos/libtglmt.a` = 16.4 MB
  (đã merge glslang/SPIRV-Cross); link thử executable arm64 iOS 16 chỉ với
  `libtglmt.a` + Metal/Foundation/QuartzCore → PASS. Trước đó phát hiện host
  đang lấy header glslang từ `/usr/local/include` → đổi sang `#include <SPIRV/GlslangToSpv.h>`
  để dùng đúng submodule (iOS đã fail nếu không đổi).

### Đĩa / full test
- Build-work từng đầy đĩa do ~227 test binary × ~25 MB. Đã build từng target
  rồi `strip -x` ngay (giữ object/CMake cache), sau đó chạy full:
  **227/227 PASS, 190.77s serial** (`ctest --test-dir build-work`), gồm
  `test_glslang_spirv_cross_corpus` 6.79s và toàn bộ `test_mc_*` 17/17.
- Đĩa sau test: ~1.1 GB trống (31 GB, 97% used) — cần dọn trước build sạch
  tiếp theo.

### NOT_VERIFIED
- Chưa chạy glslang path trên **A11/iOS 16 thật**; chưa có pixel/differential.
- Chưa verify GLSL legacy/compatibility (`#version 120`…) qua glslang +
  SPIRV-Cross; mới đo corpus Minecraft 330 core.
- Converter cũ vẫn là đường render (D-011); chưa chuyển mặc định sang glslang.

---

## Session 2026-11-18b — MSL backend thật từ structured IR + shadow link + tối ưu lexer

### MSL backend thật (structured IR → MSL)
- `src/compiler/backend/metal/MSLBackend.cpp` viết lại: emit từ `IRExpr/IRStmt` (không còn skeleton), entry point VS/FS/compute, helper functon nhận thêm uniform/storage/sampler/image params (`extraArgs`), mutable global → entry local + `thread T&` param, local rename theo scope (`tglmt_l_*`) để tránh GLSL cho phép biến trùng tên hàm (`transparency.fsh`), cast numeric theo kiểu biểu thức (binary/ternary/assign/ctor/arg), matrix resize helper `tglmt_matCxR_from_matSxR` (MSL không có `float4x4(float2x2)`), `radians`/`degrees` helper (MSL không có builtin), vertex attribute qua `TglmtVSIn [[stage_in]] [[attribute(n)]]` (MSL từ chối attribute trực tiếp trên tham số).
- `src/compiler/ir/AstToIR.cpp`: dedupe struct/resource/function (corpus import lặp `projection.glsl`); `src/compiler/Semantic.cpp`: function trùng signature vẫn được check body (trước đó return sớm làm thiếu `exprTypes` → emit sai kiểu).
- `include/tglmt/compiler/ShaderIR.h`: `Type` copyable (clone `Member` unique_ptr) + `operator==`; `ShaderCompileResult.stage`.
- `src/compiler/Compiler.cpp`: fill `inputs/outputs/uniforms/samplers/images` từ IR; `RealCompiler::linkProgram` kiểm tra interface VS→FS (`LNK-001` thiếu output, `LNK-002` sai kiểu).

### Test mới (PASS)
- `tests/integration/test_compiler_msl_metal_corpus.cpp` — 79/79 shader corpus emit MSL và **`xcrun -sdk macosx metal -c` chấp nhận 79/79**; chạy 8 worker song song (25.54s → **6.21s**). Nhãn môi trường: `OTHER_GPU` (macOS Metal toolchain), **không** phải A11.
- `tests/unit/test_compiler_link_interface.cpp` — interface khớp PASS; sai kiểu ⇒ `LNK-002`; thiếu output ⇒ `LNK-001`.
- Shadow link trong GL lifecycle: `src/gl/gl_shader.cpp` `ShadowValidateLink()` + `include/tglmt/ShadowCompiler.h`, gọi ở `src/gl/gl_program.cpp` khi env `TGLMT_NEW_COMPILER_SHADOW=1`. `test_mc_corpus` (có env): **0 shadow link failure**.

### Tối ưu thời gian biên dịch (đo bằng `/tmp/bench_compiler.cpp`, corpus 79 shader, 5 lần ổn định)
| Pha | Trước | Sau |
|---|---|---|
| preprocess | 5.5ms | ~6ms |
| lex | **461.8ms** | **~42ms** |
| parse | 19.3ms | ~16ms |
| semantic | 70.3ms | ~62–73ms (reserve `exprTypes`) |
| ast→ir | 8.8ms | ~8–10ms |
| passes | 0.3ms | 0.3ms |
| MSL emit | 11.6ms | ~11–13ms |
| **tổng corpus** | **577.6ms** (median 5.37ms/shader) | **~148ms** (median ~1.89ms/shader) — **3.9×** |

- Nguyên nhân chính: `Lexer::locationAt()` quét từ đầu source cho **mỗi token** ⇒ O(n²). Thay bằng line-start index + `upper_bound` (`src/compiler/Lexer.cpp`), reserve token vector; keyword so sánh `string_view` (bớt 1 cấp allocation).
- iOS build guard: `MSLBackend::hasMetal/compileToMetallib` chỉ dùng `system`/`popen`/xcrun khi `TARGET_OS_OSX`; iOS trả diagnostic `MTL-004` (dùng runtime Metal library), verify bằng `xcrun --sdk iphoneos clang++ ... -c MSLBackend.cpp` → rc=0.
- `ctest` serial: **225/225 PASS, 115.30s** (trước 243.76s cùng ngày khi MSL test chạy tuần tự; phần lớn chênh lệch do test MSL song song + tải máy).
- Chưa tối ưu semantic sâu hơn (62–73ms) và chưa cache metallib runtime.

### NOT_VERIFIED
- Chưa chạy MSL mới trên **A11/iOS 16 thật** (chỉ `xcrun metal` macOS = `OTHER_GPU`); pixel/differential chưa có.
- Pass ConstantFolding/DCE/Canonicalization/LayoutLowering vẫn là đệm; layout std140 tổng quát chưa lower (mới đúng cho corpus).

---

## Session 2026-11-18 — Corpus Minecraft 79/79 qua pipeline mới + shadow validation trong GL lifecycle

### Môi trường và baseline (đã verify)
- macOS 15.7.7 (Darwin 24.6.0), Xcode 26.3, cmake/clang/xcrun metal. Nhánh `main`, HEAD `bc528d5` (không commit/push).
- Build: `cmake -S . -B build-work -DCMAKE_BUILD_TYPE=Debug -DTGLMT_APPLE_METAL=ON` → OK. Backend Null.
- `ctest --timeout 600` (serial): **223/223 PASS**, 85.72 sec. `ctest -j8` có flaky riêng `test_glsl_coverage`/`test_glsl_builtin_modern_io` (fail dưới tải, chạy riêng PASS) — sẽ mở issue.
- Đã xoá file rác `x.h` (untracked, nội dung `int x;`). Dọn `/`: `~/Library/Caches/vscode-cpptools` (3.2G), antigravity ShipIt (613M), Firefox/Spotify cache → trống 1.4GB → 5.6GB.

### Fix để đạt 79/79 corpus (`tests/corpus/mc-26.1.2-shaders`)
- Lexer: skip **nhiều comment liên tiếp** trong `tokenize()` (trước đó chỉ skip 1 lần → comment thứ 2 bị tokenize thành `Slash`/`Ident`) — `src/compiler/Lexer.cpp:411`; token riêng cho `&&`/`||`/`^^` (`AmpAmp`/`BarBar`/`CaretCaret`) — `Lexer.cpp:332`.
- Parser: thêm `parseShift` (`<<`/`>>`) — `Parser.cpp:813`; logical dùng `AmpAmp`/`BarBar` + `parseLogicalXor` — `Parser.cpp:699,712`; qualifier mở rộng (`const`/`attribute`/`varying`/`shared`/`readonly`/...) trước và sau `layout`; instance name của interface block — `Parser.cpp:294`; array constructor `T[](args)`/`T[N](args)`; for-init declaration — `Parser.cpp:620`; postfix `++`/`--`.
- AST (`include/tglmt/compiler/AST.h`): thêm `loopInitDecl`, `ctorIsArray`/`ctorArraySize`, `blockInstanceName`.
- Semantic (`src/compiler/Semantic.cpp`): implicit numeric conversion đúng GLSL §4.1.10 (int→uint/float/double, ivecN→uvecN/vecN, float→double) trong `RankConversion` — `Semantic.cpp:67-83`; `checkBinary` promote ivecN/int→vecN/float khi operand kia là float và xử lý matrix/vector (`asFloatVec`); **sampler type tracking** `samplerDim`/`samplerScalar`/`isShadow` trong `ResolvedType` + so sánh + parse suffix (`Semantic.h`, `Semantic.cpp:48,211+`); overload `textureProj`, `textureLod/textureGrad(sampler2D)`, `texelFetch(isamplerBuffer,int)→ivec4`, `texelFetch` 2D/2DArray i/u; dedicated `texture` sampler2D/cube/3D/2DArray; function trùng signature y hệt (import lặp `projection.glsl`) được coi như prototype (không còn SEM-001/SEM-008); swizzle/`structFields_`/interface instance đã xử lý từ trước.
- Không đổi MSL backend (vẫn skeleton).

### Test mới (PASS)
- `tests/integration/test_compiler_new_pipeline_corpus.cpp` — compile 79 file (`core/`+`post/`) × 2 biến thể (base + all-on, prepend `PORTAL_LAYERS=16` như Iris) qua `tglmt::compiler::CreateCompiler()`; in diagnostics kèm `line`. **PASS 1.82s**, CTest #10. Kỳ vọng `files>=70`.
- `tests/unit/test_semantic.cpp:98` — đổi ca "pow2(ivec3) phải fail" → "pow2(bvec3) phải fail": GLSL §4.1.10 cho phép implicit `ivec3→vec3` nên `pow2(ivec3)` hợp lệ (test cũ khẳng định sai spec).
- `tests/integration/test_mc_corpus.cpp:180,204,301` — base variant prepend `#define PORTAL_LAYERS 16` (Iris luôn define runtime cho portal program), giữ all-on như cũ.

### Shadow validation trong GL lifecycle (chưa đổi đường render)
- `src/gl/gl_shader.cpp:35` `ShadowValidateCompile()` + gate env `TGLMT_NEW_COMPILER_SHADOW=1` (`gl_shader.cpp:18`), gọi **sau khi converter cũ compile OK** — `gl_shader.cpp:142`; chỉ ghi stderr `[TGLMT shadow]`, không ảnh hưởng `compiled`/`infoLog`/MSL.
- `CMakeLists.txt`: `set_tests_properties(test_mc_corpus ENVIRONMENT "TGLMT_NEW_COMPILER_SHADOW=1")` → CTest chạy shadow thật.
- Kết quả `test_mc_corpus` có shadow: `pairs=35 ok=35 variants=40 convertFail=0 linkFail=0 post=9/9` — **0 shadow failure**.
- **Đã nối** `linkProgram` shadow ở session tiếp theo (xem mục 2026-11-18b ngay trên).

### NOT_VERIFIED (mới)
- Chưa chạy Apple A11 / pixel thật (giữ nguyên).
- MSL backend vẫn skeleton (uniform struct rỗng, `main` trả dummy) ⇒ output pipeline mới **chưa render được**; shadow chỉ kiểm tra frontend→IR→backend build.
- Passes ConstantFolding/DCE/Canonicalization/LayoutLowering vẫn đệm (chưa sinh IR thật).
- Shadow link VS/FS interface chưa kiểm tra; swap/discard/geometry/tess/compute semantics chưa đối chiếu pixel.

### Bước tiếp theo
1. MSL backend thật (emit biến/giá trị/điều khiển/texture/UBO theo IR) + `xcrun metal -c` trên corpus.
2. Link shadow (`ProgramLinkRequest` từ kết quả shadow compile, kiểm tra VS/FS varying/texture/buffer) + bật trong `glLinkProgram`.
3. Implement chi tiết passes (constant folding SSA, DCE, canonicalization, layout lowering).
4. Đo benchmark A8 (runtime MSL vs precompile+cache) sau khi pixel test đúng.
5. Chạy pixel differential trên máy Mac (OTHER_GPU) và iPhone A11 khi có thiết bị.

---

## Session 2026-11-17 — Compiler pipeline mới: preprocessor + parser + semantic + IR + passes + MSL backend + Compiler wiring (tất cả PASS)

### Môi trường và baseline (đã verify)
- macOS 15.7.7 (Darwin 24.6.0), Xcode 26.3 (build 17C529), cmake, clang, xcrun metal có sẵn.
- Nhánh `main`, HEAD `bc528d5`. Dirty: `AGENTS.md`, `PROGRESS.md`, `TODO.md`, `CMakeLists.txt`; `x.h` untracked.
- Build: `cmake -S . -B build-work -DCMAKE_BUILD_TYPE=Debug -DTGLMT_APPLE_METAL=ON` → OK.
- `ctest -j8`: **222/222 PASS**, thời gian ~12-98 sec tùy suite. Nhãn môi trường `OTHER_GPU`/`REFERENCE_ONLY` (không có thiết bị iOS/A11).
- Disk: `/` còn ~2.1GB, `/Volumes/project` còn ~4.3GB → reuse `build-work`, không tạo build dir mới.

### Mã nguồn compiler mới (src/compiler/, include/tglmt/compiler/)
- `include/tglmt/compiler/ir/IR.h` — Typed IR: IRType (Scalar/Vector/Matrix/Array/Struct/Sampler/Image/AtomicCounter/Void), IRValue, IROp (số học, so sánh, logic, convert, vector, matrix, call, control flow, texture/image/atomic/memory/gep), IRInstruction, IRBasicBlock, IRFunction, IRModule (resources: uniforms/samplers/images/atomicCounters/storageBlocks/inputs/outputs, stage I/O, tess/compute), IRVerifyResult + verifyModule/verifyFunction/verifyBlock.
- `include/tglmt/compiler/ir/AstToIR.h` + `src/compiler/ir/AstToIR.cpp` — Chuyển AST (đã semantic) sang IRModule: AstType→IRType, biểu thức (literal/identifier/binary/unary/call/constructor/member/swizzle/index/ternary) → SSA instruction, lenh (block/declaration/expression/return/discard/if) → instruction, resources (uniform/bien toan cuc) → IRResource, hàm → IRFunction.
- `include/tglmt/compiler/passes/Pass.h` — Base pass: PassResult (OK/Error/Skipped), PassInfo, Pass::run/applicable.
- `include/tglmt/compiler/passes/ConstantFolding.h` + `src/compiler/passes/ConstantFolding.cpp` — Pass constant folding (đang đệm OK, chưa sinh instruction hằng).
- `include/tglmt/compiler/passes/DCE.h` + `src/compiler/passes/DCE.cpp` — Pass Dead Code Elimination (đang đệm OK).
- `include/tglmt/compiler/passes/Canonicalization.h` + `src/compiler/passes/Canonicalization.cpp` — Pass canonicalization (switch→if, for→while, normalize).
- `include/tglmt/compiler/passes/LayoutLowering.h` + `src/compiler/passes/LayoutLowering.cpp` — Pass layout lowering (descriptor set/slot, location remap).
- `include/tglmt/compiler/backend/metal/MSLBackend.h` + `src/compiler/backend/metal/MSLBackend.cpp` — MSL backend: emitMSL (uniform struct, entry point vertex/fragment/compute), compileToMetallib (xcrun metal -c), build (IR→MSL→metallib), typeName/storageQualifier/interpolationQualifier/escapeMSL, hasMetal (xcrun check).
- `src/compiler/Compiler.cpp` — `RealCompiler` thay `StubCompiler`: pipeline đầy đủ preprocess (Preprocessor) → lex (Lexer) → parse (Parser+AST) → semantic (SemanticAnalyzer) → AST→IR → passes (ConstantFolding, DCE, Canonicalization, LayoutLowering, verify sau mỗi pass) → MSL backend (MSLBackend, emitSourceOnly). `linkProgram` gộp diagnostics từ stages. `CreateCompiler()` trả `RealCompiler`.
- `include/tglmt/compiler/Lexer.h` + `src/compiler/Lexer.cpp` — lexer GLSL (xong trước, test pass).
- `include/tglmt/compiler/Preprocessor.h` + `src/compiler/Preprocessor.cpp` — preprocessor chuẩn (xong trước, test pass).
- `include/tglmt/compiler/AST.h` + `src/compiler/Parser.cpp` — parser/AST GLSL (xong trước, test pass).
- `include/tglmt/compiler/Semantic.h` + `src/compiler/Semantic.cpp` — semantic/type-checker/overload (xong trước, test pass, đã fix bug `pow2(ivec3)` fail rõ SEM-008).
- `include/tglmt/compiler/ShaderIR.h` — IR core: SourceLocation/Span, Diagnostic, Type, Variable, Function, ShaderStage, GlslProfile, GLSLVersion, ShaderCompileResult, ProgramLinkResult, Compiler interface + `CreateCompiler()` factory.
- CMakeLists.txt: thêm `TGLMT_COMPILER_IR`, `TGLMT_COMPILER_PASSES`, `TGLMT_COMPILER_BACKEND` globs vào `tglmt_objs`.
- **Quy tắc AGENTS.md §2/#6 tuân thủ:** không comment trong source mới (đã strip tất cả `//` và `/* */`).

### Test mới (tất cả PASS)
- `tests/unit/test_lexer.cpp` — **PASS**.
- `tests/unit/test_preprocessor.cpp` — **PASS**.
- `tests/unit/test_parser.cpp` — **PASS**.
- `tests/unit/test_semantic.cpp` — **PASS** (đã fix `pow2(ivec3)` → SEM-008 no viable overload, SEM-009 init type mismatch).
- `tests/regression/test_regression_shaderpack_return_type.cpp` — **PASS**.
- `tests/regression/test_regression_shaderpack_iris_entity.cpp` — **PASS**.
- `tests/regression/test_regression_shaderpack_helper_overload.cpp` — **PASS**.
- `ctest -j8`: **222/222 PASS** (0 fail, 0 skip). Không regression.

### NOT_VERIFIED (chưa làm trong phiên này)
- Chưa chạy trên Apple A11 thật (iPhone 8/X, iOS 16).
- Compiler mới chưa nối vào `glCompileShader`/`glLinkProgram` (vẫn dùng converter cũ `src/gl/glsl_to_msl.cpp` qua GL dispatch). `CreateCompiler()` trả `RealCompiler` nhưng GL lifecycle chưa gọi nó.
- Passes (ConstantFolding, DCE, Canonicalization, LayoutLowering) hiện tại đệm `PassResult::OK` chưa sinh IR thật — cần implement chi tiết.
- Minecraft/Iris shaderpack pixel test chưa chạy trên Metal thật.

### Bước tiếp theo
1. Implement chi tiết passes: ConstantFolding (tính hằng số SSA), DCE (xóa instruction không dùng), Canonicalization (switch→if, for→while), LayoutLowering (assign buffer/texture/sampler slot, location remap).
2. Nối `CreateCompiler()` thật vào `glCompileShader`/`glLinkProgram` (`src/gl/gl_shader.cpp`, `src/gl/gl_program.cpp`), giữ converter cũ làm fallback (D-011).
3. Sửa shaderpack regressions (pow2, iris_Entity, dayBlend) qua pipeline mới + Metal compile thật.
4. Mở rộng test (corpus, differential, pixel) + Minecraft/Iris shaderpack.
5. Tối ưu hiệu năng sau khi đúng (A8 theo benchmark, không trước khi regression đúng).

---

## Session 2026-11-17 — Phase 0 reconnaissance + nền tảng compiler mới + regression tests

### Môi trường và baseline (đã verify)
- macOS 15.7.7 (Darwin 24.6.0), Xcode 26.3 (build 17C529), cmake, clang, xcrun metal có sẵn.
- Nhánh `main`, HEAD `bc528d5`, đồng bộ `origin/main`. Dirty: `AGENTS.md`, `PROGRESS.md`, `TODO.md`; `x.h` untracked.
- Build: `cmake -S . -B build-work -DCMAKE_BUILD_TYPE=Debug -DTGLMT_APPLE_METAL=ON` → OK.
- `ctest -j8` baseline: **215/215 PASS**, thời gian 58.36 sec. Nhãn môi trường `OTHER_GPU`/`REFERENCE_ONLY` (không có thiết bị iOS/A11).
- Xem `docs/audit/BASELINE.md` cho chi tiết toolchain/build/test.

### Tài liệu audit mới (docs/audit/)
- `REPOSITORY_MAP.md` — bản đồ module (include, src/core, src/gl, src/metal, tests, tools, docs).
- `BASELINE.md` — môi trường, branch/HEAD, build, ctest baseline, trạng thái kiến trúc, ISS-001..ISS-004, NOT_VERIFIED.
- `OPEN_ISSUES.md` — 17 issue (P0×4, P1×6, P2×5, P3×1) với ID, severity, file/symbol, bằng chứng, cách tái hiện, ảnh hưởng, nguyên nhân gốc, test cần-add, trạng thái. ISS-001 là nguyên nhân gốc chung (string rewriter không AST/type system).
- `FEATURE_INVENTORY.md` — ma trận OpenGL 1.0–4.6 × Core/Compat từ `data/version_inventory.json` (1048 lệnh: Core 657, Compat 1048), trạng thái nhóm chức năng, GLSL version matrix, extension.

### Kiến trúc compiler mới (ADR, docs/compiler/ADR/)
- `ADR-001-glsl-frontend.md` — chọn custom AST frontend + typed IR + MSL backend (không glslang/SPIR-V làm đường chính), lý do A1/A2, GLSL desktop vs Vulkan semantic, migration giữ converter cũ làm fallback (D-011).
- `ADR-002-primary-ir.md` — typed IR nội bộ làm primary IR, SPIR-V chỉ cross-check/tùy chọn.
- `ADR-003-msl-backend.md` — MSL backend riêng từ IR nội bộ, SPIRV-Cross chỉ cross-check.
- `ADR-004-resource-binding-abi.md` — mapping GL location/binding → Metal slot (attribute, varying, fragment output, UBO/SSBO/image/atomic/sampler).
- `ADR-005-double-int64.md` — double/int64 UNSUPPORTED trong shader compile, fail rõ không silent cast.
- `ADR-006-geometry-tessellation-emulation.md` — GS compute-kernel emulation (giữ D-008), gap chưa hỗ trợ fail rõ tại link.

### Mã nguồn compiler mới (src/compiler/, include/tglmt/compiler/)
- `include/tglmt/compiler/ShaderIR.h` — IR core: SourceLocation/Span, Diagnostic, Type, Variable, Function, ShaderStage, GlslProfile, GLSLVersion, ShaderCompileResult, ProgramLinkResult, Compiler interface + `CreateCompiler()` factory.
- `include/tglmt/compiler/Lexer.h` + `src/compiler/Lexer.cpp` — lexer GLSL với source location (file/line/column/offset), từ khóa GLSL + built-in gl_*, numeric literal (int/uint/float/double/hex), comment (line/block), chuỗi, EOF, lỗi lex.
- `src/compiler/Compiler.cpp` — `CreateCompiler()` trả `StubCompiler` (lỗi trung thực `TGLMT-COMPILER-0001/0002`, không silent success) làm integration point trong giai đoạn migration.
- CMakeLists.txt: thêm `file(GLOB TGLMT_COMPILER src/compiler/*.cpp)` vào `tglmt_objs`.

### Test mới (tất cả PASS, ctest 219/219)
- `tests/unit/test_lexer.cpp` — tokenization, ident/keyword/punctuation, numeric literal, comment bỏ qua, unterminated string lỗi, source location, EOF. **PASS**.
- `tests/regression/test_regression_shaderpack_return_type.cpp` — pow2 overload (vec3 → float3, int literal → int). **PASS**.
- `tests/regression/test_regression_shaderpack_iris_entity.cpp` — iris_Entity active attribute, location, forceUnsignedAttr (uint class), MSL TGLMT_VIn có field. **PASS**.
- `tests/regression/test_regression_shaderpack_helper_overload.cpp` — dayBlend 3-param OK, 2-param overload OK, 1-param fail rõ arity. **PASS**.
- `ctest -j8`: **219/219 PASS** (215 cũ + 4 mới), 0 fail, 0 skip. Không regression.

### NOT_VERIFIED (chưa làm trong phiên này)
- Chưa chạy trên Apple A11 thật (iPhone 8/X, iOS 16).
- Compiler mới cònStub: frontend (preprocessor/parser/AST), semantic/type-checker, passes, IR verifier, MSL backend chưa triển khai.
- glCompileShader/glLinkProgram vẫn dùng converter cũ (`src/gl/glsl_to_msl.cpp`).
- Minecraft/Iris shaderpack pixel test chưa chạy trên Metal thật.

### Bước tiếp theo (Milestone B/C)
1. Triển khai preprocessor + parser + AST (`src/compiler/Preprocessor.*`, `AST.*`).
2. Semantic analysis / type-checker / overload resolver (`src/compiler/Semantic.*`).
3. Typed IR + verifier + passes (`src/compiler/ir/`, `src/compiler/passes/`).
4. MSL backend (`src/compiler/backend/metal/`) + compile bằng `xcrun metal -c`.
5. Nối `CreateCompiler()` thật vào `glCompileShader`/`glLinkProgram` (`src/gl/gl_shader.cpp`, `src/gl/gl_program.cpp`).
6. Audit OpenGL API 1.0–4.6 + version/profile/capability consistency (ISS-006..ISS-016).

---

### Kết luận từ log người dùng

- `latestlog 2.txt:596-597`: context tạo thành công, backend `apple`; Minecraft
  chạy và render. Dòng 607 báo chưa chọn pack ở thời điểm khởi động, nhưng sau đó
  log ghi người dùng chọn shaderpack và Iris bắt đầu tạo pipeline.
- `latestlog 2.txt:1957`: `ComplementaryReimagined_r5.9.3` bị Metal từ chối MSL:
  hàm trả `int` nhưng `return pow2(x) * float3(x)` trả `float3`. Đây là lỗi output
  MSL đã xác nhận. Chưa có source GLSL gốc nên chưa xác định được chính xác pass
  nào làm sai hoặc input shader có hợp lệ không.
- `latestlog 2.txt:2294` và `2812`: các pack BSL/MakeUp gặp MSL gọi
  `_in.iris_Entity` trong khi struct `TGLMT_VIn` không khai báo field đó. Lỗi
  stage input không nhất quán đã xác nhận; source pack để tái hiện chính xác chưa
  có trong repo.
- `latestlog 2.txt:2508`: `E-LITE` bị converter từ chối với
  `helper dayBlend sai arity (co 3)`. Sinh từ helper-call analysis của TGLMT;
  chưa kết luận là false positive khi chưa có source sau preprocess.
- Việc thêm `gl*` API không sửa các lỗi trên: `src/gl/gl_shader.cpp:89-93` gọi
  converter text và đặt compile status theo kết quả đó; `src/gl/gl_program.cpp:1691-1704`
  cùng `src/metal/AppleMetalBridge.mm:1783-1802` mới gọi compiler Metal lúc link.
  Converter hiện phân tích helper arity (`src/gl/glsl_to_msl.cpp:7486-7490`,
  `7736-7740`) và lọc input bằng quét text (`11500-11573`) trước khi sinh
  `TGLMT_VIn` (`12234-12241`). API inventory do đó không đo được độ đúng GLSL.
- `docs/GLSL_460_COMPILER.md` mô tả converter dạng rewrite text, không có AST/type
  system; log thực tế xác nhận rủi ro đó. Test curated `test_glsl_coverage` không
  thay thế shaderpack corpus hay kiểm chứng pixel; GS được test ở harness riêng.

### Thay đổi tài liệu

- `AGENTS.md`: thêm yêu cầu riêng cho đúng semantics shader, regression trước/sau
  fix, đo build và thời gian shader runtime; `wc -l` xác nhận 175 dòng (≤200).
- `docs/prompts/TGLMT_GLSL_SHADER_RELIABILITY.md`: prompt có kiến trúc hiện tại,
  lỗi quan sát được, hướng thiết kế frontend nội bộ, test gates, đo lường và tiêu
  chí không tuyên bố quá bằng chứng.
- `TODO.md`: thêm ba lỗi shaderpack và công việc tái hiện/sửa còn mở.

### Kiểm chứng thực tế

- Build target `test_glsl_coverage`: `/usr/bin/time -p` báo `real 82.17` giây;
  CMake regenerate và biên dịch lại dependencies trong build directory có sẵn.
  Đây là baseline build target của phiên này, không phải so sánh trước/sau tối ưu.
- Chạy `build-work/test_glsl_coverage`: output thật `324/324 GLSL feature hoat dong
  (4 N/A - xem test_geometry_emulation)`. Đây là curated feature probe, không phải
  bằng chứng 100% GLSL hay bằng chứng các pack trong log đã sửa.
- Test ID `test_glsl_coverage`: PASS.
- Bộ CTest `glsl|shader|converter`: sau khi cho phép Metal compiler ghi module
  cache ngoài sandbox, output thật `100% tests passed out of 19`, total 54.89 sec.
  Test ID trong bộ: 19 mục, tất cả PASS. Lần chạy sandbox đầu tiên bị chặn ghi
  `~/.cache/clang`, không phải kết quả compiler shader; đã rerun được phép.
- Không sửa source compiler trong phiên này; không có regression test mới cho ba
  lỗi trên. Shaderpack compile/render sau fix và hành vi A11 hiện
  `NOT_VERIFIED` vì chưa có source pack trong repo và chưa build/cài bản fix.

### Bước tiếp theo

1. Lấy source shader gốc hoặc tạo minimal reproduction cho từng lỗi; thêm tests
   trước khi đụng `glsl_to_msl.cpp`/linker/backend.
2. Sửa pha gây lỗi, xác nhận test đỏ trước và xanh sau, chạy lại shader suite.
3. Đo cùng build/corpus trước-sau và kiểm tra pixel/render trên A11; cập nhật
   `docs/GLSL_460_COMPILER.md` cùng ma trận coverage từ kết quả sinh tự động.

---

## Session 2026-12-14 (phiên 17, phần 1) — Harness MC 1.21.11 trên Mac: crash mip-chain 16×16/6-level + 2 lỗ hổng atlas (wasRT-promote, wildcard-clear); IPA fix7

### Harness 1.21.11 (OTHER_GPU, máy Intel này)
- Assets index 29 tải đủ (4591 objects, 0 lỗi) về `~/Library/Application Support/minecraft/assets` (giữ nguyên).
- Natives phải lấy từ `versions/Fabric 1.21.11/natives` (LWJGL 3.3.3-**snapshot**; stage cũ 3.3.3 release crash `je_free_sized` missing) + shim glfw/tglmt cũ → `/tmp/mc-run/stage12111/`. Bẫy: interposer dlopen đường dẫn cứng `/tmp/mc-run/natives-stage/libtglmt.dylib` — phải set `TGLMT_DYLIB=<stage>/libtglmt.dylib` nếu không rebuild bao nhiêu cũng chạy bản cũ (đã mất 3 vòng diag vì việc này).
- Driver điều khiển: ApiBridge bản 1.21.11 (clone `/tmp/api12111`, detached `20fa73d`, JDK21 `./gradlew build` PASS) + endpoint tự thêm `GET /api/client/screenshot` (port từ 26.2, `getMainRenderTarget()` + `NativeImage.getPixel`, màu không tráo R/B — kiểm chứng bằng ảnh thật) và `GET/POST /api/client/shaderpack` (ghi `iris.properties` giữ nguyên khóa khác + `Iris.reload()` qua reflection, thiếu Iris trả 400). Tài liệu driver: `/tmp/mc-run/drive12111.py` (chạy 1 instance, tự dọn mods đã stage).
- World test tự tạo `TGLMT Water` (copy superflat "New World", thêm 3 lớp `minecraft:water` vào preset → đại dương phẳng, trong `saves/`, tái tạo được bằng cách xoá thư mục).

### Crash chặn đứng mọi lần chạy 1.21.11 trên Mac (đã sửa)
- Triệu chứng: abort lúc tạo blocks atlas — `MTLTextureDescriptor requests 6 mipmap levels, but the dimensions (16, 16, 1) can only support a maximum of 5`.
- Gốc: MC định nghĩa TexImage2D level 0..5 cho texture 16×16 (level 5 dims clamp 1×1 — GL hợp lệ). `PromoteGpuMipChain` (`src/gl/gl_texture.cpp:697`) truyền thẳng `levels=6` xuống `newTextureLevels(16,16,6)` (`src/metal/AppleMetalBridge.mm:2699`), bridge gán `mipmapLevelCount = levels` không clamp → Metal validation abort cả process.
- Fix: clamp `levels` theo `floor(log2(maxDim))+1` ở cả 5 site tạo texture có levels trong bridge (`newTextureLevels`, `newCubeTextureLevels`, `newTexture2DArrayLevels`, `newTexture3DLevels`, `newCompressedTexture`).
- Test hồi quy `test_mipchain_clamp_apple`: FAIL (abort 134) trước fix → PASS sau (lod4 = xanh dương lv4 `(0,0,255,255)`, FBO attach lv4 vẽ trắng OK, `glTexStorage2D(16×16,6)` vẫn `GL_INVALID_VALUE`). `OTHER_GPU`.

### Hai lỗ hổng atlas liên quan nước nhấp nháy (đã sửa, test FAIL→PASS)
Cả hai do subagent soi cấu trúc phát hiện + test pixel tái hiện đúng cơ chế, không phải đoán:
- **A. `wasRT` chặn promote**: `PromoteGpuMipChain` + caller TexImage2D level>0 đều return khi `wasRT` → texture đã attach làm RT (animate mipView của MC) rồi mới upload mip bằng CPU thì GPU thiếu level, sampler LOD cao clamp về level 0. Fix: bỏ `wasRT` khỏi guard ở `src/gl/gl_texture.cpp` (promote tự `FlushPendingEncoder`+`FlushAllTextureStaging` và xoá levelViews sau swap; FBO giữ id+level nên tự wrap lại). Chưa sửa các bản Cube/3D/Array tương tự (ngoài đường atlas 2D) — ghi TODO.
- **B. Wildcard deferred-clear ăn vào FBO atlas**: Resize/BeginFrame đặt `applePendingClear` với `appleClearFBO=0xFFFFFFFF` (wildcard) và `deferApplies` (`src/gl/gl_apple_draw.cpp:3057` + `pendingClearBlocksReuse` :2932) áp nó lên MỌI FBO → draw đầu tiên sau resize nếu là animate-atlas sẽ `LoadOp::Clear` toàn mip level bằng clearColor hiện tại, trong khi animate chỉ vẽ lại tile động ⇒ tile tĩnh bị xoá theo LOD/thời điểm. Fix: wildcard chỉ còn áp dụng cho default FBO (`curDrawFBO==0`); sai đích giữ pending. Test `test_water_holes_apple`: trước fix A lod1=(0,0,255) xanh dương + B tile tĩnh=(255,0,255) magenta; sau fix A=(0,255,0,255) xanh lá, B giữ xanh lá. PASS, `OTHER_GPU`.
- Kiểm chứng liên quan 16/16 PASS trên Mac (`OTHER_GPU`): water_holes, mipchain_clamp, atlas_animate_mip, atlas_cpu_repack, water_translucent, deferred_clear_fbo, legacy150_tint, legacy150_mcsetup, mip_storage, mc_mipmap, mc_mipmap_views, get_texture_mip, legacy_mip, pool_stamp_texture_guard, ring_rebind, ring_guard.
- Đối chứng GL thật (cùng máy, không TGLMT): renderer vanilla — mặt nước/fog wedge ở pitch 35/80 GIỐNG hệt TGLMT (đĩa tối là fog vanilla đúng, không phải bug TGLMT); chuỗi tp liên tiếp 8 shot: diff liên tiếp TGLMT ≤ GL thật ở hầu hết bước ⇒ không tái hiện được flicker ở đường vanilla trên Mac. Với Iris+Sodium+Complementary: GL thật **GPU hang** trên Intel (không có reference — `NOT_VERIFIED`); TGLMT chạy, lộ 2 lỗi hẹp (ghi ở TODO): pipeline `iris_Entity` uint4 đọc bằng Float3 (chỉ 2 prog sky) và `frameCounter` INT/FLOAT (khả năng lệch version pack/Iris, chưa kết luận là lỗi TGLMT).

### Artifact + trạng thái
- iOS Release arm64 minos 16.0, 2307 symbol `gl*`, 0 symbol spirv/glslang. dylib sha256 `a140d36e…` (9.625.512 byte) → IPA **`Witch-0.0.6-ios-tglmt-fix7.ipa`** (302.010.428 byte, 759 entries, entry đúng hash, testzip sạch, không `.DS_Store`). **Chưa nhãn `A11_DEVICE`** — chờ user cài fix7 xác nhận nước trên iPhone (fix6 tint cũng chưa có nhãn A11).
- MC 1.21.11 vanilla qua TGLMT trên Mac: chạy tới in-world, pxgrid src==def, không assertion sau fix (driver `/tmp/mc-run/drive-fix7check.log`).
- Nhiệm vụ 2 (10 shaderpack) làm tiếp ngay sau commit này trong cùng phiên 17.

### Bước tiếp
1. User cài fix7 → kiểm tra nước 1.21.11 (vanilla + Iris) còn chớp không, gửi log/ảnh. Nếu còn: hai ứng viên còn lại là (i) nội dung mip≥1 của tile động qua đường FBO-attach (đã khoanh bằng diag ở phiên này một phần), (ii) đường Sodium/Iris riêng (iris_Entity/frameCounter ở TODO).
2. ChunkVisibility/UseRgss của terrain vẫn chưa có số above-water sạch (budget ubodump cháy ở frame đầu dưới nước) — cân nhắc dedupe theo giá trị đổi khi soi tiếp.

---

## Session 2026-12-15 (phiên 18) — Mây cắt hình thoi khi nhìn lên: khung texture-buffer phải là 4096 + unmap không tăng contentGen; IPA fix9

- User báo fix8 trên iOS: nhìn lên mây bị cắt hình thoi (`IMG_3784.png` — vòng thoi đồng tâm trên nền đen), kelp vệt ngang (`IMG_3789.png`); gợi ý tái hiện bằng map trống xuống sâu nhìn lên.
- Harness Mac dựng lại sau khi `/tmp` bị xoá (`OTHER_GPU`): driver `/tmp/mc-run/drive12111.py`, stage `/tmp/mc-run/stage12111`. World `TGLMT Void` tự chế bằng sửa `level.dat` (NBT editor `/tmp/mc-run/make_void.py` + `make_flat1.py`, không commit) — **world này bẩn**: chứa vật thể đĩa lạ + item entity méo lưu trong dữ liệu copy, render **giống hệt pixel-for-pixel ở cả REFERENCE lẫn TGLMT** tại nhiều điểm (kể cả nhiễu "bedrock" ở y=-60) ⇒ không dùng world tự chế để kết luận; burst ngay sau teleport chỉ bắt được lúc client đang lerp xoay/load chunk.
- Đọc code vanilla 1.21.11 thật (CFR decompile vào `/tmp/lr`, không commit): `hnv.java` = CloudRenderer mới — mây là **một draw indexed** đọc `isamplerBuffer CloudFaces` (3 byte/face, điền theo vòng tròn bán kính từ `cloudRange`), shader `rendertype_clouds.vsh` dùng `texelFetch`. Không còn VBO theo section như bản cũ.
- **Gốc 1 — khung texture-buffer sai W**: dump MSL kiểm chứng SPIRV-Cross phát `texture2d<int>` + helper `spvTexelBufferCoord(i)=(i%4096, i/4096)`, nhưng `BindBufTex` (`src/gl/gl_readpixels_dsa.cpp`) đóng khung `W=min(n,16384)` ⇒ texel index ≥4096 đọc sai hàng; buffer mây thực tế 710178 byte (`cloudRange=128` → 171 ô) nên mặt mây ở bán kính lớn đọc sai/0 → vòng thoi. Fix: `kMaxW` 16384→4096 (log MC sau fix: `samp CloudFaces tex=… 4096x174` đúng khung SPIRV-Cross). Converter cũ đọc theo `get_width()` động nên không ảnh hưởng.
- **Gốc 2 — unmap không hết hạn cache**: `glUnmapBuffer`/`glUnmapNamedBuffer` (`src/gl/gl_buffer.cpp`) không tăng `contentGen` trong khi mọi đường ghi khác đều tăng (kể cả `FlushBufferStaging` cũng return sớm không tăng khi không có range staged) ⇒ cache `glTexBuffer` giữ dữ liệu lần đầu dù Blaze3D map-ghi lại mỗi lần regenerate mây. Fix: tăng `contentGen` ở cả hai unmap. Phụ: `glNamedBufferData` thiếu `storageFlags` như `glBufferData` ⇒ `glMapNamedBufferRange` bị `0x0502` oan — đã bổ sung.
- Test mới (FAIL trước → PASS sau, `OTHER_GPU`): `tests/integration/test_texbuffer_unmap_apple.cpp` (ca B map/unmap bound + ca D named: trước fix đọc đỏ cũ, sau fix đúng xanh lá; ca A/A0/A2/C đối chứng upload đầu/FS-fetch/SubData) và `tests/integration/test_texbuffer_metal_apple.cpp` (upload→read()/sample() tầng Metal cho R8Sint/R8Uint/R32Sint — lưu ý byte 255 theo int8 là −1 nên ca R8Sint dùng 127). 12 test liên quan PASS: mc_namedbuffer, buffer_dsa_p5, buffer_storage_flags, ring_guard, ring_rebind, sodium_vertex, sodium_fulldraw, texel_fetch, water_holes, mipchain_clamp, water_translucent, mc_copytobuffer_real.
- MC harness sau fix: log xác nhận khung `4096x174`; REFERENCE vs TGLMT giống hệt ở các điểm đã thử trong world tự chế (artifact dữ liệu world, không phải hồi quy); mây vắng ở surface vanilla là fog vanilla (`FogCloudsEnd`) giống cả hai engine — không dùng làm tiêu chí. **Chưa nhãn `A11_DEVICE`** cho mây: chờ user cài fix9 nhìn lên trời.
- **Nước iOS vẫn chớp (báo cáo fix8): chưa tái hiện được trên Mac** (REFERENCE ≡ TGLMT ở mọi điểm đã thử sau fix7) — fix9 này nhắm đường texture-buffer (mây/kelp fetch), chưa khẳng định chữa nước; cần log/ảnh máy thật sau fix9 tại đoạn chớp để khoanh tiếp.
- Artifact: dylib iOS arm64 minos 16.0 sha256 `7258cc5e…` (10.297.264 byte), 2307 symbol `gl*`, 0 symbol thư viện spirv_cross/glslang → IPA **`Witch-0.0.6-ios-tglmt-fix9.ipa`** (302.265.628 byte, 766 entries, entry đúng hash, testzip sạch) trong artifacts launcher; `Payload/Witch.app/Frameworks/libtglmt.dylib` trên đĩa đã thay bản mới. **Chưa nhãn `A11_DEVICE`**.

### Bước tiếp
1. User cài fix9 → nhìn lên trời (mây còn cắt hình thoi không), xuống nước/nổi lên (còn chớp không), gửi log/ảnh giống `IMG_3784/3785/3786/3789` để đối chiếu.
2. Nếu mây hết mà nước còn chớp: khoanh theo log máy thật tại đúng frame chớp (điểm đã liệt kê ở phiên 17 phần 3).

---

## Session 2026-12-15 (phiên 20) — fix10 vẫn chớp (kể cả Vanilla): sửa đợt gen-stamp R3/R4 + contentGen cho Clear/persistent-map; IPA fix11

- User báo fix10 vẫn lỗi (ảnh `IMG_3829/3830/3831`: nhìn xuống bờ, mặt nước flip nhạt↔xanh đậm theo vùng chữ nhật từng giây; log `latestlog.txt` + log Vanilla `latestlog 2.txt` — Vanilla không Sodium/Iris cũng bị). F3 trên máy thật đúng: `DuyAnh662, Za_d626, Apple GPU A11, Metal 4, iOS 16.7.16` / `OpenGL 4.6 TLGMT, build 152.793c1f4+dirty`.
- Đối chứng Mac (`OTHER_GPU`): cùng góc nhìn với GL thật (world bờ tuyết, `/tp 0 90 0 0 55`), TGLMT trước fix lệch đúng 1 mặt khối nước ở giữa (nhạt, GL thật xanh đậm; diff tập trung 20.7%/10.2% ở 2 ô giữa) — sau fix11 mặt này xanh đậm khớp GL thật. Burst tĩnh 60 frame trên Mac không flip (Managed+Intel che race kiểu Shared/A11 như user nhận xét) ⇒ phán quyết cuối vẫn chờ `A11_DEVICE`.
- Fix đợt này (test `test_stale_gen_apple` mới, ca A–D FAIL trước → PASS sau; ca F khoá hành vi R4):
  - **R3a** slot pool xoay trong `FlushBufferStaging` đóng dấu dự đoán nhưng không vào `pendingPoolStamps` → không restamp được gen thật (`src/gl/gl_buffer.cpp:308`).
  - **R3b** fallback restamp trong `FlushPendingEncoder` đóng dấu gen hiện tại + xoá list kể cả khi batch chưa commit được (stamp nhỏ hơn gen thật, không ai sửa lại) — nay chỉ đóng dấu khi batch/own-CB thật sự commit trong lượt flush, ngược lại giữ pending cho observer (`src/core/Context.cpp` FlushPendingEncoder).
  - **R3c** `NoteRingRef` thiếu ở ring bind drawIndex/bufferSizes (`src/gl/gl_apple_draw.cpp:4233` + bản bufferSizes).
  - **contentGen**: `glClearBufferData`/`glClearNamedBufferData` và `glFlushMappedBufferRange` (persistent-map) không tăng gen → cache theo gen (expanded/index-rewrite/TexBuffer) dùng lại dữ liệu cũ (`src/gl/gl_buffer.cpp` ClearBufferData/Named + FlushMappedRangeImpl); compute ghi SSBO cũng bump khi flush (`src/core/Context.cpp` FlushPendingCompute).
  - **R4** `contentUndefined` toàn cục → mặt nạ theo level (`include/tglmt/Context.h:188`, setter `gl_texture.cpp` InvalidateTex + `gl_framebuffer.cpp` MarkInvalidate theo level của slot, consumer `src/gl/gl_apple_draw.cpp:3135` theo `colLevels[s]`/`curDepthLevel`): invalidate level 1 không còn DontCare hoá level 0 trên TBDR.
- Kiểm chứng: `test_stale_gen_apple` PASS; 15 test liên quan (hazard, water_holes, atlas_animate, pool_stamp, ring_guard/rebind, compute_stamp, texbuffer_unmap, water_translucent, deferred_clear, legacy150_tint, sodium_chunk, f3_strings, core_registry) PASS (`OTHER_GPU`). MC harness Mac với dylib mới: tới in-world, mặt khối giữa khớp GL thật.
- Artifact: dylib iOS `4e6d7a3e…` → IPA **`Witch-0.0.6-ios-tglmt-fix11.ipa`** (759 entries, testzip sạch) ở artifacts launcher. **Chưa nhãn `A11_DEVICE`** — chờ user cài fix11 nhìn xuống bờ + xuống nước, gửi log/ảnh nếu còn flip (khi đó cần diag mới tại đúng đoạn flip; ứng viên còn lại: sampler-array bind lặp phần tử — không thuộc đường này).

### Bước tiếp
1. User cài fix11: đứng yên nhìn xuống mặt nước ở bờ (giống `IMG_3829–3831`) vài chục giây + xuống dưới nước nhìn kelp; chụp/gửi log nếu còn flip.
2. Nếu hết: chốt `A11_DEVICE` cho nước vanilla; nếu còn: đọc ubodump ChunkSection cùng frame flip trong log mới để khoanh tiếp.

---

## Session 2026-12-15 (phiên 21) — fix11 vẫn chớp (kể cả Vanilla): thêm diag bắt flip, IPA fix12-diag

- User xác nhận fix11 vẫn lỗi cũ (ảnh `IMG_3833/3836`, log Vanilla frame=3000). Đối chứng Mac (`OTHER_GPU`): burst tĩnh kể cả FIF=256 không tái hiện flip; macOS cấm Shared texture nên race kiểu iOS không dựng được trên Mac. Các ứng viên đã sửa ở fix10/fix11 đều là lỗ hổng có thật nhưng không phải (hoặc không phải duy nhất) nguyên nhân còn lại.
- Đợt này KHÔNG sửa hành vi — thêm diag có chủ đích để lần chạy sau phân biệt khâu lệch: (1) `ubodump` nay dump cả block ChunkSection (vài draw đầu/frame, thêm `org=(x,y,z)` origin ivec3 đầu block) — trước đây budget chỉ có Fog/Globals nên ChunkSection không bao giờ được dump; (2) dòng `sampnew` mỗi khi tạo sampler MỚI cho texture nhiều level, kèm `lodMin/lodMax/noMip/minFilter/gpuLv/texLv/frame` (`src/gl/gl_apple_draw.cpp` SamplerForUnit + uploadBlock diag). Nếu origin flip sai ở camera tĩnh → UBO path; nếu origin ổn định mà sampler mới xuất hiện với lod lạ → sampler/LOD path; cả hai ổn định → atlas content/đường khác.
- Artifact: IPA **`Witch-0.0.6-ios-tglmt-fix12.ipa`** (dylib `582fe428…`, 759 entries, testzip sạch) ở artifacts launcher. Chờ user: Vanilla (tắt Sodium/Iris), đứng yên nhìn xuống mặt nước ở bờ ~60 giây, chụp ảnh lúc flip + ghi giờ máy, gửi `latestlog.txt` mới. **Chưa nhãn `A11_DEVICE`** cho bất kỳ fix nào của đợt nước.
- Câu hỏi kèm theo cho user: giá trị Video Settings → Mipmaps đang để bao nhiêu (atlas 1 hay nhiều level liên quan trực tiếp tới LOD).

### Bước tiếp
1. Nhận log fix12: đối chiếu `org=` của ChunkSection theo frame + các dòng `sampnew` quanh thời điểm flip → khoanh khâu lệch, viết test FAIL→PASS tương ứng rồi mới sửa hành vi.
2. Nếu cả hai ổn định: chuyển sang readback hash atlas theo mip level (diag đợt 2).

---

## Session 2026-12-17 (phiên 35) — Tìm ra gốc lỗi nước/kelp biến mất trên A11: CPU upload Shared (replaceRegion) chạy trước CB promote mip-chain đang bay; tái hiện FAIL→PASS trên macOS

- Log/video fix24 cho thấy 8 cặp frame texture 16×16 `fmt=0x8058 gpu=1 lv=2 gpunz=0/256` (frame1/frame2 đều `gpunz=0`, `px0=none+gpu00000000`), sampler `CurrentSprite` min=0x2702 (mipmap) — đúng atlas animation của **Minecraft 1.21.11** (không phải 26.1.2). Đã tải `client.jar` 1.21.11, trích shader `animate_sprite*.vsh/fsh`, `animation_sprite.glsl`; đọc `ilk.java:229` `createAnimationState`: `createTexture(..., byMipLevel.length + 1)` ⇒ frame texture `lv=2` (level0 có data qua `glTexSubImage2D`, level1 NULL cấp qua `PromoteGpuMipChain`).
- **Gốc lỗi**: `PromoteGpuMipChain` (`src/gl/gl_texture.cpp:691`) tạo texture 2 level mới rồi `blitCopy` cũ→mới (`AppleMetalBridge::blitTex`/`blitCopySlices`) commit CB async **không wait**. Sau đó `glTexSubImage2D` level0 stage; lúc flush, nhánh **Shared storage (iOS/A11)** của `uploadTexBytes` ghi thẳng CPU `replaceRegion` — không xếp hàng trên MTLCommandQueue. CB promote blit thực thi sau, copy level0 cũ (zero) đè lên dữ liệu vừa upload ⇒ toàn bộ frame texture zero ⇒ `animate_sprite_blit` ghi alpha 0 vào atlas vùng water/kelp ⇒ nước/kelp biến mất. Trên macOS đường Managed đi qua staging buffer + blit trên cùng serial queue nên đúng thứ tự ⇒ Mac PASS.
- **Sửa** (`src/metal/AppleMetalBridge.mm`):
  - `AppleTexture` thêm `noteGpuWrite(id<MTLCommandBuffer>)` / `waitPendingGpuWrite()` (giữ CB ghi GPU gần nhất trên wrapper; wait chỉ khi CB chưa completed).
  - `blitTex` nhận `AppleTexture* dstOwner` (mặc định nullptr); sau commit gọi `dstOwner->noteGpuWrite(cb)`. `blitCopy` truyền `b`; `blitFromTarget` (resolve→dst) truyền `b`; `blitCopySlices` gọi `b->noteGpuWrite(cb)`.
  - `uploadTexBytes` nhận `AppleTexture* owner = nullptr`; nhánh Shared sau `if (flushedClr) wait` gọi `if (owner) owner->waitPendingGpuWrite()` trước `replaceRegion` (chờ đúng CB promote/blit đã ghi vào texture đó, không chặn toàn queue). Các call site truyền `a` (owner) / `t.get()`.
  - Thêm hook test `TGLMT_APPLE_STORAGE_SHARED=1` trong `DefaultTextureStorage()` để ép Shared storage trên macOS (đã kiểm chứng Metal Intel hỗ trợ Shared texture) — tái hiện đúng đường iOS.
- **Test mới** `tests/integration/test_mc12111_atlas_anim_apple.cpp`: dựng lại chuỗi 1.21.11 (strip 16×64 frame0 đỏ/frame1 lục/frame2 lam/frame3 trắng; frame texture 16×16 `lv=2` với level0 NULL + level1 NULL kích hoạt Promote, `glPixelStorei` ROW_LENGTH=16/SKIP_PIXELS=fx*16/SKIP_ROWS=fy*16; atlas 64×64; sampler mipmap; UBO 144B `SpriteAnimationInfo`; shader blit/interpolate). Thêm backlog 600 `glBlitFramebuffer` 1024×1024 vào 2 target (cùng queue, chưa chờ) trước khi tạo frame texture để đảm bảo CB promote blit chạy sau CPU upload.
- **Bằng chứng FAIL→PASS** (build-mac-tglmt Release, `TGLMT_APPLE_METAL=ON`, `OTHER_GPU` Mac Intel UHD 630):
  - Mô phỏng code cũ (bỏ wait): `test_mc12111_atlas_anim_apple` **FAIL** — `[blit] atlas=(0,0,0,0) frameTex gpunz=0/256`, `[preflush] gpunz=0/256`, `[frame2] gpunz=0/256`, `[interp] atlas=(0,0,0,0)`, `[atlas-probe] gpunz=0/4096` (khớp log A11 `gpunz=0/256`).
  - Với fix: **PASS** — `[blit] atlas=(0,255,0,255) frameTex gpunz=256/256 px0=(0,255,0,255)`, `[preflush] gpunz=256/256`, `[frame2] gpunz=256/256`, `[interp] atlas=(0,255,0,255)`, `[atlas-probe] gpunz=4096/4096`.
  - Regression liên quan (Mac): `test_atlas_animate_mip_apple`, `test_atlas_hazard_apple`, `test_mc_mipmap_views_apple`, `test_mc_texupload_apple`, `test_stale_gen_apple` **PASS** (6/6 gồm test mới).
- **Artifact fix26** (gồm fix25 + fix promote-race): iOS Release arm64 minos 16.0 sdk 26.2, 2307 symbol `gl*`, dylib sha256 `e4f0d489…` (10.318.752 byte) → IPA **`Witch-0.0.6-ios-tglmt-fix26.ipa`** (302.771.579 byte, 759 entries, `unzip -tq` sạch, không `.DS_Store`, entry `Frameworks/libtglmt.dylib` đúng sha256, mode 755) tại `Angel-Aura-Amethyst-iOS/Angel-Aura-Amethyst-iOS/artifacts/`; đã thay bản trong `Payload/Witch.app/Frameworks/libtglmt.dylib`.
- **NOT_VERIFIED**: fix mới chỉ chứng minh trên Mac (Shared-hook) + code path iOS; **chưa chạy trên A11 thật**. Cần user cài fix26, test vùng nước/kelp ~30–60s, quay video ngắn + gửi log nếu còn lỗi (chú ý fix25 làm chậm khi DiagOn).

### Bước tiếp
1. Chờ kết quả fix26 trên A11: hết mất nước/kelp ⇒ xác nhận root cause + nhãn `A11_DEVICE`; còn ⇒ đọc tiếp (mip filter 2 level, sampler swizzle, hoặc kết quả fix25 pipeline cache).
2. Commit toàn bộ (phiên 19–35) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 34) — Đọc video/log fix24: đen/chớp VẪN CÒN khi tắt texprobe ⇒ texprobe vô tội; fix25 thí nghiệm tắt pipeline cache

- Video fix24 (48.7s; user teleport tới (579.5,104,-578.5), quay từ trên cao): đảo/terrain **đen kéo dài** mọi frame mẫu + vệt kelp ở ~10s, không thấy frame nước. Log (39,333 dòng, texprobe=0 đúng thiết kế): vtxscan/colscan sạch. ⇒ **Loại trừ texprobe** (cùng lớp lỗi fix15 nhưng không phải phần còn lại).
- Đọc code đối chiếu: `EndPendingEncoderOnly` reset shadow khá đầy đủ (chỉ sót `pendingPolyOffValid` — không gây đen); PipelineKey/identity (serial thật) đầy đủ field so với PipelineOpts.
- Fix25 (thí nghiệm, DiagOn): bỏ qua `pipeCache` — tạo pipeline mới mỗi draw. FPS sẽ tụt mạnh (PSO compile mỗi draw) nhưng đủ để quan sát 30–60s. Hết chớp ⇒ cache key/identity sai; còn ⇒ loại trừ cache, chuyển sang texture/sampler bind hoặc FS.
- Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix25.ipa`** (dylib `7266cdf6…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix25 ~30–60s (chấp nhận chậm): quay video ngắn, báo chớp/đen còn hay hết.

### Bước tiếp
1. Theo kết quả fix25: hết ⇒ mổ PipelineKey/identity tìm field thiếu; còn ⇒ thí nghiệm tắt texture/sampler binding reuse hoặc đào FS của translucent.
2. Commit toàn bộ (phiên 19–34) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 33) — Đọc video/log fix23: chớp VẪN CÒN khi bỏ ring-copy ⇒ ring path vô tội; fix24 thí nghiệm tắt texprobe (flush+wait giữa frame)

- Video fix23 (35s): nước ↔ khô/đen xen kẽ rõ (f0001 nước → f0011–31 khô → f0041 nước → f0051–61 khô) ⇒ **loại trừ đường RingUpload/memo UBO**. Log fix23 (35,938 dòng): vtxscan/colscan/uv2scan 29 dòng đều sạch, texprobe 42 lành, counters bình thường.
- Đọc lại encoder: mọi lớp dữ liệu/state đã được đo sạch ở các vòng trước. Điểm bất thường còn sót duy nhất trong luồng render: `texprobe` gọi `FlushPendingEncoder+CommitAndWait` **giữa chuỗi draw** mỗi 120 frame — cùng lớp lỗi đã gây họa ở fix15 (khi đặt sau encode làm nước tàng hình), nay đặt trước encoder nhưng vẫn cắt đôi chuỗi encoder và có thể làm lệch các gen-stamp dự đoán (`cbCommitted+1`) cho ring/pool ⇒ các draw sau probe dùng region cũ ⇒ đen/vệt theo từng đợt.
- Fix24 (thí nghiệm, chỉ đổi đúng 1 biến so với fix23): `texProbeBudget = 0` (tắt hẳn texprobe; EXP23 direct-bind giữ nguyên vì đã chứng minh vô tội). Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix24.ipa`** (dylib `14d9df57…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix24 ~60s nhìn mặt nước (video ngắn): hết chớp ⇒ texprobe là thủ phạm, fix thật = bỏ hẳn (hoặc dời probe ra SwapBuffers); còn chớp ⇒ thí nghiệm kế: tắt pipeline-cache reuse.

### Bước tiếp
1. Theo kết quả fix24: hết ⇒ gỡ texprobe khỏi đường nóng, đóng vụ flicker gốc có thể còn một phần cuối; còn ⇒ fix25 tắt pipeCache.
2. Commit toàn bộ (phiên 19–33) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 32) — Đọc log/video fix22: uv2scan không nhất quán theo buffer nhưng encbind sạch (và cháy budget trong 1 frame); mọi lớp dữ liệu đã sạch — fix23 thí nghiệm loại ring-copy UBO

- Video fix22 (65s): hồ đen kéo dài các frame mẫu. Log (22,736 dòng): `uv2scan` 11 dòng — pattern theo buffer không nhất quán (solid (0,240) hợp lệ = blocklight 0/sky 240; translucent vài buffer toàn 0, buffer khác (48,240)/(112,0)) — có thể là dữ liệu gốc theo section, chưa kết luận được. `encbind#` 200 dòng nhưng **cháy hết budget trong frame 1440** (thiếu per-frame guard; mọi slot cùng frame đều in) — các giá trị đều sane, không lệch dump. colscan/vtxscan sạch; terrain dump 11 (239 solid ×5, 271 translucent ×5, 133 ×1).
- Kết luận trung gian: CPU state, GPU vertex/color contents, UV2 (ở mức raw), resolved bind, Fog/Globals binds — **đều đã được đo và không thấy sai**. Chuyển sang thí nghiệm phân biệt thay vì thêm probe:
- Fix23 (thí nghiệm, chỉ khi `DiagOn`): UBO bind **trực tiếp app buffer**, bỏ qua RingUpload copy + memo (đường copy có memcmp/guard nhưng vẫn là lớp chưa kiểm chứng đầu-cuối). Nếu chớp hết ⇒ ring path là thủ phạm; nếu còn ⇒ loại trừ ring, thí nghiệm kế tiếp: tắt pipeline cache / texprobe. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix23.ipa`** (dylib `1ae5180e…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix23 nhìn mặt nước ~60s (video ngắn như fix18): **chớp còn hay hết** là tín hiệu chính của vòng này, không cần đọc log sâu.

### Bước tiếp
1. Theo kết quả fix23: hết chớp ⇒ sửa đường ring upload/memo thật (đọc kỹ RingUpload/RingSlotStillOurs); còn chớp ⇒ fix24 tắt pipeline-cache reuse (hoặc texprobe) làm thí nghiệm kế.
2. Commit toàn bộ (phiên 19–32) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 31) — Đọc log/video fix21: poolchk im lặng vì buffer section không dùng pool; 6 dump translucent lành mọi mặt — fix22 thêm uv2scan + encbind tại điểm bind thật

- Video fix21 (154s; user teleport tới ocean): đen kéo dài + vệt kelp ở ~120s. Log (22,279 dòng): dump xoay vòng bắt được prog@271 translucent ×6 — **lành mọi mặt** (đỉnh local đúng, Color (63,118,228,255), ChunkSection/Fog/lightmap sampler đúng). `poolchk`=0 dòng vì buffer section không có pool slot nào (pool chỉ dùng cho buffer bị ghi lại khi in-flight; section buffer tĩnh) ⇒ giả thuyết pool-slot **bị loại**.
- Đọc code encoder: vertex bind đồng bộ trong cùng `AppleDrawGL` (`enc->setVertexBuffer(bit->second.gpu.get(), bindMap[bi].off, bi)` tại `src/gl/gl_apple_draw.cpp:3631`) — không defer qua frame; UBO đi qua RingUpload copy (memo-hit có memcmp guard). Stride expansion không áp dụng (stride 32 bội 4).
- Lớp chưa từng được kiểm chứng: **giá trị UV2 (lightmap coords)** — dump không decode; nếu encoder map UV2 sai slot/offset, lightmap mẫu góc tối (0,0) → đen dưới mực nước mà Position/Color vẫn sạch. Và resolved buffer tại điểm bind thật so với state dump đọc.
- Fix22 (diag): (1) `uv2scan` trong dump terrain: raw min/max + cặp đầu toàn khoảng draw; (2) `encbind#` tại điểm setVertexBuffer thật (mỗi 180 frame, terrain): in slot/buf/off/gpu ptr/len/float3 đầu/contentGen để đối chiếu với dump cùng draw. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix22.ipa`** (dylib `fdaff37c…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix22 nhìn mặt nước tới khi đen lặp lại, gửi log (video tuỳ chọn): `uv2scan` raw ngoài dải light hợp lệ hoặc `encbind` lệch dump ⇒ khoanh đúng; cả hai sạch ⇒ đào FS/pipeline state (blend/depth/sampler slot phía encoder).

### Bước tiếp
1. Nhận log fix22: triage `uv2scan`/`encbind`.
2. Commit toàn bộ (phiên 19–31) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 30) — Đọc log/video fix20: 17 dump xoay vòng đều sạch (toàn solid + 1 translucent lành mọi mặt); nghi phạm hẹp còn pool-slot phía encoder — fix21 thêm poolchk + dump xoay vòng translucent

- Video fix20 (60.5s, bay qua crater): vùng hồ **đen kéo dài** hầu hết thời gian mẫu. Log fix20 (40,453 dòng): dump xoay vòng hoạt động — 17 terrain dump (prog@285 solid ×15, prog@219 ×1, prog@124 translucent ×1), **vtxscan/colscan đều sạch**. Dump translucent prog@124 lành mọi mặt: đỉnh local y=14.888 (mặt nước), Color bytes (63,118,228,255), ChunkSection/Fog/sampler đúng — ngay cả khi trạng thái đen chiếm phần lớn video. ⇒ CPU-state + main-slot GPU contents được **loại trừ toàn diện**; phần còn lại nằm ở thứ dump không đọc: **pool slot mà encoder thực sự bind** (dump đọc main slot `gpu->contents()`), hoặc FS/pipeline phía encoder.
- Giả thuyết khớp mọi triệu chứng: khi encoder xoay sang pool slot cho vertex buffer, slot đó chứa dữ liệu cũ/zero/chưa flush của generation trước (dump đọc main slot nên sạch) → Position sai (vệt), Color=0 (đen), chỉ xảy ra lẻ tẻ theo nhịp xoay slot. `bufRot` counters ~3.5/frame.
- Fix21 (diag): (1) `poolchk` trong dump terrain: so GPU main slot với từng pool slot tại đỉnh đầu/giữa cho Position+Color, in mask (`1`=khớp, `0`=lệch, `-`=thiếu); (2) dump xoay vòng riêng cho terrain **translucent** (blend bật) mỗi 180 frame, budget 120 — dump xoay vòng cũ luôn bắt solid đầu frame. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix21.ipa`** (dylib `58e08697…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix21 đứng nhìn mặt nước tới khi đen/chớp lặp lại (~60–90s), gửi log (video không bắt buộc lần này): `poolchk mask` chứa `0` ⇒ bắt trúng pool stale → sửa đường flush/rotation; mask toàn `1` ⇒ đào tiếp binding offset/slot mà encoder dùng hoặc FS.

### Bước tiếp
1. Nhận log fix21: triage `poolchk`.
2. Commit toàn bộ (phiên 19–30) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 29) — Đọc log/video fix19: ubochg chỉ drift bình thường; colscan/vtxscan vẫn 3 dump sạch vì dedup key — fix20 dump terrain xoay vòng mỗi 180 frame

- Video fix19 (31.9s, góc nhìn khác: đứng cạnh crater cát nhìn xuống hồ) các frame mẫu đều ở trạng thái tối vùng giữa — ít thông tin chuyển đổi hơn video fix18; giữ kết luận từ video fix18 (đen phủ footprint nước, abrupt).
- Log fix19 (37,192 dòng, frame tới 5048): `colscan` 3 dòng + `vtxscan` 3 dòng, **đều sạch** (zero=0/bad=0, prog@158/126/249) — lại chỉ 3 terrain dump như mọi đợt: dedup theo `(prog,vao,tex0)` khóa cứng số dump terrain (mọi section draw dùng chung VAO + atlas tex) nên force theo-key không bao giờ trúng draw lỗi. `ubochg#` 292 dòng: Fog chỉ drift màu trời theo thời gian ngày (bình thường), Globals ổn định một mẫu byte lạ không tương quan frame đen.
- Fix20 (diag): thêm dump terrain **xoay vòng theo thời gian** — mỗi 180 frame dump 1 terrain draw đầu tiên gặp (bỏ qua dedup key), budget 120 lần (~21,600 frame). Kèm theo đó `vtxscan`/`colscan`/dump đầy đủ sẽ phủ đều thời gian và có cơ hội bắt trúng draw hỏng (đỉnh huge / Color=0 / UBO bất thường) để đối chiếu với khoảnh khắc đen trong video. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix20.ipa`** (dylib `5e446ba8…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user quay video như đợt fix18 (đứng trên bờ nhìn thẳng xuống mặt nước, ~30s) bằng fix20: mình đối chiếu frame đen với dump xoay vòng cùng frame để chốt đường dữ liệu sai.

### Bước tiếp
1. Nhận video+log fix20: tìm dump có `vtxscan bad>0`/`colscan zero>0`/attr hex lạ → fix đường flush/pool/bind tương ứng; nếu mọi dump xoay vòng đều sạch ⇒ lỗi nằm ở khâu encoder bind (offset/slot) hoặc FS, đào tiếp từ dump sạch đó.
2. Commit toàn bộ (phiên 19–29) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 28) — Xem video `RPReplay_Final1797354747.mp4` (26.7s) + log fix18: frame đen phủ đúng footprint mặt nước (chuyển abrupt), entity vẫn sáng, vệt kelp cùng lúc; vtxscan 3 dòng bad=0 chưa bắt trúng draw lỗi — fix19 thêm colscan + ubochg + tăng dump terrain

- Video (trích 53 frame @2fps): 0s nước xanh → 1s **đen kịt toàn bộ phần dưới mực nước** (đáy + kelp đen, entity như rùa/cá vẫn sáng, cát trên mực nước sáng bình thường) → 7.5s nước trở lại; ~10s đen kèm **vệt kelp kéo dài**; ~22.5s nước lại. Chuyển đổi abrupt từng frame, biên đen bám đúng shoreline ⇒ không phải fog/lightmap theo section (sẽ vỡ theo lưới 16-block) mà là **lớp phủ footprint nước vẽ đen** hoặc dữ liệu vertex (Color đen) của draw translucent sai trên GPU.
- Log fix18 (28,180 dòng, frame 4–3340): `vtxscan` chỉ 3 dòng (prog246/286/241), đều `bad=0` — dump force chưa bắt được draw lỗi; `csbad#`/`fogchg#`=0; texprobe 24 lành. Fog ubodump 6,084 dòng/49 giá trị: toàn sky-blue theo thời gian trong ngày, **không có giá trị đen/underwater** nào ở mẫu — nhưng mẫu chỉ lấy vài bind đầu/frame.
- Fix19 (diag): (1) `colscan` trong dump terrain — đếm đỉnh Color=(0,0,0,0) trong khoảng draw đọc trên GPU; (2) tăng force-dump terrain 2→6/prog; (3) `ubochg#` trong uploadBlock: in khi 16B đầu của Fog/Globals đổi so với bind trước (kể cả khác frame; `fogchg` cũ chỉ bắt đổi trong frame). Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix19.ipa`** (dylib `f3fe4945…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user quay video lại bằng fix19 cùng góc nhìn (đứng yên trên bờ nhìn xuống mặt nước ~30s là đủ): đọc `colscan zero>0` / `vtxscan bad>0` trùng prog với `ubochg#` để khoanh đúng đường dữ liệu sai.

### Bước tiếp
1. Nhận video+log fix19: đối chiếu thời điểm đen trong video với frame của `colscan`/`ubochg`/`vtxscan` bất thường → fix đường flush/bind tương ứng.
2. Commit toàn bộ (phiên 19–28) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 27) — Đọc log fix17 + ảnh 3956–3990: `gpuchk` chết từ đầu (shadow rỗng trên Apple backend); chớp còn nguyên — fix18 đổi sang `vtxbad` quét đỉnh GPU trực tiếp

- Ảnh: 3957 nước xanh đầy (cá nhìn rõ) ↔ 3958/3990 khô tối cùng phút 23:54–23:55 ⇒ chớp gốc còn nguyên sau fix17.
- Log fix17 (45,181 dòng, frame tới 4332): **`gpuchk` = 0 dòng** — probe này vô hiệu từ khi viết: trên Apple backend, `glBufferData`/`glBufferStorage` xoá CPU shadow (`std::vector<uint8_t>().swap(data)`, `src/gl/gl_buffer.cpp`) nên điều kiện `!data.empty()` không bao giờ đúng với vertex/UBO buffer. (Lỗi thiết kế probe của fix17; gpuchk giữ nguyên trong code nhưng inert.)
- Dump vẫn bắt được 3 terrain draw (prog@121 solid count=2118, prog@124 count=1824, prog@272 translucent blend=1 count=3270) — mọi thứ phía CPU lành (đỉnh local nhỏ, ChunkSection/Fog/sampler đúng), `csbad#`=0, `fogchg#`=0, texprobe 64 lành.
- Fix18 (diag): bỏ phụ thuộc shadow — `vtxbad` quét trực tiếp GPU contents của Position trong dump terrain: xác định khoảng đỉnh draw thực sự đọc bằng min/max index trên GPU (+baseVertex) rồi kiểm tra mọi đỉnh (NaN/Inf/|coord|>4096), in `vtxscan … bad=N firstBad=…`. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix18.ipa`** (dylib `016cdc31…`, 759 entries, testzip sạch; đĩa `/Volumes/project` đầy 100% lúc đóng gói lần đầu, đã đóng lại sau khi trống). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix18 cùng protocol (map sườn dốc, đứng yên ~60s, chụp khoảnh khắc vệt/chớp nếu lặp lại): `vtxscan bad>0` ⇒ nội dung vertex GPU sai ⇒ đào flush/pool của vertex buffer; mọi `bad=0` ⇒ geometry lành, lỗi ở binding/offset encoder hoặc FS.

### Bước tiếp
1. Nhận log fix18: phân nhánh theo `vtxscan`.
2. Commit toàn bộ (phiên 19–27) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 26) — Đọc log fix16 + ảnh 3941–3946: nước hiện lại (texprobe cũ đúng là thủ phạm tàng hình) nhưng vẫn chớp; csbad=0 fogchg=0; kelp kéo vệt dài — fix17 thêm gpuchk GPU-vs-shadow + dump cutout

- Ảnh cùng góc nhìn top-down (map sườn dốc): 3941 khô/dark, **3942 nước xanh hiện đầy**, 3943 khô lại, 3946 khô + **kelp/seagrass bị kéo thành vệt dài xuyên ra ngoài địa hình** (đỉnh phía GPU sai/huge). Nước trở lại sau khi dời `texprobe` ⇒ **khẳng định**: việc flush+wait đặt sau encode ở fix15 là nguyên nhân nước tàng hình; lỗi chớp gốc vẫn còn (như fix14 trở về trước).
- Log fix16 (59,185 dòng, frame 4–6249): `csbad#`=0 (không bind ChunkSection toàn 0 nào), `fogchg#`=0 lần nữa, `texprobe#` 74 dòng lành (vị trí mới trước encoder hoạt động, 0 MISS/FAIL). ChunkSection ubodump 17,860 dòng: **toàn prog@281 solid** (17,858) + prog@257 (2), **prog@196 translucent = 0 dòng** vì budget lấy mẫu/frame cháy ở solid. Dump draw translucent duy nhất bắt được (prog@196 count=48, force-dump fix16) lành hoàn toàn phía CPU: đỉnh local bình thường, ChunkSection/Fog/sampler đúng.
- ⇒ Chớp + vệt kelp vẫn là đường GPU-side mà CPU snapshot không thấy; ứng viên hẹp lại: nội dung GPU thật của vertex/UBO buffer khác CPU shadow (flush sót / pool slot stale / slot được bind khác slot đã flush).
- Fix17 (diag thuần): (1) force-dump tối đa 2 draw cho **mọi** terrain prog qua quota (gồm cutout prog257 — nơi kelp vẽ và vệt xuất hiện); (2) `gpuchk` trong dump: so GPU contents (main slot + bitmap từng pool slot) với CPU shadow tại đỉnh đầu/giữa (Position) và `minSize` byte đầu (UBO), chỉ khi buffer không-mapped. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix17.ipa`** (dylib `01552c7f…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix16→fix17 trên map sườn dốc: đứng yên nhìn mặt nước ~60s + chụp đúng khoảnh khắc vệt kelp/chớp nếu lặp lại, gửi log. Đọc: `gpuchk…match=0` / `main=0` / pool mask chứa `0` ⇒ khoanh đúng buffer flush/geometry; mọi gpuchk đều khớp ⇒ lỗi ở khâu bind/offset phía encoder.

### Bước tiếp
1. Nhận log fix17: triage `gpuchk` theo prog/buffer → fix thật đường flush/pool tương ứng; nếu sạch, đào binding offset/slot mà encoder dùng cho translucent/cutout.
2. Commit toàn bộ (phiên 19–26) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 25) — Đọc log fix15 + ảnh 3919–3936: nước TÀNG HÌNH cả 2 map; fogchg=0, texprobe/sampler/draw lành — fix16 dời texprobe + dump draw translucent + csbad

- User báo khẩn: test 2 map, **nước không hiện hẳn** trên cả hai (`IMG_3919/3920` map san hô 23:15 ≈ frame 3539–4412; `IMG_3933/3934/3936` map sườn dốc 23:17 ≈ frame 7169–7651). Ảnh: đáy biển/seagrass/cá hiện trực tiếp như không có lớp nước (không tint xanh, không mặt nước).
- Log fix15 (93,296 dòng, 2 world liên tiếp trong 1 session): **`fogchg#` = 0 dòng** — mọi bind Fog terrain (mọi lớp) trong cùng frame đều giống hệt bind trước, không zero ⇒ Fog bind bị LOẠI TRỪ dứt điểm cả cho translucent. `texprobe#` 126 dòng: lightmap (tex57 16×16) nz=256/256 avg ≈0.69–0.76, atlas nz ≈6100–6186/8192 ổn định **không sụp ở cả 2 map** ⇒ nội dung texture GPU lành. Translucent prog vẫn draw ~240/frame (`progDraw`), counters sạch (`misc=0 noProg=0`), sampler atlas chỉ 2 lần tạo lúc load.
- ⇒ Nước tàng hình dù draw được gọi, texture lành, Fog lành: còn lại là hình học/FS của draw translucent (ChunkSection slice sai → geometry sụp; vertex attrib lệch; FS alpha=0) — các đường mà mẫu cũ (vài draw đầu/frame = solid) không bao giờ chạm tới. Nghi phạm phụ: `texprobe` ở fix15 đặt **sau encode** với `FlushPendingEncoder+CommitAndWait` giữa `AppleDrawGL` (end encoder đang mở) — trùng thời điểm xuất hiện regression, dù draw call nằm trước khối diag nên chưa chứng minh được nhân quả.
- Fix16 (diag + dời vị trí, chưa sửa hành vi render): (1) chuyển `texprobe` lên **trước** đoạn tạo encoder (flush+wait lúc chưa có encoder của draw hiện tại là an toàn); (2) `csbad#` in khi ChunkSection bind toàn 0 (mat4+org) ở MỌI bind; (3) force-dump 4 draw terrain translucent đầu tiên (blend bật + ChunkSection) qua quota riêng — dump này in cả vị trí đỉnh đầu/giữa + UBO + sampler + state của đúng draw nước. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix16.ipa`** (dylib `5f4d0a58…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix16 trên **1 trong 2 map cũ** (ưu tiên map sườn dốc 23:17): vào world, nhìn mặt nước ~60s, chụp ảnh + gửi log. Đọc: nước có hiện lại không (→ texprobe cũ là thủ phạm); `csbad#` có xuất hiện không; dump `draw prog@…` của translucent prog (blend=1) — vị trí đỉnh/UBO/sampler.

### Bước tiếp
1. Nhận log fix16: khoanh theo (a) nước hiện lại ⇒ nguyên nhân = texprobe đặt sai chỗ, đóng vụ; (b) `csbad#`/đỉnh suy biến ⇒ sửa đường bind ChunkSection cho translucent; (c) đỉnh lành + FS inputs lành ⇒ đào FS alpha (vertex color/atlas sprite rect).
2. Commit toàn bộ (phiên 19–25) khi user yêu cầu.

---

## Session 2026-12-15 (phiên 24) — Đọc log fix14 + ảnh 3880–3906: sampler LOẠI TRỪ dứt điểm; Fog/ChunkSection nguồn lành cả session — diag fogchg + texprobe ra fix15

- User gửi đợt mới: `latestlog.txt` 60,432 dòng (frame tới 6542) + 9 ảnh `IMG_3880–3906` (overlay 21:36–21:37, FPS 9–29 lúc thermal). Chuỗi ảnh cùng góc nhìn: 3880/3888 dome đen → **3889 xanh bình thường**; 3890/3893 dưới mặt nước tối không seagrass → 3894 seagrass lấm chấm → 3900 seagrass dày → 3901 kelp hiện trọn; 3906 xanh toàn khung. Đo pixel: dome ≈ (20,21,22) trung tính.
- **`sampnew` (18 dòng) LOẠI TRỪ giả thuyết sampler atlas**: tex#1272 (blocks) chỉ tạo đúng **1 sampler** cả session (frame 1418, `lod=0..1e+03 noMip=1 min=0x2703 gpuLv=1 texLv=1 sid=4647`), không bao giờ tạo lại/đổi biến thể.
- **Fog nguồn lành 100%**: 18,836 dòng/4,710 frame — mọi dòng sky-fog (`src1` luôn `(0,1024,…)`), 0 dòng zero, buf xoay 49/50/51 đúng nhịp, mỗi frame đúng 1 tập giá trị. Camera cả session ở trên mặt nước (ảnh 3890+ là nhìn xuyên mặt nước từ trên; bờ/vách đá khô sáng bình thường) nên sky-fog là đúng — đối chiếu MC: Fog ghi 1 lần/frame vào cùng slice (`FogRenderer.java:199-205` mapBuffer ghi thẳng; `LevelRenderer.java:644,660,710` cả solid lẫn translucent dùng chung slice qua `RenderSystem.java:278-287`). Hạn chế còn lại: mẫu 4/frame chỉ bắt bind đầu (solid) — bind translucent/cutout chưa từng được mẫu.
- **ChunkSection nguồn lành**: 18,838 dòng; `vis!=1` chỉ 160 dòng ramp fade-in; trong cửa sổ ảnh (frame ~4559–6542) org ổn định ở 2 section, chỉ flip-flop ngắn lúc camera chuyển vị trí (frame 4941–4976).
- Counters: `texWait=1`, `bufWait=246`, `thrMs=2` tới frame 6000; `blitprobe` tâm màn hình có các probe `ctr=(0,0,0,255)` nối tiếp rồi đổi `(62,62,62,255)` — trạng thái đen tồn tại theo đợt, không phải nhiễu 1 frame.
- Kết luận đợt: loại trừ (1) dữ liệu ChunkSection/Fog phía MC/CPU, (2) sampler atlas. Còn lại thuộc phía GPU-bind/upload: bind Fog của translucent lệch slice, ring-buffer UBO bị ghi đè sau encode, hoặc nội dung lightmap/atlas phía GPU bị xé. Đợt này thêm diag (chưa sửa hành vi): `fogchg#` in mỗi lần giá trị Fog đổi giữa các bind trong cùng frame hoặc src0=0 (`src/gl/gl_apple_draw.cpp` uploadBlock); `texprobe#` mỗi 120 frame readback GPU lightmap (Sampler2) + atlas (Sampler0) của terrain draw. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix15.ipa`** (dylib `2e9398cb…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix14-equivalent protocol với fix15: Vanilla, đứng yên nhìn xuống bờ/mặt nước ~90s (đợt này làm rất tốt — giữ nguyên), gửi log mới. Đọc `fogchg#` + `texprobe# lightmap/atlas` theo frame.

### Bước tiếp
1. Nhận log fix15: `fogchg` xuất hiện → bind translucent lệch; `texprobe` lightmap/atlas nz tụt đột ngột → upload race phía texture; cả hai sạch → post-commit verify ring UBO (diag đợt sau).
2. Commit toàn bộ (phiên 19–24) khi user yêu cầu — hiện chưa commit, `main` ahead 1 (`9ca8e23`).

---

## Session 2026-12-15 (phiên 23) — Đọc log fix13 + ảnh 3846–3858: ChunkSection CPU lành; Mipmaps=0 (atlas 1 level); Fog hết budget trước frame dưới nước — cải thiện diag ra fix14

- User gửi đợt mới vào thư mục cũ (đã thay toàn bộ): `latestlog.txt` 35,709 dòng (build `153.9ca8e23+dirty`, frame tới 6388) + `IMG_3846/3848/3850/3855/3858.png` (overlay 20:58–20:59, FPS 49→14–15, TEMP 93–95°C THERMAL SERIOUS).
- **ChunkSection (diag đã đúng offset)**: 15,494 dòng/3,874 frame — `texSize=(1024,512)` 100%, `mapped=1` 100%, mọi `org` bội 16 (13 giá trị quanh origin), **0 xung đột** cùng frame/slice; `chunkVis<1` chỉ 46 dòng là ramp fade-in hợp lệ của section mới (frame 3907–3926, `org=(-32,48,-48)` tăng dần 0.001→0.556). Chuyển đổi `org` theo slice chỉ xảy ra ở 3 đợt camera di chuyển (frame ~3898–3909, 4051–4056, 4846–4858). ⇒ Giá trị ChunkSection phía MC/CPU lành; nếu có race thì nằm sau snapshot (đường upload/GPU) chứ không phải dữ liệu nguồn.
- **`sampnew` = 0 dòng — và lý do đã rõ**: mọi atlas trong log đều `Created: <W>x<H>x0 …-atlas` (15 atlas), không có dòng "dropping miplevel" ⇒ `options.mipmapLevels().get()==0` (đối chiếu `SpriteLoader.java:66-74` + `Minecraft.java:543` ở `/Volumes/project/mcsrc-out`): **Video Settings → Mipmaps của user đang = 0**, atlas blocks (tex#1272, 1024×512) chỉ 1 level (`lv=1` trong `samp` dumps, `min=0x2703 mag=0x2601`). Sampler terrain của MC luôn là LINEAR + maxLOD trống (`LevelRenderer.java:654-657`, `GlSampler.java:44-45`) nên TGLMT đi đường `singleLevel→noMip` (`gl_apple_draw.cpp:454`) — lọc `levelCount>=4` của fix13 bỏ sót đúng texture này.
- **Fog vẫn chưa có mẫu ở frame chụp ảnh**: budget Fog tổng 2500 cháy hết ở frame ~2601; ảnh 20:58–20:59 tương ứng frame ~3757–6388. Mẫu Fog dưới nước duy nhất trong log (trước khi cháy): màu `(0.0248,0.0248,0.2528)`, `(-8,24,28,32)` — trong khi pixel dome trong ảnh đo được ≈ `(20,21,22)` trung tính (không phải xanh fog dưới nước), khớp hình dạng "FS translucent xuất RGB≈0" đã ghi ở phiên 9.
- Ảnh: dome đen bao phủ sườn dưới nước (đường viền bậc thang theo địa hình), kelp lúc hiện trọn (3855) lúc chỉ còn đầu mẩu (3848/3850) ở cùng góc nhìn, cá trong dome lúc sáng lúc tối; 3858 (trên mặt nước) nhiễu hạt dày đặc — hệ quả trực tiếp của Mipmaps=0 khi nhìn grazing (không phải bằng chứng flip).
- Counters: `texWait=2`, `bufWait=83`, `thrMs=2` tới frame 6000 — GPU đuổi kịp CPU, không có stall bất thường.
- Đợt này chỉ sửa diag: (1) Fog chuyển sang trần 4 dòng/frame suốt session (`gl_apple_draw.cpp` `uploadBlock`) thay budget tổng; (2) `sampnew` lọc theo cỡ atlas ≥512×256 + in `WxH` thay lọc levelCount. Mac: `test_stale_gen_apple` PASS. IPA **`Witch-0.0.6-ios-tglmt-fix14.ipa`** (dylib `aa77434d…`, 759 entries, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Cần user chạy fix14 đúng protocol: Vanilla, đứng yên ở bờ nhìn xuống mặt nước ~60s rồi ngụp nhìn lên ~30s, không bơi/di chuyển; gửi log mới. Đọc `Fog` theo frame quanh lúc flip + `sampnew tex#1272`.

### Bước tiếp
1. Nhận log fix14: Fog src0/src1 của prog translucent đổi bất thường (0/đen) theo frame → đường upload Fog; ổn định → soi tiếp Globals/lightmap hoặc readback atlas.
2. Commit toàn bộ (phiên 19–23) khi user yêu cầu — hiện chưa commit, `main` ahead 1 (`9ca8e23`).

---

## Session 2026-12-15 (phiên 22) — fix12 vẫn chớp (nhanh hơn vì FPS cao hơn): diag đọc sai offset + cháy budget, sửa diag ra fix13

- User gửi log fix12: vẫn flip, "chớp nhanh hơn" (FPS ~49–50 so với ~30 trước đó — flip theo frame nên cảm giác nhanh hơn, không phải diag làm nặng thêm). Ảnh `IMG_3838–3840`: dome mặt nước nhìn từ dưới đen bất thường, checkerboard pale theo từng khối mặt nước nhìn từ trên.
- Phân tích log fix12: (1) `sampnew` cháy hết budget 300 ở frame 122 vào các texture 2-level lúc load — sampler của atlas (≥4 level) không được ghi; không texId nào có >1 biến thể sampler trong 300 dòng đầu. (2) Dump ChunkSection đọc sai layout: struct thật là `mat4@0, ChunkVisibility@64, TextureSize@72, ChunkPosition@80` (std140) — diag cũ đọc org ở +0 (ma trận) và texSize ở +68 nên vô dụng; dữ liệu dump nhất quán (mapped=1, len=256, buf xoay vòng 6/7/8 theo frame) nhưng không thấy được ChunkPosition.
- Đợt này chỉ sửa diag: org đọc đúng +80/+84/+88, texSize +72/+76, `sampnew` chỉ ghi texture ≥4 level. IPA **`Witch-0.0.6-ios-tglmt-fix13.ipa`** (dylib `02a8c0b6…`). Chờ user chạy lại đúng protocol (Vanilla, đứng yên nhìn xuống mặt nước rồi ngụp xuống nhìn lên, ghi giờ lúc flip) để đối chiếu `org=` theo frame + `sampnew` của atlas. **Chưa nhãn `A11_DEVICE`** cho nước.
- Vẫn chưa nhận được giá trị Video Settings → Mipmaps của user (đã hỏi 2 lần) — thông tin này quyết định atlas có 1 hay nhiều level, ảnh hưởng trực tiếp tới LOD.

### Bước tiếp
1. Nhận log fix13: nếu `org=` của cùng section đổi bất thường ở camera tĩnh → UBO; nếu `sampnew` của atlas tex lặp với lod/noMip lạ → sampler; cả hai ổn định → readback hash atlas theo level (diag đợt 3).
2. Commit toàn bộ (phiên 19+20+21+22) khi user yêu cầu — hiện chưa commit, `main` ahead 1 (`9ca8e23`).

---

## Session 2026-12-15 (phiên 19) — Nước/kelp ẩn hiện: 4 lỗ hổng hazard atlas + chuỗi F3 mới; IPA fix10

- User báo trên iOS (log build `151.5a69ab3+dirty`, ảnh `IMG_3794/3801/3804/3807`): nước + kelp/tảo ẩn hiện từng frame; giả thuyết texture hoạt ảnh. 2 subagent read-only audit: đường animate (UBO slice offset, `gl_VertexID`, rebind sampler) ĐÚNG; còn lại 4 lỗ hổng thứ tự/hazard quanh atlas — đã tự kiểm chứng từng cái trong code và sửa kèm test FAIL→PASS.
- **R1 — ghi RT không đóng dấu gen**: `StampTextureRead` chỉ chạy ở sampler-bind, attachment ghi không stamp (`src/gl/gl_apple_draw.cpp:4333,4455`); `WaitTextureInflightRead` (`src/gl/gl_texture.cpp:143`) vì thế không chờ pass animate đang bay, CPU ghi tức thì đè/xé (iOS Shared `replaceRegion` `AppleMetalBridge.mm:1471` không qua queue). Fix: đóng dấu + `NoteTextureUsed` cho color/depth attachment lúc tạo encoder (`src/gl/gl_apple_draw.cpp:3186`), batch commit đóng lại gen thật qua `pendingTextureStamps` như sampler.
- **R2 — mipgen chạy trước draw**: `glGenerateMipmap`/`glGenerateTextureMipmap` không flush encoder (`src/gl/gl_texture.cpp:1814,1829`); bridge mipgen commit+wait (`AppleMetalBridge.mm:2675`) thắng hàng đợi trước batch CB chưa commit → mip từ dữ liệu cũ. Fix: `FlushPendingEncoder` + `FlushAllTextureStaging` trước (mirror `glCopyTexSubImage2D`).
- **R5 — view cache sót sau swap**: `glCopyTexImage2D` thay `tx.gpu` không xoá `levelViews/layerViews` (`src/gl/gl_texture.cpp:2239`), `CompressedSyncGpu` tương tự (`:2706`). Đã bổ sung clear ở cả hai site gán gpu.
- **R6 — wasRT chỉ level 0**: attach level>0 không đặt `wasRT` (`src/gl/gl_framebuffer.cpp:331`) → staged flush gộp bbox zero-fill đè vùng GPU-only (`gl_texture.cpp:218`). Fix: đặt `wasRT` mọi level attach.
- Test mới `tests/integration/test_atlas_hazard_apple` (4 ca A–D, `OTHER_GPU`): trước fix FAIL cả 4 (A `lastReadGen=0` + level1 đỏ đè xanh; B lod1 đỏ cũ; C view sót; D wasRT sai) → sau fix PASS. 15 test liên quan (water_holes, atlas_animate_mip, atlas_cpu_repack, mipchain_clamp, water_translucent, mc_mipmap(_views), legacy_mip, get_texture_mip, pool_stamp, ring_guard/rebind, deferred_clear, copy_tex_image) + 14 test (texbuffer×2, texel_fetch, namedbuffer, sodium_vertex/fulldraw/chunk, copytobuffer_real, buffer_dsa/storage) PASS.
- Harness Mac (`OTHER_GPU`, MC 1.21.11 vanilla + ApiBridge, world `TGLMT Water`): chạy tới in-world, burst 40 shot không vanish event nào (surface-fraction min 0.70, |Δsurf|>0.35 = 0) — như các phiên trước, flicker không tái hiện trên Intel Mac; fix R1 nhắm đúng bất đẳng thức timing Shared/A11 nên nhãn `A11_DEVICE` vẫn chờ user cài fix10 trên iPhone xác nhận (đứng yên dưới nước nhìn kelp + mặt nước).
- **F3 strings** (yêu cầu user + bổ sung iOS version): `GL_RENDERER` = `DuyAnh662, Za_d626, Apple GPU <chip>, Metal <tầng>, iOS <ver>` (`src/gl/gl_error_string_debug.cpp:24`), chip/tầng/OS từ MTLDevice+NSProcessInfo qua `IDevice::gpuModelName/metalFamilyTier/osVersionString` (`include/tglmt/MetalInterface.h:518`, `src/metal/AppleMetalBridge.mm:1265`); `GL_VERSION` = `4.6 TLGMT, build <số>` (giữ nguyên chữ "TLGMT" như user ghi); `GL_VENDOR` giữ `TGLMT`. Test `test_f3_strings_apple` mới + `test_core_registry` cập nhật PASS; trên Mac thật: renderer=`DuyAnh662, Za_d626, Intel(R) KBL Unknown, Metal 2, macOS 15.7.7`, version=`4.6 TLGMT, build 152.793c1f4+dirty` (ảnh F3 trong harness `/tmp/mc-run/shots-fix10/burst_020.png`).
- Artifact: dylib iOS arm64 sha256 `deb38989…` (10.298.176 byte, 2307 symbol `gl*`) → IPA **`Witch-0.0.6-ios-tglmt-fix10.ipa`** (759 entries, testzip sạch) ở artifacts launcher; `Payload/.../libtglmt.dylib` đã thay bản mới (bản fix9 giữ ở `/tmp/libtglmt.fix9.dylib.bak`). **Chưa nhãn `A11_DEVICE`** — chờ user cài fix10: (1) nước/kelp còn chớp không, (2) F3 hiện đúng chuỗi + iOS version.
- Commit mây phiên trước: thực tế ĐÃ commit+push `793c1f4` (fix9) và `main` đã sync `origin/main`, working tree sạch trước phiên này — không tạo commit rỗng; phiên này commit phần fix mới theo yêu cầu trực tiếp của user.

### Bước tiếp
1. User cài fix10 trên iPhone 8 Plus: chụp F3 (đọc chuỗi renderer/version) + đoạn nước/kelp; nếu còn chớp, gửi log đúng đoạn đó để khoanh tiếp (ứng viên còn lại: R3 observer-gen, R4 `contentUndefined` per-level — chưa sửa, xem TODO).
2. Nếu F3 đúng mà muốn đổi "TLGMT" → "TGLMT" trong GL_VERSION: sửa 1 chuỗi ở `gl_error_string_debug.cpp` + test.

---

## Session 2026-12-14 (phiên 17, phần 2) — Tự động test 11 shaderpack Iris 1.21.11 qua ApiBridge; sửa 4 lỗi adapter/GetProcAddress; IPA fix8

### Cách chạy (OTHER_GPU — Mac Intel qua TGLMT, 1 instance MC/lần)
- Mod build từ clone `/tmp/api12111` (origin/1.21.11, detached `20fa73d`, JDK21 `./gradlew build`): ApiBridge + 2 endpoint tự thêm (`GET /api/client/screenshot`, `GET/POST /api/client/shaderpack` — ghi `iris.properties` giữ khóa khác + `Iris.reload()` qua reflection, thiếu Iris trả 400; đã dùng thật trong mọi lần chạy dưới đây). Mods kèm: Iris 1.10.8 + Sodium 0.8.14 (cặp pinned Modrinth) + Fabric API 0.141.4.
- Driver `/tmp/mc-run/drive12111.py` + runner `/tmp/shaderpacks-run/run_packs.py`: mỗi pack — đặt zip vào `shaderpacks/`, set `iris.properties`, POST shaderpack (reload), spectator + `time set day` + tp 2 góc nhìn cố định, chụp framebuffer qua API, lưu `tglmt.log` + `latest.log` + ảnh vào `/tmp/shaderpacks-run/runs/<pack>/`. World dùng chung `TGLMT Water` (phẳng, 3 lớp nước) để so sánh được giữa các pack. Nguồn pack: Modrinth API/CDN chính thức (index ở `/tmp/shaderpacks-run/packs/index.json`); Better Voxels không tìm thấy trên Modrinth lúc chạy (project 404/search rỗng) nên thay bằng Complementary v4.7 có sẵn — tổng 11 pack.

### Kết quả từng pack (nhãn `OTHER_GPU`; ảnh + log ở `/tmp/shaderpacks-run/runs/<tên pack>/`)
| Pack | Version | Kết quả | Lỗi chính → đã fix? |
|---|---|---|---|
| MakeUp Ultra Fast | 9.6b | **Chạy** (sky/clouds pack hiện rõ, 0 lỗi pipeline) | — |
| Complementary Reimagined | r5.10.1 | **Chạy** (compile lâu: shot đầu timeout 408 của endpoint; down-view sáng fog) | — |
| Complementary Unbound | r5.10.1 | **Chạy** (frame đầu tối lúc đang compile, sau đó bình thường) | — |
| BSL | v10.1.9 | **Chạy**, 0 lỗi | — |
| Bliss | v2.1.2 | **Chạy**, 0 lỗi | — |
| Sildur's Vibrant (Extreme) | v2.02 | **Chạy** | — |
| Super Duper Vanilla | 1.3.9.h | **Chạy sau fix** (trước fix: 83 pipeline error, màn trắng fog) | FS `out vec3` → pad vec4 (dưới) |
| Photon | v1.4 | **Bị chặn rõ ràng, không crash**: sau 2 fix adapter, `deferred4` dùng 17 sampler > giới hạn Metal 16/stage → preflight link-fail `HARDWARE_LIMITED` | Cấu trúc IO + `length_squared` đã fix; sampler cần argument-buffer fallback (chưa làm) → `HARDWARE_LIMITED` có phương án emulation đã ghi ở D14.8 |
| Solas | 3.9 | **Fail lúc tạo pipeline**: NPE `GL44C.glClearTexImage` (LWJGL capability pointer = 0) trong Iris `GlImage.setup` | GetProcAddress fallback đã sửa + test PASS ở mức unit; nhưng LWJGL **không hề hỏi** qua GetProcAddress của TGLMT trong harness Mac (đã diag: 0 query cả 2 tầng shim/core) — pointer nạp qua JNI provider riêng. iOS (dlsym trực tiếp) `NOT_VERIFIED`, cần soi tiếp đường JNI-provider của LWJGL |
| IterationVX | 2.1 | **Iris không load nổi pack**: `ClosedFileSystemException` trong `IdMap.readProperties` ngay lúc init (trước mọi lệnh GL), zip kiểm tra toàn vẹn/sạch cấu trúc | Không phải lỗi TGLMT (chưa chạm GL); GL thật không đối chứng được (GPU hang với Iris trên Intel) ⇒ ghi `NOT_VERIFIED` phía reference |
| Complementary (bonus) | v4.7 cũ | **Chạy** với lỗi hẹp: `frameCounter` INT/FLOAT ×4 (Iris tự báo — nghi lệch version pack 2022 với Iris 1.10.8, chưa kết luận thuộc TGLMT) + `iris_Entity` uint4 đọc bằng Float3 ×4 (2 prog sky_basic, chưa sửa — đã ghi TODO từ phần 1) | Chưa fix |

### Bốn fix trong phần này (mỗi fix kèm test FAIL trước → PASS sau)
1. **SPIRV struct-IO** (`src/gl/glsl_to_msl_spirv.cpp`): adapter từ chối `flat out CloudsParameters` (Photon) vì `TypeFromMslText` không xử lý Struct. Fix: `fillIO` mở rộng struct thành từng member (`cha.member`, location liên tiếp theo slot), `remap.fromOf` tính base+offset theo đường member, và vòng decoration finalLocs đặt base cho resource cha từ member đầu. SPIRV-Cross vốn đã flatten member thành field riêng trong MSL nên không phải sửa text thân hàm. Test mới `test_spirv_struct_io` (ca struct PASS cả cổng `xcrun metal`; trước fix "output kiểu lạ"). `REFERENCE_ONLY` + cổng Metal.
2. **`length_squared` rename**: Photon tự định nghĩa `length_squared` đụng `metal::length_squared` → "ambiguous" ở deferred. Thêm `length_squared`/`distance_squared` vào tập rename IR (`kMetalKeywords`). Test ca F trong `test_spirv_bias_shadow` (FAIL trước → PASS kể cả cổng metal).
3. **FS output <4 component**: SDV khai `out vec3` vào buffer RGBA → Metal từ chối tạo PSO (83 lần). Adapter pad field trong `TGLMT_FOut` lên vec4 + bọc mọi gán `out.field =/op=` bằng constructor `vec4(expr, <pad>)` đúng luật điền GL `(0,0,1)`. Test ca B trong `test_spirv_struct_io` (MSL ra `float4 col` + `out.col = float4(..., 1.0)`, cổng metal PASS). Chạy lại SDV: pipeline error 83 → 0, render đúng cảnh.
4. **GetProcAddress extension fallback** (`src/gl/gl_context_api.cpp`): hàm core version cao hơn (vd `glClearTexImage` 4.4) ở context 3.3 phải lấy được qua extension đã advertise (`GL_EXT_clear_texture`) như GLX/WGL spec — trước đây trả nullptr cứng. Test ca mới trong `test_context_version` (3.3 Core lấy được `glClearTexImage`); ca cũ GL2.0/`glBufferStorage` vẫn null vì `GL_EXT_buffer_storage` không advertise. **Lưu ý trung thực:** fix này đúng spec và PASS ở mức unit, nhưng **không** chữa được Solas trong harness Mac (LWJGL không đi qua đường này — bằng chứng diag 0 query ở cả `GLFWShim::GetProcAddress` lẫn `tglmtGetProcAddress`); Solas vẫn `NOT_VERIFIED` cho tới khi soi JNI provider.

### Kiểm chứng + artifact
- Test PASS (`OTHER_GPU`/`REFERENCE_ONLY` như ghi từng test): struct_io, bias_shadow (gồm ca F mới), keyword_constref, uniform_tail_rewrite, adapter_docs_fixes, context_version.
- iOS Release lần 2: arm64 minos 16.0, 2307 symbol `gl*`, 0 spirv/glslang. dylib sha256 `0fb9bc16…` (9.625.512 byte) → IPA **`Witch-0.0.6-ios-tglmt-fix8.ipa`** (302.015.519 byte, 759 entries, entry đúng hash, testzip sạch). **Chưa nhãn `A11_DEVICE`**.
- Dọn cuối phiên: gỡ 9 zip pack đã copy khỏi `shaderpacks/` của game (chỉ giữ 3 pack gốc của user: Bliss 2.1.2, Complementary v4.7, MakeUp 9.6a), khôi phục `iris.properties` về `ComplementaryShaders_v4.7.zip`; xoá `build-mac-tglmt/` trong repo (tái tạo theo README harness). Toàn bộ ảnh/log/pack chạy thử nằm ở `/tmp/shaderpacks-run/` + `/tmp/mc-run/` — **không commit** (ngoài repo). World test `TGLMT Water` còn trong `saves/` (nhỏ, xoá tay nếu muốn).
- Phần dở còn lại: Solas (JNI provider), Photon (cần argument-buffer cho sampler thứ 17), IterationVX (Iris tự lỗi lúc load — cần tái kiểm chứng trên GL thật khi có máy khác), iris_Entity Float3 + frameCounter (Complementary v4.7).

### Bước tiếp
1. User cài fix8 → thử lần lượt: nước vanilla 1.21.11, rồi Iris + Complementary/BSL (đã chạy trên Mac), Photon (sẽ báo sampler limit rõ ràng), Solas (xem còn NPE không trên đường dlsym của launcher iOS).
2. Nếu muốn Photon chạy: làm argument-buffer fallback cho sampler/texture vượt bảng 16/96 (D14.8 còn nợ) — việc lớn, làm riêng một phiên.
3. Solas: soi đường nạp pointer JNI của LWJGL trong harness (log provider) hoặc bỏ qua nếu iOS chạy ngon.

---

## Session 2026-12-14 (phiên 17, phần 3) — Follow-up: burst-check nước ngoài biển + user test tay trên Mac interactive: ổn

- Sau khi user báo fix8 vẫn chớp (nước + texture dưới nước), đã burst-check lại trên Mac (`OTHER_GPU`, world `TGLMT Water`, driver `/tmp/mc-run/drive12111.py` có chế độ burst + bay giữ phím):
  - Đứng yên pitch 25 trên mặt biển, 80 frame liên tiếp: không có vanish event (surface-fraction ROI ổn định 79–100%, spike lớn nhất 15% là bước animation của texture nước). Ảnh: `/tmp/mc-run/bursts/vstay25/`.
  - Bay liên tục (spectator giữ W, pitch 2) 140 frame: không vanish (surf 97–100% ở dải dưới), diff liên frame ~0 vì vùng đó toàn fog+nước đồng nhất; kiểm chứng bằng mắt ở frame đầu/giữa/cuối: mặt nước hiện diện liên tục, texture sóng thấy rõ khi đến gần. Ảnh: `/tmp/mc-run/bursts/vmove/`.
- Mở cửa sổ MC interactive qua TGLMT (title screen, Iris+Sodium+ApiBridge) để user tự tạo map/test tay: **user xác nhận giờ ổn** (bản trước đó là bản cũ đóng gói nhầm). Nhãn ghi nhận: `OTHER_GPU` (test trên Mac này) — nhãn `A11_DEVICE` cho fix8 vẫn chờ user cài IPA trên iPhone và xác nhận.
- Log phiên interactive (`/tmp/mc-run/interactive.log`): 32× `custom pipeline error iris_Entity Float3` (lỗi hẹp đã ghi ở TODO, không ảnh hưởng nước), 10× `clrmiss#` với `clearFbo=4294967295` — đúng thiết kế sau fix B (wildcard giữ nguyên chờ default FBO, không còn bị draw atlas ăn mất).
- Kết luận phiên: cả 3 fix của nhiệm vụ 1 + 4 fix của nhiệm vụ 2 đều nằm trong fix8; bản user test tay trùng code HEAD. Nếu trên A11 vẫn còn chớp, cần log máy thật tại đúng đoạn chớp (đứng yên/bay, trên/dưới mặt nước) để khoanh tiếp — các ứng viên còn lại đã liệt kê ở phần 1 (nội dung mip≥1 qua FBO-attach, đường Sodium riêng).

---

## Session 2026-12-14 (phiên 16) — TÌM RA GỐC TINT: writeMask đảo nibble GL↔Metal; dựng harness chạy Minecraft thật trên Mac Intel, fix + test hồi quy, IPA fix6

### Mốc chính: Minecraft Java 1.20.1 chạy qua TGLMT ngay trên Mac Intel này
- Harness mới ở `tools/macos-minecraft/` (README + `glfw_tglmt.mm` + `gen_interpose.py` + `launch_mc.py`):
  thay `libglfw.dylib` của LWJGL bằng shim Cocoa/CAMetalLayer dùng `TGLMT_*` C API, cộng interposer
  dyld `__interpose` toàn bộ 2307 symbol `gl*` (trampoline→slot, weak-undef để symbol TGLMT-only không
  làm dyld abort). Đã chứng minh: `DYLD_INSERT_LIBRARIES` một mình không đủ (LWJGL `dlsym` handle libGL
  tường minh), interpose chặn được cả `dlsym(handle)` (đo bằng chương trình C nhỏ).
- Assets 1.20.1 đã tải đủ (629MB, 3598 objects, 0 lỗi) — trước đó thiếu assets làm panorama/dirt bị
  discard và nhiễu mọi phép đo màu.
- Chụp cửa sổ Minecraft (region capture): title screen **đúng màu** sau fix (button xám, trời xanh,
  splash vàng) — trước fix: đỏ toàn màn hình.

### Gốc rễ tint (đã sửa)
- `MTLColorWriteMask` đảo nibble so với GL: Metal Red=1<<3, Green=1<<2, Blue=1<<1, Alpha=1<<0
  (`MTLRenderPipeline.h:66-72`) trong khi GL `glColorMask` là R=1 G=2 B=4 A=8. Bridge cast thẳng
  `(MTLColorWriteMask)(b.writeMask & 0xF)` ⇒ mask RGB(7) của Mac/GUI thành Alpha+Blue+Green:
  **kênh R không bao giờ được ghi** ở mọi draw có alpha tắt trong mask — FBO đích giữ lại màu clear
  ở kênh R (239 = clear R 0.94) ⇒ menu đỏ / F3 cyan / nước tối-sọc trên cả A11 lẫn Intel Mac.
- Bằng chứng đối chứng (Mac): pxgrid src(FBO18)==def(FBO0) mọi kênh sau fix; trước fix def
  R=239 hằng số (118→239, 255→239) trong khi G/B nguyên vẹn; ép `MTLColorWriteMaskAll` hết tint,
  ép 13 (thiếu G) làm B mất (61=clear B) — đúng mẫu đảo nibble.
- Fix: đảo nibble khi dựng descriptor ở cả 2 site (`src/metal/AppleMetalBridge.mm:3057` makeCustomPipeline,
  `:3249` makeBlendPipeline — site sau trước đây không set writeMask, mặc định All). Xoá code TEMP force-mask.
- Test hồi quy: `ca6` trong `tests/integration/test_legacy150_tint_apple.cpp` — `glColorMask(R,G,B on, A off)`
  + clear (10,20,30,1) + draw ⇒ pixel (128,32,255,255) đúng kỳ vọng (trước fix R sẽ là 10). PASS trên Mac Intel.

### Kiểm chứng + artifact
- Mac (`OTHER_GPU`): test_legacy150_tint (gồm ca6), mcsetup, ring_rebind, ring_guard PASS.
  Minecraft 1.20.1 qua TGLMT: vào title đúng màu (ảnh chụp cửa sổ), pxgrid src==def mọi kênh.
- iOS: dylib sha256 `abf04413…` → IPA **`Witch-0.0.6-ios-tglmt-fix6.ipa`** (302.509.876 byte, entry đúng
  hash, testzip sạch). **Chưa nhãn `A11_DEVICE`** — chờ user cài fix6 xác nhận trên iPhone 8 Plus.
- Diag thêm phiên này (đều gated DiagOn/dgPhase): `tintattr#` (gl_apple_draw.cpp:3450),
  `tintdrawcm#`/`tintpipe#` (:4912), `tintvsbody#` (:3725), `pxgrid#` (glfw_shim.cpp:202).
- Chưa commit (repo đang có nhiều thay đổi chưa commit từ các phiên trước).

### Bước tiếp
1. User cài fix6 trên iPhone → 1.20.1 menu/F3 + 1.21.11 nước: xác nhận hết tint + nước còn chớp không
   (mask cũng có thể góp phần vào lỗi nước ở các phiên trước — alpha/mask sai làm atlas anim chớp).
2. Nếu còn sót: debug tiếp trên Mac bằng harness này (vòng lặp ~90s/lần, không cần iPhone).
3. Dọn diag tạm nếu thừa; cân nhắc commit theo phiên.

---

## Session 2026-12-14 (phiên 15) — Log fix4: ringbindlate sạch (ghi đè loại trừ), tintprev=0 do lỗi guard của diag; sửa diag + IPA fix5 + chạy test trên Mac Intel

### Bằng chứng (latestlog.txt 1.20.1, 3000f, chỉ file này trong thư mục log)
- Fix4 đã chạy thật: Dyld `len=7602176` khớp `__TEXT vmsize 0x73c000` của dylib `e034352b…`.
- Tint còn nguyên pattern cũ: `center=` R=239 tới frame 2400, R=0 ở frame 3000.
- **`ringbindlate#`=0 và `ringbind#`=0** với record được giữ 3 frame (verify ở lag 0..3, xoá ở `Context.cpp:394`): bytes CM không bị ghi đè sau bind trong cả cửa sổ tới lúc slot tái sử dụng ⇒ **loại trừ overwrite-after-bind** (cho đường bind thường; gen-hit không xảy ra ở 1.20.1).
- `tintprev#`=0 là **lỗi của diag fix4**: guard `fsUoff>=4 && cl>=4` chặn hết vì prog105 `cl=0`. Không phải bằng chứng về GPU. Đã sửa: guard `fsUoff+cl>=8`, log cửa sổ 10 float `[-8,-4,CM,+16..+28]` (`src/gl/gl_apple_draw.cpp:3729/3740`).
- `tintstage#` prog105 vẫn trắng `(1,1,1,a)`; prog90 staged kiểu fog `(0.498,0.631,1,1)` (chưa kết luận, không phải trọng tâm).

### Kiểm chứng Mac (máy user: Intel UHD 630, macOS 15.7.7 — nhãn `OTHER_GPU`, không thay nhãn A11)
- `ctest --test-dir build-metal-lib`: **49 passed / 0 failed / 190 Not Run** (190 binary chưa build ở thư mục này nên Not Run, không phải fail; gồm `test_legacy150_tint/mcsetup`, `test_ring_rebind/guard`, `test_mc_gui`, `test_device_suite` đều trong số passed). Build lại toàn bộ 239 trên Mac chưa làm (đĩa/tốn thời gian; các binary hiện có đều pass).
- iOS: dylib sha256 `916e6e1b…` → IPA **`Witch-0.0.6-ios-tglmt-fix5.ipa`** (302.508.507 byte, 759 entries, không `.DS_Store`, entry đúng hash, testzip sạch). **Chưa nhãn `A11_DEVICE`**. Chưa commit.

### Bước tiếp
1. User cài fix5 → 1.20.1 menu/F3 ~1 phút → gửi log (kèm ảnh nếu tiện). Đọc `tintprev# prog=105`: cửa sổ chứa {2.0, 0.41, 0} ở vị trí nào ⇒ khẳng định độ lệch đọc của GPU; toàn 0/1 hợp lý ⇒ giả thuyết −4 chết, chuyển diag sang vertex-color attribute.
2. Nếu Mac muốn chạy đủ 239: build `build-metal-lib` toàn bộ (đĩa trống hiện ~4.8G — đủ một đợt, cần dọn sau).

---

## Session 2026-12-14 (phiên 14) — Log sau fix3: tintstruct/staged/ringbind đều sạch nhưng tint R-only đổi pha; thêm diag tintprev + late-verify, IPA fix4

### Bằng chứng mới (latestlog.txt 1.20.1 1740f + IMG_3768–3770; latestlog 2.txt 1.21.11 3600f + IMG_3771/3772/3777)
- **1.20.1 tint còn, đổi pha theo thời gian**: IMG_3768 menu đỏ, IMG_3769 F3 cyan in-world, IMG_3770 menu teal-xanh. 1.21.11 đúng màu (menu/in-world), nước mặt hồ có (IMG_3777) nhưng mực/squid méo tối bất thường (IMG_3772/3777 — ghi nhận, chưa xử lý ở phiên này).
- `tintstruct#` đủ 17 prog: prog105 struct **chỉ** `float4 ColorModulator` (offset 0); prog có fog thêm FogStart/FogEnd/FogColor sau CM.
- `tintstage#` prog105 (1203 dòng, dedupe mới): staged trắng `(1,1,1,a)` a=alpha fade + các mức xám đều kênh (fade loading hợp lệ). Prog90 staged CM `(0.47,0.65,1,1)`/`0.0278` — giá trị kiểu fog color, **chưa kết luận** (có thể CM thật của prog đó).
- `ringbind#` = **0** với danh sách record thật (dgPhase=DiagOn luôn bật ở build này): bytes ring còn nguyên vẹn tới biên NextFrame. Verify cũ chỉ kiểm chứng tới biên frame, KHÔNG tới lúc GPU execute.
- `center=` readback: R=239 hằng số ~29 mẫu đầu (loading/menu) rồi R=0 từ in-world; G/B biến thiên theo panorama.
- **Đo pixel từ screenshot** (button xám đúng =111 ở 1.21.11): pha đỏ button=(223,118,115) ⇒ multiplier ≈**(2.01,1.06,1.04)**; pha teal (46,109,110) ⇒ ≈**(0.41,0.98,0.99)**; F3 text trắng→cyan ⇒ R≈0. Tức **chỉ kênh R sai, G/B≈1**, và R đổi theo pha/game-state (không đổi trong một draw — button đồng nhất trái/phải).
- Đã loại qua code: bridge `setFragmentBuffer` forward offset đúng (`AppleMetalBridge.mm:1026`); không argument-buffer; UBO slot từ 17 không đè 16; ring restamp/guard/counter tĩnh trông đúng (chưa chứng minh được bằng thực nghiệm A11).
- Giả thuyết đang kiểm: GPU đọc CM lệch **−4 byte** (R = float liền trước vùng CM trong ring, G/B = CM.R/CM.G ≈1) — khớp pattern R-only; float trước là stale data của slot ring nên đổi pha chậm theo game-state.

### Diag v3 (IPA fix4, chỉ thêm log, không đổi hành vi)
- `tintprev#` (`src/gl/gl_apple_draw.cpp:3739`): sau upload, đọc float tại `fsUoff+cl-4` trong ring thật + CM đọc lại từ ring; dedupe (prog, prevf bits), cap 500. Thấy prevf ∈ {2.0, 0.41, ...} ⇒ lệch −4 xác nhận; prevf toàn 0/1 ⇒ giả thuyết chết, chuyển hướng vertex-color/pipeline.
- Late-verify (`src/core/Context.cpp:350`): record giữ 3 frame (`RingBindRec.frame`, Context.h:1344; xoá ở `:394`), mismatch ở lag≥1 in `ringbindlate#` (`:378`). Bắt ghi đè trong cửa sổ verify-đầu → GPU-execute mà bản cũ mù.
- Kiểm chứng: 5 test Metal liên quan PASS (ring_rebind/ring_guard/legacy150_tint/legacy150_mcsetup/pool_stamp), Null lib build OK. ctest đầy đủ không chạy lại đợt này (đĩa còn 1.8G; thay đổi chỉ thêm diag gated + giữ record lâu hơn).
- iOS dylib sha256 `e034352b…` (9.625.424 byte) → IPA **`Witch-0.0.6-ios-tglmt-fix4.ipa`** (302.507.414 byte, entry đúng hash, testzip sạch). **Chưa nhãn `A11_DEVICE`**. Chưa commit.

### Bước tiếp
1. User cài fix4 → 1.20.1 menu/F3 ~1 phút → gửi log. Đọc: `tintprev# prog=105` (phân phối prevf), `ringbindlate#` có/không.
2. prevf khớp {2.0,0.41,0} ⇒ sửa lệch −4 ở staging/bind (upload kèm prefix / sửa local) + test tái hiện. ringbindlate xuất hiện ⇒ sửa guard/counter slot reuse. Cả hai sạch mà vẫn tint ⇒ chuyển hướng attribute vertex-color (diag tiếp theo ở đường attribute).
3. Vụ squid méo ở 1.21.11: mở issue riêng khi tint xong (entity model/attribute).

---

## Session 2026-12-14 (phiên 13) — Log sau fix2: ring-lifetime KHÔNG phải nguyên nhân tint (staged đúng vẫn tint); thêm diag ring-bind verify + tintstruct, IPA fix3

### Bằng chứng mới (latestlog 3.txt 1.20.1 3600f + IMG_3760–3767)
- Dylib fix2 đã chạy (`__TEXT len=7585792`); 1.21.11 vẫn đúng màu, nước vẫn tối/sọc (IMG_3767) và chớp.
- 1.20.1 tint còn nguyên (menu đỏ IMG_3760, F3 cyan IMG_3761, tay teal). `tintstage#` 400 dòng (budget cũ, chỉ prog 41/26/23): **staged=(1,1,1,1) toàn bộ** ⇒ packing đúng ở các prog đó; prog105 (fade, hay dùng nhất theo tintdraw) chưa lọt budget. `tintgenhit#`=0 ở 1.20.1.
- `center=` (glReadPixels oracle ⇒ tint có trong GL framebuffer trước present): R=239 hằng số suốt loading/menu rồi (0,221,221) in-world.

### Kết luận trung gian
- Lỗ hổng ring-lifetime (phiên 12) là thật và đã fix, nhưng **không** phải (nguyên nhân duy nhất của) tint trên máy: staged đúng mà vẫn tint ⇒ hỏng nằm sau staging (nội dung ring lúc GPU đọc / bind / offset FS đọc) hoặc ở prog chưa được diag phủ (105).
- Mac đã phủ layout handmade mixed-uniform pixel-exact (`test_legacy150_tint/mcsetup`) ⇒ cần bằng chứng thiết bị, không đoán mò thêm.

### Diag v2 (cho lần chạy kế)
- `tintstage#` dedupe THEO TỪNG prog (map, budget 2000) — prog105 sẽ xuất hiện; `tintstruct#` dump `struct TGLMTUniforms` FS khi prog lần đầu xuất hiện (`src/gl/gl_apple_draw.cpp:3644`).
- Ring-bind verify: mỗi bind ColorModulator ghi (prog, buf, off, bytes kỳ vọng) (`RecordRingBind` Context.cpp:334, gọi ở gen-hit :3508 và bind thường :3719); `VerifyRingBinds` ở đầu NextFrame (Context.cpp:882) so bytes ring còn nguyên không, in `ringbind#` khi lệch (`:350`). `ringbind#` xuất hiện ⇒ overwrite-after-bind; không xuất hiện mà vẫn tint ⇒ FS đọc offset/buffer khác với chỗ ta ghi (đối chiếu tintstruct).

### Kiểm chứng + artifact
- Metal: ring_rebind, ring_guard, legacy150_tint, legacy150_mcsetup, pool_stamp_texture_guard PASS (exit 0). Null: lib build OK, `test_pipeline_key_depthfmt` PASS; ctest đợt này **142P+4S+93NotRun+0F** (93 apple binary đã xoá để lấy chỗ đĩa trong lúc build — build lại được; bản đầy đủ phiên 12 là 145P+94S/239, thay đổi phiên này chỉ thêm diag gated dgPhase + đường verify list-rỗng).
- iOS dylib sha256 `9a914c70…` (9.625.008 byte) → `build-iphoneos/`; IPA mới **`Witch-0.0.6-ios-tglmt-fix3.ipa`** (302.507.040 byte, entry libtglmt đúng hash, testzip sạch); Payload đã thay dylib, các IPA cũ giữ nguyên (fix/fix2 đã bị user dọn khỏi artifacts).
- **Chưa nhãn `A11_DEVICE`**. Chưa commit.

### Bước tiếp
1. User cài fix3 → 1.20.1 menu/F3 ~1 phút → gửi log. Đọc theo thứ tự: `tintstruct# prog=105` (member ColorModulator ở offset nào trong struct thật), `tintstage# prog=105`, `ringbind#` có hay không. Ba dòng này khoanh được locus.
2. Nếu tintstruct cho thấy offset ≠ local đã staged ⇒ sửa layout/staging cho khớp struct thật. Nếu ringbind lệch ⇒ truy nguồn ghi đè (log thêm writer). Nếu cả hai sạch mà vẫn tint ⇒ FS đọc buffer(16) khác bind (pipeline reflection slot) — dump tiếp entry signature.

---

## Session 2026-12-14 (phiên 12) — Log máy thật sau phiên 11: dylib mới ĐÃ chạy nhưng tint 1.20.1 còn; tìm thêm lỗ hổng ring-lifetime, fix + diag mới, IPA fix2

### Đối chiếu log/ảnh mới (latestlog 1.21.11 3000f + latestlog 2 1.20.1 1800f, IMG_3742/3755–3759)
- Dylib mới đã nạp thật: DyldLVBypass `Frameworks/libtglmt.dylib len=7585792` = đúng `__TEXT filesize` của bản build phiên 11 (đo bằng otool trên artifact).
- 1.21.11: menu (kể cả Iris Complementary) + in-world màu ĐÚNG (IMG_3756/3742); nước vẫn chớp (IMG_3742 khô ↔ IMG_3755 mặt nước tối sọc dọc). `texWait=0`, `clrmiss=0`, ubodump chỉ DynamicTransforms/Projection 600+600 (Fog/Globals terrain vẫn 0 dòng).
- 1.20.1: **tint còn nguyên** — menu đỏ toàn khung (IMG_3757) rồi xanh-teal (IMG_3759), F3 chữ trắng→cyan `(101,218,220)`, tay teal. Đo pixel: nhân màu toàn khung, đổi theo thời điểm (đỏ ~(0.97,0.51,0.50), xanh ~(0.4,0.85,0.9)); `tintdraw` CPU-side vẫn (1,1,1,*) 2000/2000; `uni4f` (1,1,1,1).

### Điều tra tint 1.20.1 (subagent read-only + tôi)
- LOẠI TRỪ: uniform layout handmade cho prog GUI (FS đơn vec4 ở local 0, reflection=struct), vertex color (panorama không có Color attrib vẫn tint), NextFrame >1/frame (log: ringWrap 112@1800 ⇒ ~1,0/frame), staging/bind logic thuần (memcmp/gen-skip nhất quán, misc=0).
- CHỨNG MINH bằng test pixel: **lỗ hổng lifetime ring còn sót** — gen-hit/memcmp-hit/index-cache/UBO-memo bind lại region ring cũ mà KHÔNG đóng dấu lại; mốc `ringUsedGen` chỉ ghi lúc alloc và không restamp tại commit ⇒ có commit xen giữa (texture flush/compute/clear-batch) là reader gen thật ≥ mốc+2, guard cho reset cursor ⇒ upload sau ghi đè region CB chưa chạy xong vẫn đọc. Test mới `test_ring_rebind_apple`: A2 đọc phải bytes đỏ của B `(255,0,0,255)` trước fix — kể cả khi chỉ restamp-at-commit mà chưa có rào refs (đã kiểm chứng ngược bằng cách tắt tạm rào).
- Fix: `pendingRingRefs` (`include/tglmt/Context.h:1334`) + `NoteRingRef` (`src/core/Context.cpp:334`) tại mọi điểm bind region ring (gen-hit, memcmp reuse, bind thường, UBO memo, index cache-hit — `gl_apple_draw.cpp`); `RestampPendingAtBatchCommit` đóng dấu gen THẬT (`Context.cpp:361`); rào tuyệt đối ở NextFrame: slot còn trong pendingRingRefs thì KHÔNG reset cursor bất kể mốc gen (`Context.cpp:870`) — đóng cửa sổ trước-commit.
- Diag mới cho lần chạy A11 kế: `tintstage#` in bytes THẬT đã pack vào fsb tại local ColorModulator (`gl_apple_draw.cpp:3607`), `tintgenhit#` đánh dấu gen-cache hit (`:3493`). Phân biệt được: staged=(1,1,1,1) mà vẫn tint ⇒ hỏng sau staging (bind/ring/overwrite/layout phía GPU); staged khác ⇒ hỏng packing/offset.

### Kiểm chứng
- `test_ring_rebind_apple` FAIL→PASS (kể cả biến thể tắt-tạm-rào FAIL lại); test liên quan PASS (ring_guard, pool_stamp_texture_guard, legacy150_tint/mcsetup, clear_targets, deferred_clear, atlas_animate, atlas_cpu_repack, pipeline_key_depthfmt, mip_storage, present_flip — 12/12 exit 0, OTHER_GPU).
- Null ctest: **145 passed + 94 skipped + 0 failed / 239** (script đếm).
- iOS dylib mới sha256 `ba8b23eb…` (9.624.080 byte, arm64 minos 16.0) → `build-iphoneos/`; IPA mới **`Witch-0.0.6-ios-tglmt-fix2.ipa`** (302.497.241 byte, entry libtglmt đúng hash mới, testzip sạch) trong artifacts launcher; Payload đã thay dylib, các IPA cũ giữ nguyên.
- **Chưa nhãn `A11_DEVICE`** cho tint 1.20.1/nước 1.21.11 — cơ chế ring-lifetime đã chứng minh trên Mac nhưng chưa chốt là nguyên nhân duy nhất trên máy (số liệu log cũ cho thấy GPU drain tốt ở menu). Chưa commit.
- Đĩa project lại đầy lúc build (đã xoá object+binary test_*_apple trong build-work — build lại được bằng cmake như thường lệ; binaries Null apple-test sẽ link lại khi chạy ctest lần sau).

### Bước tiếp
1. User cài `Witch-0.0.6-ios-tglmt-fix2.ipa` → 1.20.1 menu/F3 + 1.21.11 hồ nước → gửi log mới. Đọc `tintstage#`/`tintgenhit#`: staged đúng (1,1,1,1) mà vẫn tint ⇒ đào tiếp bind/ring phía GPU (đọc lại bytes ring sau present); staged sai ⇒ đào packing.
2. Nước 1.21.11: cần ubodump Fog/Globals của terrain prog (hiện 0 dòng — gate theo ChunkSection chưa bắt được prog shaderpack) + ảnh cặp khô/ướt cùng góc.

---

## Session 2026-12-13 (phiên 11) — Nước/kelp/seagrass biến mất (atlas) + ám màu: 3 subagent soi, 5 test tái hiện FAIL→PASS, 8 fix; dylib iOS mới

### Bối cảnh + log (subagent đào bằng script)
- `logTGLMT/latestlog.txt` = MC **1.21.11** (10200 frame, `texWait=0` mọi dòng `ir`); `latestlog 2.txt` = **1.20.1** (≥2400 frame, `texWait=234`, `tintdraw` RGB≡(1,1,1) ×2000 nhưng chỉ pre-world). Cùng build `145.7445fcf+dirty`. `ubodump` của build này toàn bộ là prog212 (GUI text, pre-world) ⇒ Fog/Globals terrain vẫn NOT_VERIFIED từ log; `chunkVis/useRgss` vắng 100%.
- User phân tích: texture động (.mcmeta) mất từng nhóm, texture tĩnh còn ⇒ nghi đường cập nhật animation atlas. Đối chiếu code: UNPACK_ROW_LENGTH/SKIP_*/ALIGNMENT, copy-tức-thì không giữ client pointer, mip>0 guard — đều ĐÚNG (subagent A xác minh từng file:line).

### Lỗi ĐÃ CHỨNG MINH bằng test pixel FAIL trước fix (mỗi lỗi 1 test mới)
1. **Encoder reuse không xét level/layer/view của color attachment** (`src/gl/gl_apple_draw.cpp:2916` attachmentsMatch chỉ so texture id; depth có đủ): draw level1 của cùng FBO+texture bị reuse encoder level0 ⇒ level1=(0,0,0,0), level0 bị ghi đè. Test `test_atlas_animate_mip_apple` ca A: level1 `(0,0,0,0)` + level0 thành xanh trước fix → sau fix level1=(0,255,0,255), level0 giữ đỏ. Fix: thêm `pendingColorLevels/Layers/Ptrs[8]` (`include/tglmt/Context.h:1005` vùng pendingColor, ghi lúc tạo encoder `gl_apple_draw.cpp` khối pending-post, reset ở `src/core/Context.cpp` EndPendingEncoderOnly) + so trong attachmentsMatch. Lưu ý trung thực: `AttachToFBO` có flush khi đổi attachment nên đường MC 26.1.2 (FBO riêng từng mip view) không dính — đây là đúng-theo-cấu-trúc như depth, không khẳng định là nguyên nhân duy nhất trên máy thật.
2. **Deferred clear áp lên FBO sai đích** (`gl_apple_draw.cpp:3057` deferApplies): glClear fallback treo lại bị draw kế tiếp (FBO khác) tiêu thụ ⇒ wipe toàn target bằng clearColor rồi chỉ phần vẽ lại còn sống — đúng hình dạng "mỗi frame mất nhóm khác". Trước fix atlas bị wipe tím hồng `(255,0,255)`. Cùng bệnh: màu lấy theo clearColor HIỆN TẠI lúc tiêu thụ, không phải lúc gọi. Fix: chỉ áp khi `appleClearFBO == curDrawFBO` hoặc wildcard; sai đích giữ pending (log clrmiss# giữ nguyên); snapshot màu vào `appleClearColorSlot[]`+bits tại điểm defer (`src/gl/gl_framebuffer.cpp:1169`) và ép đường per-slot khi có bits (pass-level dùng clearColor hiện tại). Test `test_deferred_clear_fbo_apple` ca D1 PASS (atlas giữ xanh; default nhận đúng tím hồng snapshot dù clearColor đã đổi sang xanh). Log phiên này 0 dòng clrmiss ⇒ deferred không bắn trong run 1.21.11 đã gửi, nhưng cơ chế thật và đường fallback Null/chưa-có-target vẫn dính.
3. **Ring guard lệch 1 CB** (`src/core/Context.cpp:846`): mốc `ringUsedGen` ghi cbCommitted lúc alloc = gen CB đọc −1; guard cũ `<= cbCompleted` reset cursor khi CB đọc CHƯA xong ⇒ ghi đè vùng ring đang bay (uniform xé → trắng×fog trời thành cyan; SpriteAnimationInfo hỏng → sprite không cập nhật). Viện dẫn cũ "framesInFlight ≤8" sai (thực tế tới 256). Fix: so nghiêm ngặt `<`. Test `test_ring_guard_apple`: offset reset 0 trước fix → 64 sau fix; khi completed đủ lớn vẫn reset 0 như cũ.
4. **glTexImage2D level0 realloc không xoá levelViews/layerViews** (`src/gl/gl_texture.cpp:1012`): view mip đời cũ sót lại ⇒ FBO vẽ vào texture đã thay thế. Các đường realloc khác đều xoá. Test atlas_animate ca B (state assert) FAIL→PASS.
5. **P1 repack đếm phủ theo tổng diện tích thô** (`src/gl/gl_texture.cpp:265` boxFull, seen bitmap :274): region chồng lấn + hở góc vẫn đạt `cover==bbox` ⇒ góc hở zero-fill ghi đè GPU (alpha=0). Test `test_atlas_cpu_repack_apple`: gap `(0,0,0,0)` trước fix → giữ xanh lá sau fix (fallback từng region khi union thiếu).
6. **glClear bỏ qua colorMask** (`src/gl/gl_apple_draw.cpp:703` clrmask#): loadAction Clear ghi cả 4 kênh ⇒ mask tắt R vẫn xoá R (trắng→cyan). Fix immediate + deferred: mask slot !=0xF ⇒ bỏ clear màu cho slot đó (mask=0 đúng spec; mask từng phần là sai lệch bảo-thủ có ghi nhận — thiếu clear kênh bật hơn phá kênh tắt). glClearBuffer* giữ nguyên (lệnh tường minh từng buffer). Test deferred ca D2 PASS.
7. **PipelineKey thiếu depthFmt** (`include/tglmt/Context.h:1128`, gán `gl_apple_draw.cpp:2958`): hôm nay bất biến (depth,stencil)⇒depthFmt cứu, thiếu là hit nhầm PSO khi thêm format. Test `test_pipeline_key_depthfmt` (trước fix không biên dịch: no member depthFmt) PASS sau fix.
8. **bppOf trong FlushTextureStaging bỏ qua type** (`src/gl/gl_texture.cpp:186`): stride lệch cho RGBA/USHORT… — nay khớp `Bpp(format,type)` (kể cả packed). Chưa có pixel test riêng (đường staging type>1 chưa có harness chuẩn) — ghi nhận là fix nhất quán tĩnh, mức NOT_VERIFIED theo pixel.
9. **Present hardening** (`src/metal/AppleMetalBridge.mm:2226` opaque=YES; `:3597` flip descriptor blend=NO+writeMask=all tường minh): không đổi pixel (flip byte-exact giữ nguyên — ép FS alpha=1 bị bác bỏ vì phá byte-exact + opaque=YES đã đạt mục đích compositor). Test `test_present_flip_apple` PASS như cũ.

### Kiểm chứng (OTHER_GPU = Mac Metal; REFERENCE_ONLY = Null ctest)
- 5 test mới FAIL trước fix đúng assert (atlas: level1=(0,0,0,0); deferred: atlas=(255,0,255); colormask: R=0; ring: offset=0; repack: gap=(0,0,0,0)) → PASS sau fix (exit 0 cả 5).
- Liên quan PASS: clear_targets, regression_pipeline_cache, mc_mipmap(_views), mip_storage, cube_orientation, present_flip, mc_texupload, pool_stamp_texture_guard, legacy150_tint, legacy150_mcsetup, water_translucent, get_texture_mip, legacy_mip, copy_tex_image, compute_stamp, stride4 — 17/17 exit 0; `test_device_suite_apple` **78 pass, 0 fail**.
- Null `ctest` build-work: **238** — đếm bằng script: **145 passed + 93 skipped + 0 failed** (5 test mới: pipeline_key PASS ở Null, 4 test Metal SKIP 77 đúng thiết kế).
- iOS: build Release ở thư mục tạm (đĩa project còn ~309MiB) → `build-iphoneos/libtglmt.dylib` mới 9.623.864 byte arm64, minos 16.0, 0 symbol spirv/glslang, 2307 symbol gl*. Đã dọn `build-probe` (26/11) + `build-ios-pkg` (backup artifact cũ ở thư mục tạm opencode/ios-pkg-backup-20261213) + object test trong build-metal-lib để có chỗ build — đều là artifact tái tạo được.
- **Chưa nhãn `A11_DEVICE`**: cần user chạy dylib mới trên iPhone 8 Plus: (a) nhìn nước/kelp/seagrass còn chớp không, (b) menu/F3 còn ám không. Chưa commit (chỉ commit khi user yêu cầu).
- Còn mở (đã ghi nhận, chưa sửa): B6 — `pendingTextureStamps` dùng chung render/compute, FlushPendingCompute xoá list có thể làm guard hụt khi compute xen giữa (dormant ở vanilla không compute); deferred depth vẫn dùng clearDepth hiện tại lúc tiêu thụ (chỉ màu được snapshot); mask từng phần của glClear thiếu clear kênh bật (bảo thủ).

### Bước tiếp
1. User cài `build-iphoneos/libtglmt.dylib` mới → chạy 1.20.1 (hồ nước/kelp ~30s, menu, F3) + 1.21.11 (menu, map) → gửi log mới. Đọc: còn `clrmiss#` không, `texWait`, ubodump terrain (cần build có chunkVis/useRgss — vẫn vắng trong log hiện tại).
2. Nếu còn mất sprite: cần dump pixel atlas theo tick (diag mới) để phân biệt A1/A2/ring đã sửa vs đường khác; nếu còn ám: bật tintdraw in-world.

---

## Session 2026-12-13 (phiên 10) — Commit 7445fcf; bug binding spec (classic VAO) + flush-sync UBO; đối chiếu source MC thật (26.1.2 có sẵn, 1.20.1 tải về)

### Commit đầu phiên (user yêu cầu)
- `7445fcf` "GL->Metal: flicker/menu fixes, perf waves (same-CB batching, gen-skip, memos), SPIRV bias/shadow, present letterbox, compute stamps, diag ubodump" (25 files, sessions 7–9). Phần sửa phiên 10 chưa commit.

### Source Minecraft trên ổ (user yêu cầu dùng để test chuẩn)
- `/Volumes/project/mcsrc-out/` (134MB, có từ trước): **MC 26.1.2** full decompile (Java + assets/shaders) — cùng series với bản thiết bị 1.21.11.
- Tải mới vào thư mục tạm opencode: client jar 1.20.1 (23MB) + mojmap (8MB) + CFR 0.152; decompile VertexBuffer/ShaderInstance/GlStateManager bằng CFR. Dung lượng ổ kiểm soát chặt (project vol ~395MiB trống cuối phiên).

### Bug B1 (đã sửa + test khoá): classic VertexAttribPointer không đặt binding=i
- Test mới `tests/integration/test_legacy150_tint_apple.cpp` (shader 150 kiểu Mojang, VAO buffer RIÊNG từng attrib) FAIL trước fix: pixel `(0,0,32)` thay vì kỳ vọng — attrib Color bị fetch từ buffer Position vì mọi attrib giữ binding=0 mặc định (`VertexAttrib.binding` default 0, `glVertexAttribPointer` không đổi).
- Fix spec §10.3.1: đặt `a.binding = i` trong glVertexAttribPointer/IPointer/LPointer (`src/gl/gl_vertex.cpp`). Cùng mẫu ở EXT-DSA `SetPtr` (`src/gl/gl_ext_dsa_state.cpp:31`): binding=attrib, bindings[attrib] ghi riêng.
- Sau fix: 6/6 ca khớp tuyệt đối (separate, interleaved stride24, BindAttribLocation kiểu MC, cache thrash).

### Đối chiếu MC 1.20.1 thật (subagent + test `test_legacy150_mcsetup_apple.cpp`)
- MC setup (decompile): classic pointer, **interleaved 1 buffer**, Enable trước Pointer, loc theo thứ tự format element, BindAttribLocation trước link theo format (`rendertype_gui.json` chỉ liệt kê ["Color"] nhưng Position vẫn loc 0). POSITION_COLOR stride 16 (Color@12), POSITION_TEX_COLOR stride 24 (UV@12, Color@20).
- Test với shader THẬT `rendertype_gui` + `position_tex_color` trích từ jar, setup đúng MC: **PASS toàn bộ trên Mac** (kể cả VAO-reuse đổi format). Kết luận trung thực: B1 đúng spec nhưng KHÔNG phủ đường interleaved của MC (binding 0 vô hại khi 1 buffer) ⇒ tint A11 chưa giải thích bởi khâu này trong điều kiện test. Khoảng trống còn lại: QUADS assembly, EBO sequential, blend JSON, đặc thù A11 → subagent đang mở rộng test các ca này.

### Prog124 fog-zero = GUI text tắt fog theo thiết kế (subagent đọc source 26.1.2) — bác bỏ giả thuyết fog-zero cho nước
- Prog124 = `pipeline/gui_text` (`rendertype_text`), đi qua GuiRenderer với `FogMode.NONE` → `emptyBuffer` (Vector4f(0)+FLT_MAX×6, `FogRenderer.java:52-58`); bằng chứng fingerprint UV font `FontTexture.java:19,28,48-51` khớp từng chữ số trong log. Không phải mây (prog143 `CloudInfo`, `env/clouds.png` 256² nhưng không bind làm sampler) và không phải nước.
- Nước = `TRANSLUCENT_TERRAIN` (`RenderPipelines.java:163-169`, shader terrain ChunkSection+Globals+Projection+Fog, không DynamicTransforms) — trong log là prog114/147/220/276/284, Fog sane và **luân phiên buf 49/50/51 đúng vòng ring 3 slot** (`MappableRingBuffer.java:11,47-54`, rotate 1 lần/frame `GameRenderer.java:458`). Bind tracking của TGLMT đúng; giả thuyết "lệch một vòng ring" bị bác bỏ.
- Hệ quả: nước đen elip không do FogColor=0. Còn lại: các float sau của Fog (start/end — ubodump mới có src1), Globals (CameraBlockPos/Offset), ChunkSection, hoặc staged-read stale (fix dưới).

### Fix staged-read cho UBO (`src/gl/gl_apple_draw.cpp`, uploadBlock)
- Trước khi đọc nguồn UBO (không mapped): `FlushBufferStaging(buf)` cho chính buffer đó. Lý do: flush tổng ở đầu draw không phủ payload SubData stage SAU khi encoder đã mở (batching); MC 26.x ghi UBO per-frame qua `writeToBuffer`→`glNamedBufferSubData` (staged khi shadow rỗng P1) ⇒ đọc trúng GPU cũ. Đây là lỗ hổng thật dù chưa chứng minh là nguyên nhân elip.
- `ubodump` mở rộng: thêm `src1` (float[4..7] — FogStart/End… của Fog) + cờ `mapped`.

### Kiểm chứng
- Mac Metal (`OTHER_GPU`): legacy150_tint PASS 6/6 (trước fix FAIL), legacy150_mcsetup PASS (subagent), device_suite, pool_stamp/texture_guard, compute_stamp, cube_orientation, tess_vs_capture, mc_gui PASS; perf_draw 21,5µs.
- `ctest` build-work: **232** — **144 passed + 88 skipped + 0 failed** (thêm legacy150_tint SKIP ở Null).
- iOS: `build-iphoneos/libtglmt.dylib` 9,2MB arm64 minos 16.0, 0 symbol glslang/spirv_cross. **Chưa nhãn `A11_DEVICE`** cho: nước elip, tint 1.20.1 (đang chờ ca QUADS/EBO/blend), menu panorama 1.21.11.
- Đĩa project vol còn ~395MiB — không tạo build dir mới; jar/source tạm nằm ở thư mục tạm opencode.

### Bổ sung cuối phiên 10 (subagent mở rộng QUADS/EBO/blend + fix QUADS)
- MC 1.20.1 **không bao giờ phát GL_QUADS**: `VertexFormat.Mode.QUADS.asGLMode=TRIANGLES`, index sequential tự mở rộng 6/quad (`RenderSystem.java:1198-1205` trong jar decompile). Do đó QUADS không phải nguyên nhân tint.
- Test mở rộng `test_legacy150_mcsetup_apple` ca D: đường MC-faithful (TRIANGLES+EBO sequential u16/u32+blend JSON) PASS exact; ca GL_QUADS trực tiếp FAIL `INVALID_ENUM` — lỗ hổng Compatibility thật ở `src/gl/gl_draw.cpp:19` (`IsValidPrimitiveMode` thiếu 0x0007).
- Đã sửa QUADS: `IsValidPrimitiveMode(m,c)` nhận 0x0007 khi Compatibility/pre-3.2; `ToPrim/PrimCount/XfbDrawModeCompatible` thêm case; `EmitDraw` khai triển (a,b,c,d)→(a,b,c)(a,c,d) (cả DrawArrays lẫn DrawElements qua `ReadIndex`) rồi gọi AppleDrawGL dạng TRIANGLES indexed u32. Hạn chế đã ghi trong code: GS nhận tam giác thay vì quad.
- Sau fix: mcsetup exit 0 (kể cả D1–D4), legacy150_tint PASS; Null `ctest` **233** (144P+89S+0F). Dylib iOS build lại sau fix này.
- Tint 1.20.1 trên A11 vẫn `NOT_VERIFIED`: mọi đường MC-faithful đã phủ trên Mac đều exact. Còn lại nghi ngờ thuộc ngữ cảnh thiết bị (state tích luỹ qua hàng nghìn draw, đường BufferUploader immediate, hoặc đặc thù A11) — cần log máy thật với dylib mới + diag thêm nếu còn tint.
- **Log 09:47 (dylib phiên 10)**: 1.21.11 chạy 10200 frame lành (`thr=93`, `texWait=0`); ubodump Fog 2500 dòng **toàn bộ prog212** (GUI text emptyBuffer, src0=0/src1=FLT_MAX, mapped=0) — budget bị đốt hết ở menu, terrain prog117 không có dump nào. Lỗi thiết kế diag, không phải lỗi render: đã gate Fog/Globals dump chỉ cho prog có ChunkSection (terrain). 1.20.1 `tintdraw` vẫn sane (1,1,1,x); `texWait=234`.
- **User xác nhận**: elip vẫn còn trên dylib 09:29 — và làm rõ là vùng đó **biến mất hẳn kể cả tảo** (không phải chớp đen như ảnh cũ); tint 1.20.1 vẫn còn, đậm. Giả thuyết user: thiếu một kênh màu ⇒ các kênh còn lại bị ố (cả menu 1.21.11 lẫn 1.20.1).
- **Đọc lại diag facility** (`src/gl/gl_apple_draw.cpp:5383`): `diag=(F0,F5,F10,F15)`, `row0=(F0..F3)` — Globals `row0=(nan,~0,~0,1.257)` thực chất SANE (CameraBlockPos ivec3 đọc lẫn thành float: số âm → NaN pattern; F5=CameraOffset.y=-0.36, F10=GameTime=0.75). Fog dumps sane (buf49 dưới nước (0.02,0.02,0.2), buf50/51 khí quyển (0.68,0.79,1)). ChunkSection row0 sane. Vậy UBO nguồn đều đúng tại thời điểm dump ⇒ elip không do dữ liệu UBO nguồn.
- **Ứng viên mới từ source terrain.fsh**: `color = mix(FogColor*vec4(1,1,1,a), color, ChunkVisibility)` + nhánh RGSS/sampleNearest dùng `textureGrad` — ChunkVisibility (float@64 ChunkSection) và UseRgss (int@48 Globals) chưa từng được dump. Đã mở rộng ubodump in `chunkVis/texSize/useRgss`; chờ log dylib mới (đã rebuild) + ảnh chụp hiện tại từ user.

### Bước tiếp
1. (Hoàn tất) QUADS/EBO/blend đã phủ + sửa như trên.
2. User chạy dylib 09:04: nhìn hồ nước + menu 1.20.1 (vào map rồi thoát ra như lần trước), gửi log mới — đọc `ubodump` (src1 của Fog prog terrain + Globals) và đối chiếu tint còn không.

---

## Session 2026-12-13 (phiên 9) — Nước chớp/đen + menu ám màu: điều tra subagent, 2 fix lỗ hổng cụ thể, diag ubodump để chốt trên A11

### Bối cảnh: log+ảnh mới (build wave 3, `144.5daab11+dirty`)
- Ảnh 3709↔3710 cùng góc nhìn: vùng nước elip giữa hồ lúc xanh lúc đen tuyền mép mềm; 3717: elip đen phủ mặt hồ, kelp xuyên qua vẫn xanh; 3708: menu panorama tối xanh đậm nhưng nút/logo GUI xám đúng; 3718 (MC 1.19.4, CÙNG dylib — sửa lại tiền đề "bản cũ"): toàn menu đỏ nặng kể cả chữ trắng.
- Counters 1.21.11 frame=1800: `thrMs=0` (clamp fif hoạt động, có WARN log), `cbC` 4,4/f (batching hiệu quả), `encNew` 5,9/f, `texWait=0 bufWait=0 tempAlloc=0`, 0 lỗi shader.

### Điều tra (2 subagent read-only + tôi đọc code đối chiếu)
- **Nước đen = FS của lớp translucent xuất RGB≈0, alpha giữ nguyên** (kelp bị phủ tối xuyên qua; histogram diag oracle `(82,84,87,132)` ↔ sáng). Elip = đường đồng mức khoảng cách của fog → nghi phạm Fog/Globals UBO. Mọi writer plain-uniform đều bump `uniformGen` (audit toàn repo); `uni4f=0` trong log ⇒ MC 1.21 không set ColorModulator/FogColor dạng plain — giá trị nằm trong UBO.
- **Menu 1.21: present/colorspace bị LOẠI TRỪ bằng số đo** — GUI xám đo Δ=0 trên ảnh; drawable `RGBA8Unorm`, present là flip-copy byte-exact, không gamma ở tầng MSL. Locus còn lại: draw panorama (prog273 cubemap) hoặc asset thật tối; prog273 chỉ có DynamicTransforms+Projection.
- **1.19.4 đỏ: cùng dylib**, transform đo được R′≈hằng số theo surface (~221–242, kể cả texel trắng), G/B nguyên ±2. Loại trừ swap R↔B (trắng vẫn trắng), P3, sRGB-encode, blend thường. Locus duy nhất còn lại: đường `#version 150` handmade converter ở tầng runtime binding (MSL sinh ra sạch khi convert offline). Cơ chế con: `NOT_VERIFIED`.
- **Cubemap upload**: code đúng mặt-by-mặt; **test mới PASS exact trên Mac** (pass 2 NULL+TexSub trong `test_cube_orientation_apple`, 60/60) ⇒ loại trừ offline.

### Fix phiên này
1. **Lỗ hổng rotation sau endEncoding** (`src/gl/gl_buffer.cpp:191`): điều kiện xoay slot yêu cầu `pendingEncoder` đang mở — sau `EndPendingEncoderOnly`/`glClear`, encoder đã end nằm trong batch CB chưa commit, `GpuBusy()` mù → flush ghi tại chỗ đè `bo.gpu` mà batch còn đọc. Bỏ `pendingEncoder &&` (dùng `UsedHas(pendingUsedBuffers)` thuần — list chỉ xoá ở `RestampPendingAtBatchCommit`, `src/core/Context.cpp:350`).
2. **UBO memo bỏ nhánh tin-gen** (`src/gl/gl_apple_draw.cpp:914,952,3710`): trước đây `padded>256` (bind whole-buffer) hit mà không memcmp. Nay hit bắt buộc memcmp với bản sao đã lưu ở mọi cỡ ≤4096; >4096 luôn miss → upload lại.
3. **Diag `ubodump`** (trong `uploadBlock`, chỉ khi `DiagOn()`): in `frame/prog/block/buf/off/len/pad/src0` cho Fog (budget 2500), Globals (2500), DynamicTransforms (600), Projection (600). Log máy thật kế tiếp sẽ chốt: frame đen có dòng `src0=(0,...)` hay không; panorama prog273 có matrix sane không.
- Texture guard được kiểm tra lại: `WaitTextureInflightRead` (`src/gl/gl_texture.cpp:149`) đã `FlushPendingEncoder()` trước khi chờ — không có lỗ hổng tương tự phía texture.

### Kiểm chứng
- Mac Metal (`OTHER_GPU`): cube_orientation (gồm pass NULL+TexSub exact mới), device_suite, pool_stamp/texture_guard, compute_stamp, tess_vs_capture, present_flip PASS; perf_draw 20,7µs.
- `ctest` build-work: **231** — **144 passed + 87 skipped + 0 failed** (`REFERENCE_ONLY`).
- iOS: `build-iphoneos/libtglmt.dylib` 9,2MB arm64 minos 16.0, 0 symbol glslang/spirv_cross. **Chưa nhãn `A11_DEVICE`**; chưa commit.
- Đĩa còn ~491MiB trống — không tạo build dir mới lớn.

### Bước tiếp (cần user)
- Cài dylib mới; nhìn mặt hồ dưới nước ~30s + mở menu (1.21.11; nếu tiện cả 1.19.4), gửi `latestlog.txt` mới. Đọc `ubodump#`: đen mà src0 vẫn đúng → genHit/thứ tự batch; src0=0 → đường upload UBO. 1.19.4 đỏ còn nguyên → cần bật dump MSL prog102/105 trên thiết bị (đợt sau).

---

## Session 2026-12-13 (phiên 8) — Điều tra bằng subagent + sửa 2 lỗi shader BSL mới, present aspect, compute stamps; tối ưu đợt 2+3 (index/UBO memo, diag split, cùng-CB batching, clamp fif)

### Bối cảnh: log 04:16 (build phiên 7) vẫn lag + nhấp nháy + thêm 2 lỗi shader
- Ảnh: cây bị kéo vệt ngang, FPS 12–16, CPU 86–99%, GPU 36–40%. Counters: `thrMs=13424` (4,5ms/f, đã giảm từ 8,9), `encNew` 12,2/f, `texWait=0`, `strExp=14`.
- Quy trình user yêu cầu: subagent điều tra → tôi phân tích → subagent sửa theo write-scope rời nhau; tôi verify + build trung tâm (D-010).

### Shader TERRAIN_SOLID (2 lỗi mới trên máy, fix ở adapter `src/gl/glsl_to_msl_spirv.cpp`)
1. `reference to 'bias' is ambiguous`: hàm GLSL `bias()`/`level()`… trùng struct intrinsic Metal; SPIRV-Cross chỉ tự đổi tên **biến**, không đổi tên hàm. Đã thêm `bias, level, gradient2d/3d/cube, min/max_lod_clamp, lod_clamp, max_anisotropy` (+tier-2 thread/device/select…) vào tập rename IR sẵn có, kèm cache base→fresh cho overloads. Phát hiện thêm trong lúc verify: `get_name(fid)` trả tên đã mangle `bias(f1;` nên phải tách phần trước `(` mới trúng (đường rename hàm trước đây thực chất chưa từng chạy).
2. `int tglmt_u.blockEntityId = in.mat;`: fusion rewrite trúng **biến local shadow** uniform cùng tên. Fix ở tầng IR: sweep 2 đổi tên biến Function-storage trùng plain-uniform (hoặc `tglmt_u`) trước compile — thân entry chỉ còn tên đã đổi, rewrite text bỏ qua đúng. Tham số hàm phụ không đổi tên (aliasing).
3. Kèm fix kề: bool-array active mất chiều mảng khi ép `typeText="int"`.
- Test mới `tests/unit/test_spirv_bias_shadow.cpp` (5 ca: bias overloads, level, shadow trước/sau khai báo, negative-control tham số helper, local `tglmt_u`) PASS kèm cổng `xcrun metal`. Nhãn `REFERENCE_ONLY` (+Metal compiler macOS).

### Nhấp nháy/vệt còn lại — kết luận điều tra + fix đợt 1/2
- **Present aspect (xác nhận bằng log)**: drawable dọc 744×1324 vs target ngang 1324×744 từ present ~989 — flip cũ kéo giãn toàn khung (vệt cây trong ảnh tĩnh). Fix: letterbox đúng aspect-fit (viewport `vw×vh` căn giữa + clear đen chỉ khi lệch size) ở bridge `presentTarget`; đường bằng-size giữ nguyên. (Launcher không gọi `TGLMT_ResizeWindow` khi xoay máy — ghi nhận, letterbox là lưới đỡ.)
- **Compute deferred không đóng dấu** (log có Voxy): `gl_compute.cpp` bind không stamp, `pendingCompute` vô hình với in-flight test của `FlushBufferStaging`. Fix: `Context::StampPoolBuffer` + `pendingComputeUsedBuffers`, restamp tại `FlushPendingCompute`, flush snapshot-trước-rotate trong `FlushBufferStaging`, `StampTextureRead` cho sampler/image/indirect-args; thêm guard cho 3 điểm ghi thẳng còn sót trong `gl_texture.cpp` (3D level, ClearTex level-0, TexImage redefine). Test mới `tests/integration/test_compute_stamp_apple.cpp` (deferred dispatch → SubData cùng buffer → phải xoay slot, kết quả tính từ dữ liệu gốc) PASS (`OTHER_GPU`).
- **Pipeline-object FS stale + ext writers**: `BuildPipelineProgram` copy FS uniforms không bump gen → combine `out.uniformGen = vs.gen*PHI ^ fs.gen`; thêm bump ở `Put/PutP` (uniform64) và `PutU64` (bindless). Expanded-stride cache thêm `expandedBase` vào key.
- `texWait=0` được xác định là **hành vi đúng** (GPU đuổi kịp CPU ở 12–16fps; guard không cần bắn) — không phải nguyên nhân nhấp nháy còn lại.
- Menu "màn hình xanh": fix phiên 7 (gắn sRGB cho drawable) giữ nguyên; lưu ý launcher tự đặt `fif=4` (xem dưới) — cần user nhìn lại menu với dylib này, nếu vẫn ám thì chụp lại để đối chiếu tiếp (nghi vấn còn lại: launcher tự set colorspace khác sau khi ta gắn — bridge gắn mỗi present nên sẽ thắng).

### Hiệu năng đợt 2+3 (theo xếp hạng subagent từ counters mới)
- **R1 (quan trọng nhất trên máy thật)**: launcher đang ép `TGLMT_FRAMES_IN_FLIGHT=4` + `TGLMT_BUF_POOL=4` đè lên mặc định mới — repo-side: `LoadOptions` kẹp env fif tối thiểu **16** (1..15→16 kèm WARN một lần) để config sai không kéo throttle về chế độ cũ. Test `test_runtime_options` cập nhật.
- **R2 cùng-CB batching**: mọi render-encoder + clear-pass dùng chung một `MTLCommandBuffer` (cap 64 encoder/commits bằng cơ chế flush sẵn có ở mọi điểm tạo CB khác). `FlushPendingEncoder` tách thành `EndPendingEncoderOnly()` (chỉ endEncoding, dùng ở target-switch/hazard/clear-entry/tess-entry) + observer `setBatchCommitObserver` restamp tại thời điểm commit batch thật; fallback giữ nguyên cho Null backend. Guard chồng-lấp: batch chưa commit mà có encoder đang mở thì CB xen vào đi trước theo đúng thứ tự cũ. Kỳ vọng CB/frame từ ~19–25 xuống ~3.
- **R3/R6 memo**: index ring-upload và UBO upload có memo trong-frame theo `(frameSeq, contentGen, …)` (UBO ≤256B thêm memcmp; mapped bỏ qua) — cắt ringAlloc thừa (trước ~436/f steady) gồm cả upload trùng VS+FS.
- **R5 diag split**: probe nặng (atlas/deep/chain/blur/iconatlas/shadow-fingerprint/noteDrawContext) chỉ chạy khi `TGLMT_DIAG_PROBE=1` hoặc `TGLMT_FORCE_DIAG`; `progEncoded` chỉ đếm khi DiagOn. Log `ir` thêm `hzSplit`.
- Đo Mac (`OTHER_GPU`): `test_perf_draw_apple` dao động 22–35µs/draw qua các lần chạy (baseline gốc 37,5µs; micro-benchmark này không phản ánh đầy đủ win của batching/throttle vốn nằm ở số CB/f và thời gian chờ). **Chưa đo A11** — số liệu chốt cần log máy thật (`thrMs`, `cbC`/frame, `encNew`/frame).

### Kiểm chứng
- `ctest` build-work: **231** — **144 passed + 87 skipped + 0 failed** (`REFERENCE_ONLY`).
- Metal macOS (`OTHER_GPU`): device_suite 78, pool_stamp/texture_guard, compute_stamp, tess vs_capture/draw/clip_distance, present_flip, stride4, copy_tex_image, mc_corpus, compute_spirv_raw, perf_draw — PASS.
- Build iOS Release (thư mục tạm) → `build-iphoneos/libtglmt.dylib` 9,2MB arm64 minos 16.0, 0 symbol glslang/spirv_cross. **Chưa có nhãn `A11_DEVICE`** — cần user chạy lại và gửi log mới (đặc biệt: BSL qua `TERRAIN_SOLID`, `cbC`/frame và `thrMs` sau batching, còn nhấp nháy không, menu còn xanh không).
- Phần sửa phiên 8 **chưa commit** (chỉ commit khi user yêu cầu).

---

## Session 2026-12-13 (phiên 7) — Commit toàn bộ (5daab11); flicker nước/cỏ/entity + menu ám xanh; gói tối ưu hiệu năng đợt 1 (throttle theo CB, uniform gen-skip, index prescan, pipeline hash)

### Commit đầu phiên (user yêu cầu tường minh)
- `5daab11` "GL->Metal: SPIR-V adapter hardening, flicker fixes, raw-tess alignment, docs/tests" — toàn bộ cây dirty tích luỹ đến hết phiên 6 (182 file). Phần sửa của phiên 7 **chưa commit** (user: chỉ commit khi được yêu cầu).

### Log/ảnh mới (latestlog 11206 dòng, build phiên 6 trên A11 — shaderpack đã bật được: 0 lỗi pipeline/link, `progs=78`)
- Ảnh: mực bị kéo vệt ngang (vertex/index bị ghi đè giữa chừng), mặt nước có ô tối mất mặt, menu panorama xanh đậm bão hoà.
- Counters 3000 frame: `thrMs=26703` (≈8,9ms/f chờ throttle), `cbC=53148` (17,7 CB/f), `encNew=31242` (10,4/f), `bufRot=11263`, `bufWait=157`, `texWait=9`, `ringWrap=187` (≈0 tràn).

### Flicker — nguyên nhân gốc còn lại + fix (2 subagent đào, file:line trong báo cáo phiên)
1. **Gen đóng dấu lúc bind lệch khi có commit xen giữa.** Stamp dự đoán `cbCommitted+1` chỉ đúng khi CB của encoder là commit kế tiếp; clear-batch/blit/compute/present commit xen vào làm slot pool bị tái dùng sớm (entity méo/vệt, mực kéo dài). Fix: `StampBufferPoolGen` ghi `(bufId, slot)` vào `pendingPoolStamps` (`include/tglmt/Context.h`, `src/gl/gl_apple_draw.cpp`) và `FlushPendingEncoder` (`src/core/Context.cpp`) đóng lại `usedGen` bằng gen CB **thật** ngay sau commit. Kèm: `NoteBufferUsed` cho đường SSBO/atomic (trước thiếu → stage-flush không biết phải commit encoder đang mở).
2. **Ghi tại chỗ dưới encoder đang mở.** `GpuBusy()` chỉ thấy CB đã commit; flush khi encoder đang mở mà buffer đã bind trong đó vẫn ghi tại chỗ nếu GPU "rảnh" theo counter. Fix: điều kiện xoay slot ở `src/gl/gl_buffer.cpp` thêm `pendingEncoder && UsedHas(pendingUsedBuffers, buf)`.
3. **Guard texture mù do waitGen.** Semantics cũ `lastReadGen == waitGen` bị các `CommitAndWait` không liên quan đánh lừa thành "đã xong" (atlas động bị xé lúc sample → cutout discarded/translucent tàng hình từng lúc, solid không alpha-test nên trông ổn — khớp triệu chứng "khối dưới không bị, cỏ/nước chớp"). Fix: texture đóng dấu CB-gen thật (`StampTextureRead` ở mọi điểm sample + restamp tại commit như buffer), `WaitTextureInflightRead` (`src/gl/gl_texture.cpp`) chỉ chờ khi `lastReadGen > cbCompleted`, chờ bằng `waitOldestInflight` từng CB có mục tiêu, hết handle mới drain.
- Test: `test_pool_stamp_texture_guard_apple` mở rộng thêm ca A2 (commit compute xen giữa bind và encoder-commit → `usedGen` phải bằng gen thật; trước fix lệch 1) và ca B chạy với `cbCompleted` ép 0 (xác định, không phụ thuộc tốc độ GPU). PASS (`OTHER_GPU`).
- **Chưa xác minh trên A11** cho flicker (cần log vanilla dưới nước mới: `texWait` tăng nhẹ là đúng kỳ vọng guard bắn thật, kèm hết chớp).

### Menu ám xanh — nguyên nhân + fix
- Bằng chứng loại trừ: chuỗi màu byte-preserving (present không encode/decode; log `presentflipcheck 63→63`), panorama upload RGBA8 thường (`ifmt=0x8058`, không sRGB), không có Fog/time UBO nào tác động màu. Còn lại: drawable không gắn colorspace → panel P3 diễn giải bão hoà (xanh đậm nhất ở vùng nước lớn).
- Fix: bridge gắn `kCGColorSpaceSRGB` cho CAMetalLayer tại `presentTarget` (`src/metal/AppleMetalBridge.mm`) — áp dụng cả launcher ngoài repo; shell aquarium gắn tương tự (`apps/aquarium/ios_shell.mm`). CMake thêm `-framework CoreGraphics` (3 điểm link). Chưa verify trực quan trên A11 (cần user nhìn lại menu).

### Tối ưu hiệu năng đợt 1 (subagent xếp hạng theo số đo counters)
1. **Throttle theo CB thật**: ngân sách 4 CB < 0,25 frame ở 17,7 CB/f → chờ 8,9ms/f. Đổi mặc định 4 → **32 CB** (`kMaxFramesInFlight`), env clamp [1..8] → [1..256], pool slots mặc định 4 → 8 (`include/tglmt/Context.h`, `src/core/Context.cpp` LoadOptions). Kỳ vọng lấy lại phần lớn 4–7ms/f (GPU đang dùng 50–78%).
2. **Uniform gen-skip**: `ProgramObject::uniformGen` tăng ở mọi điểm ghi bytes (SetU + UniformSlotOk thành công + subroutine writer + legacy install + relink clear); draw khớp gen → bỏ dựng staging + memcmp (`src/gl/gl_apple_draw.cpp`, `src/gl/gl_uniform.cpp`, `src/gl/gl_program.cpp`, `src/gl/gl_legacy_draw.cpp`).
3. **Index prescan**: cache-hit (không widen) kiểm tra trước prescan bằng `maxNv` đã lưu trong `IdxRewriteEnt` — chỉ đối chiếu lại `capVerts` theo VAO hiện tại; miss mới prescan như cũ.
4. **Pipeline key**: thêm FNV `hash()` lọc trước `operator==`, hit đổi move-to-front (shift cả mảng key ~1KB) thành swap O(1).
5. **Diag oracle**: `glReadPixels` trong block log SwapBuffers (drain toàn GPU mỗi 60 frame tới frame 1800) chỉ chạy khi DiagOn hoặc 12 frame đầu (`src/gl/glfw_shim.cpp`).
- Đo trên Mac (`OTHER_GPU`): `test_perf_draw_apple` draw 37,5µs → **23–27µs/draw** qua các lần chạy lặp lại (dao động ±2µs). Chưa đo A11.
- Chưa làm đợt này (đã xếp hạng, rủi ro/trần đo): xoay encoder cùng-CB + deferred clear per-FBO (mục #2 của subagent, refactor trung bình-cao), sampler param-gen fast-path, UBO cache theo contentGen, gộp present double-copy. Làm khi có counters A11 đợt này (`thrMs` mới, `stallMs`, lý do flush encoder) để quyết thứ tự.

### Kiểm chứng
- `ctest` build-work: **229** — **143 passed + 86 skipped + 0 failed** (sau khi cập nhật `test_runtime_options` theo mặc định pool mới + case ngân sách 64/300). Nhãn `REFERENCE_ONLY`.
- Metal (`OTHER_GPU`): pool_stamp/texture_guard (gồm A2 mới), device_suite, stride4, tess vs_capture/raw_input/draw, copy_tex_image, mc_texupload, mc_corpus, perf_draw — PASS.

### Build iOS
- Build lại Release trong thư mục tạm, artifact chép về `build-iphoneos/libtglmt.dylib` (9,1MB arm64, minos 16.0, 0 symbol glslang/spirv_cross) + `libtglmt.a`. **Chưa có nhãn `A11_DEVICE`** cho mọi fix phiên này — cần user chạy lại (kỳ vọng: `thrMs` giảm mạnh từ 8,9ms/f, hết chớp cỏ/nước dưới biển ở vanilla, menu bớt ám xanh).
- Đĩa `/Volumes/project` còn ~625MiB trống.

---

## Session 2026-12-13 (phiên 6) — Fix nốt 2 regression tess raw + patch factor (a) + build libtglmt iOS arm64 cho máy thật

### Regression 1: `test_tess_vs_capture_apple` rơi legacy (đã fix)
- Nguyên nhân: keepActive (phiên 2026-12-10 (2)) loại varying inactive `tcBias` khỏi reflection TES inputs → varSeq TCS≠TES → `forceLegacyAll`; đồng thời SPIRV-Cross prune `tcBias` khỏi struct `TGLMT_TEIn` nên offset `gl_Position` lệch so TCS (32B vs 24B) — raw cũ chỉ "đúng" nhờ dữ liệu test trùng hợp.
- Fix (`src/gl/gl_program.cpp`): helpers `ParseTessStructFields`/`AlignTessInStruct` (đặt trước `CheckStageArgumentTables`) parse khai báo từng field của `TGLMT_TCOut`/`main0_patchOut` phía TCS, kiểm tra field TES là subsequence khớp tên+kiểu, chèn field thiếu nguyên văn vào `TGLMT_TEIn`/`main0_patchIn` đúng thứ tự; varSeq đổi từ bằng.nhau sang subsequence. Không xếp được → ép legacy như cũ. `patchedTesMsl` mang vào đường gán `pr.tessEvalMSL`.
- Kết quả: `test_tess_vs_capture_apple` PASS toàn bộ (raw assertion + tới MRT/instancing, exit 0). Nhãn `OTHER_GPU`.

### Regression 2: `test_tess_raw_input_apple` ra nền trống (đã fix)
- Chẩn đoán bằng probe (đã xoá): draw chạy tới cùng (raw=1, đủ pipeline) nhưng tam giác pixel = (0,0,0,0): TES gate `cp = gl_in[0].gl_Position.z > 0.2` bằng 0 vì VS capture đọc gl_Position **nguyên bản** (z=0.0 theo ngữ nghĩa GL clip) — đúng spec, khác bản cũ dựa vào z đã-convert bị leak (D-015 audit đã bỏ leak đó). Fix: test đặt VS z=0.5 (`tests/integration/test_tess_raw_input_apple.cpp`, kèm comment giải thích). PASS, nhãn `OTHER_GPU`.

### Regression 3 (phát hiện thêm khi chạy suite): `test_tess_tri_cp_apple` fail text-patch (a)
- Nguyên nhân: patch (a) đòi buộc ≥1 truy cập `.insideTessellationFactor[0]` (`hits=0` → fail link) — nhưng adapter nay biên dịch TES với domain thật nên đã phát Triangle+scalar sẵn, và TCS của test không ghi inner level. Fix (`src/gl/gl_program.cpp` patch (a)): bỏ điều kiện `hitIn==0`, chỉ fail khi còn sót truy cập `[` trên field scalar sau khi thay (vẫn bắt được mọi dạng trượt thật). PASS, nhãn `OTHER_GPU`. Đã bisect xác nhận fail này có từ trước cả patch alignment (tắt patchedTesMsl vẫn fail y hệt).

### Build iOS cho máy thật (user yêu cầu)
- Đĩa `/Volumes/project` chỉ còn ~934MiB trống nên build ở thư mục tạm trên đĩa hệ thống (`/var/folders/.../T/opencode/build-iphoneos`, 4,8GiB trống) bằng đúng cấu hình `make lib-ios` (toolchain `apps/aquarium/ios_toolchain.cmake`, `TGLMT_APPLE_METAL=ON`, tests OFF, minos 16.0) + `CMAKE_BUILD_TYPE=Release`.
- Artifact chép về `build-iphoneos/` (đúng chỗ Makefile tìm): `libtglmt.dylib` 9,1MB Mach-O arm64, `LC_BUILD_VERSION minos 16.0`, `nm -gU` = 0 symbol spirv_cross/glslang, 2307 symbol `gl*`; `libtglmt.a` 15MB (đã merge glslang/SPIRV-Cross).
- **Chưa có nhãn `A11_DEVICE`** — artifact mới build xong, cần user cài vào launcher/Witch chạy lại trên iPhone 8 Plus rồi đối chiếu log (kỳ vọng: hết `viewWidth`/`nightMixer`, BSL qua `composite5`/`deferred`, flicker giảm — đọc `texWait/bufRot` trong dòng `ir` mới).

### Kiểm chứng (test ID + output thật)
- Tess Metal (`OTHER_GPU`): `test_tess_vs_capture_apple`, `test_tess_raw_input_apple`, `test_tess_tri_cp_apple`, `test_tess_draw/patch/quad/spacing/cull/clip_distance/mrt_msaa_depth/gl_in_basevertex/instance_id/raw_resources_apple`, `test_tess_spirv_raw` — tất cả exit 0. `test_device_suite_apple` PASS.
- `ctest` build-work (Null) sau mọi thay đổi: **229** — đếm bằng script **143 passed + 86 skipped + 0 failed**. Nhãn `REFERENCE_ONLY`.

### Trạng thái / bước tiếp theo
1. User: chép `build-iphoneos/libtglmt.dylib` mới vào Witch/launcher → chạy MC 1.21.11 + BSL trên A11 → gửi `latestlog.txt` mới để chốt nhãn `A11_DEVICE` và đọc counters flicker (`texWait`, `bufRot`, `thrMs`).
2. Đĩa `/Volumes/project` còn ~550MiB trống sau phiên này (build dirs sinh thêm object) — cân nhắc dọn `build-work` (6,8GB) khi không cần.

---

## Session 2026-12-12 (phiên 5) — Log mới nhất: còn mỗi lỗi tail-rewrite (đã có fix trong source, chờ rebuild); đối chiếu docs glslang/SPIRV-Cross và sửa 3 điểm tích hợp; fix flicker còn lại (pool stamp index/SSBO/atomic + guard texture level>0)

### Phân tích logTGLMT/latestlog.txt (5653 dòng, build `143.d77990f+dirty`, đếm bằng script)
- Lỗi shader duy nhất còn lại đúng như phiên 4 mô tả: `use of undeclared identifier 'viewWidth'/'viewHeight'` (composite5) và `'nightMixer'` (deferred) — bằng chứng dòng lỗi trong `latestlog.txt:3331,4816,5112`. Fix tail-rewrite đã có trong source từ phiên 4 (`src/gl/glsl_to_msl_spirv.cpp`, tính lại bodyOpen/bodyClose từng member) và được đối chiếu lại ở phiên này: đúng cho mọi member (kể cả inactive/bool). **Dylib trên máy user chưa chứa fix này** — cần `make lib-ios` lại rồi đo A11.
- Đường vẽ đã sạch ở cửa sổ đo: `noPipe=0, noProg=0, noTgt=0, misc=0, hazard=0` mọi frame line (37 dòng), `custom pipeline error`=0, lỗi stride=0, `drawCB status=`/`FIRST drawCB fault`=0 ⇒ loại trừ giả thuyết cả command-buffer bị GPU loại bỏ trong run này.
- Dấu hiệu flicker còn lại trong counters: `texWait=5` (guard race texture đã bắn 5 lần), `bufRot=2968` (~2/frame), `gpuswap` 64 lần (đều lúc khởi tạo FBO/texture lớn).

### Docs glslang + SPIR-V/SPIRV-Cross chính thức → `docs/GLSLANG_SPIRV_INTEGRATION.md`
- Đã tải/đọc glslang README (mục *Programmatic Interfaces*) + `ShaderLang.h` vendored, SPIRV-Cross README (Reflection API, *Clip-space conventions*, security note: SPIRV-Cross không phải validator — SPIR-V tự sinh từ glslang nên không cần `spirv-val`) + `spirv_msl.hpp/spirv_glsl.hpp` vendored. SPIR-V spec đối chiếu các điểm liên quan (OpenGL client → SPIR-V 1.0 là chuẩn theo glslang StandAlone); không vendored bản spec đầy đủ vì dung lượng đĩa.
- Ba sai lệch tích hợp đã sửa trong `src/gl/glsl_to_msl_spirv.cpp`:
  1. `setEnvInput(..., 100)` (`:1322`) — tham số là phiên bản ngữ nghĩa ARB_gl_spirv, mẫu chuẩn luôn là 100; cũ truyền `#version` GLSL (330–460) làm `#define GL_SPIRV 460` sai ngữ nghĩa.
  2. `mo.texture_1D_as_2D = true` (`:1446`) — reflection luôn khai sampler1D là texture2d nhưng SPIRV-Cross mặc định phát `texture1d` thật.
  3. `vertex.fixup_clipspace = true` qua `set_common_options` (`:1462`) thay text-patch clip-z tự chèn (đã xoá khối cũ; vòng lặp cũ còn mang lỗi stale-window `bodyClose` cho biến thứ hai đúng lớp lỗi tail-rewrite). TCS không bị ảnh hưởng (guard `capture_output_to_buffer` trong `emit_fixup`).
  - Kèm fix `RewriteLocn` không khớp dạng gộp `[[user(locnN), flat]]` (`:1059`) — pattern cũ đòi đủ suffix `)]]` nên dạng gộp bị bỏ qua im lặng, ngược comment.
- Phần text-patch giữ nguyên có lý do (không có API upstream tương đương cho ABI nội bộ): gom plain-uniform buffer(16), chèn param atomic, hạ dual-source color. Ứng viên dọn dẹp sau: `rename_entry_point` thay rename text entry/struct.

### Flicker còn lại — nguyên nhân + fix
1. **Pool buffer: index/SSBO/atomic bind không đóng dấu `usedGen`** (phiên 3 mới đóng dấu vertex). `FlushBufferStaging` thấy slot "rảnh" theo gen cũ và ghi đè dữ liệu CB đang bay còn đọc. Fix: helper `StampBufferPoolGen` (`src/gl/gl_apple_draw.cpp:242`) dùng ở vertex (`:3239`), index fast-path (`:4115`), SSBO (`:3601`), atomic (`:4054`), và đường tess vertex/index (`:1328,1378,1688,1731`).
2. **Guard in-flight của texture chỉ có ở đường staged level 0**; các đường ghi tức thì level>0 (TexSubImage2D/TexImage2D ghi thẳng GPU — gồm cả đường Voxy upload mọi mip, DSA, ClearTex, cube-face) bỏ qua guard nên `replaceRegion` đổi nội dung texture mà CB đã commit còn đang sample. Fix: `Context::WaitTextureInflightRead` (`include/tglmt/Context.h:1213`, định nghĩa `src/gl/gl_texture.cpp:139`) dùng chung cho FlushTextureStaging (`:160`) và 6 điểm ghi tức thì (`:805,861,1375,1445,3023,3508`).
- Chưa xử lý (ghi nhận, cần số đo A11): đường tess SSBO/atomic và compute dispatch vẫn bind `bo.gpu` không đóng dấu; realloc texture đang được sample trong encoder đang mở (gpuswap) chỉ flush khi texture là color attachment.

### Kiểm chứng (test ID + output thật)
- Test mới `tests/unit/test_spirv_adapter_docs_fixes.cpp`: FAIL đúng 3 assert trước fix (fixup chuẩn, không còn text-patch clip-z, sampler1D→texture2d) → PASS sau. Nhãn `REFERENCE_ONLY`.
- Test mới `tests/integration/test_pool_stamp_texture_guard_apple.cpp`: FAIL trước fix đúng 2 assert (`slot=3 kỳ vọng=4` — gen mốc flush vs mốc bind; `texWaitStall delta=0`) → PASS sau. Phần pool ép nhánh xoay bằng cách giữ `cbCompleted=0` để xác định, không phụ thuộc tốc độ GPU. Nhãn `OTHER_GPU`.
- `ctest` build-work (Null): **229/229** — script đếm **143 passed + 86 skipped + 0 failed**. Nhãn `REFERENCE_ONLY`.
- Metal macOS (`OTHER_GPU`): `test_device_suite_apple` (78), `test_tess_draw/cull/quad/clip_distance`, `test_stride4_pipeline_apple`, `test_cube_orientation_apple`, `test_copy_tex_image`, `test_mc_texupload_apple`, `test_texture_apple`, `test_legacy_mip_apple`, `test_mc_mipmap(_views)_apple`, `test_get_texture_mip_apple`, `test_texture_array_apple`, `test_3d_texture_apple`, `test_gpu_triangle_apple` đều PASS.
- **Regressions có từ trước phiên này (đã bisect loại trừ thay đổi phiên này):** `test_tess_vs_capture_apple` FAIL "không đi raw (fallback legacy)" — nguyên nhân cụ thể: keepActive của phiên 2026-12-10 (2) loại varying inactive `tcBias` khỏi reflection TES inputs → lệch sequence TCS-outputs/TES-inputs ở `gl_program.cpp` varSeq check → ép legacy (an toàn nhưng mất raw). `test_tess_raw_input_apple` FAIL `mid=(0,0,0,0) raw=1` (chưa rõ nguyên nhân; không tạo customPSO nào). Cả hai fail y hệt khi tắt fixup_clipspace / tắt grouped-rewrite; `setEnvInput` chỉ là cờ nonzero trong glslang (`iomapper.cpp`) nên 100 vs 460 không đổi hành vi. Cần session riêng xử lý interstage reflection cho tess.

### Trạng thái / bước tiếp theo
1. **Build lại dylib**: `make lib-ios` → chạy lại BSL/MakeUp trên A11. Kỳ vọng: hết `viewWidth`/`nightMixer`, BSL qua `composite5`+`deferred`; đọc `texWait/bufRot` mới để xác nhận flicker giảm. Mọi fix phiên này mới ở `REFERENCE_ONLY`/`OTHER_GPU`, **chưa có nhãn `A11_DEVICE`** ⇒ `PARTIALLY_IMPLEMENTED`.
2. Regression tess raw (2 test trên): sửa semantics interstage reflection (cho phép TCS output thừa không được TES đọc nếu offset vẫn khớp, hoặc ép SPIRV-Cross giữ inactive varying) — việc riêng, chưa làm.
3. Dọn dẹp text-patch entry rename bằng `rename_entry_point`/`set_name` (ghi trong `docs/GLSLANG_SPIRV_INTEGRATION.md`).

---

## Session 2026-12-11 (phiên 4) — Log sau rebuild: BSL tiến xa hơn rồi fail tail-rewrite; kiểm chứng ám xanh menu

### Đã xác nhận dylib trên máy là bản ĐÃ rebuild (bằng chứng trong log mới)
- Dòng `ir` chứa `pipeMs/uniMs/uboMs/sampMs/idxMs/thrMs/strExp` (chỉ code phiên 3 mới có); `strExp=134`, lỗi "stride is not a multiple of 4" = 0, `custom pipeline error` = 0, `noPipe=0`, `glerr` = 0. Ảnh trong game FPS 27–50 (trước 16–18), mặt nước hiện ổn định.
- BSL không còn lỗi keyword/const-ref; nay fail ở `composite5`: `use of undeclared identifier 'viewWidth'/'viewHeight'`; MakeUp-UltraFast fail ở `deferred` VS: `use of undeclared identifier 'nightMixer'` (`latestlog.txt:2242,4816` bản mới).

### Nguyên nhân + fix: cửa sổ rewrite uniform bị ngắn dần ở đuôi thân entry
- Vòng fusion plain-uniform tính `bodyClose` MỘT lần rồi lặp `ReplaceIdent` cho từng member; mỗi lần thay `<name>`→`tglmt_u.<name>` text dài ra (+8/lần) nên các member sau bị cắt đuôi — uniform dùng ở cuối `main` (nightMixer/viewWidth) không được rewrite, sót tên trần ⇒ MSL compile fail. Dump log minh chứng: cùng một lời gọi mà `tglmt_u.dayMixer`/`tglmt_u.dayMoment` đã rewrite còn `nightMixer` trần.
- Fix: `src/gl/glsl_to_msl_spirv.cpp` — tính lại `bodyOpen/bodyClose` cho từng member trong vòng lặp. Test mới `tests/unit/test_spirv_uniform_tail_rewrite.cpp` (uA dùng 80 lần đầu thân, uB chỉ dùng dòng cuối): FAIL trước fix đúng 2 assert về uB, PASS sau fix. **Bản dylib trên máy chưa có fix này** (sửa sau lúc user build) — cần build lại lần nữa.

### Ám xanh nền menu: không tìm thấy lỗi TGLMT
- Subagent đối chiếu asset vanilla 1.21.11: 6 mặt panorama PNG vốn là **cảnh đêm** (trời tối ≈ (2,2,4), có trăng (219,230,255)); shader panorama không có uniform thời gian/fog.
- Test mới `tests/integration/test_cube_orientation_apple.cpp` (Metal macOS, `OTHER_GPU`): mã hoá mỗi mặt cube theo (mặt,cột,hàng), kiểm 6 hướng trục + 24 hướng chéo — **30/30 khớp GL Table 8.19** (chọn mặt + (s,t) trong mặt). Upload byte-order/mip/face-order qua đó cũng được loại trừ gián tiếp (màu decodé đúng từng mặt).
- Kết luận: ám xanh nhiều khả năng là đúng ngoại hình gốc của panorama 1.21.11. Chưa đối chiếu từng pixel với bản desktop cùng góc spin — nếu user chụp desktop thấy cảnh ngày/khác hẳn thì gửi ảnh để đối chiếu tiếp. Nhãn: `NOT_VERIFIED` cho khẳng định "đúng gốc" ở mức pixel-perfect, nhưng không còn giả thuyết lỗi TGLMT khả thi nào đứng được.

### Kiểm chứng
- Test mới PASS: `test_spirv_uniform_tail_rewrite`, `test_cube_orientation_apple` (Metal).
- `ctest` build-work: **227/227** — script đếm **142 passed + 85 skipped + 0 failed** (skipped +1 là cube test trên Null). Nhãn `REFERENCE_ONLY`; cube test nhãn `OTHER_GPU`.

### Trạng thái / bước tiếp theo
1. **Build lại dylib lần nữa** (để có fix tail-rewrite) → thử BSL/MakeUp lại trên A11; nếu shaderpack còn fail ở program khác, gửi dòng lỗi MSL đầu tiên (pattern còn lại đã biết: keyword ở struct-member, mảng const-ref).
2. Đọc counters mới trên máy: `thrMs` tích luỹ 4921ms/1500f ≈ 3,3ms/f hiện là nút lớn nhất đã đo được (chờ CB do frames-in-flight=4 trong khi game commit ~21 CB/frame; `encNew` đã giảm nhờ AttachToFBO có điều kiện). Đợt tối ưu 2 sẽ dựa trên `uniMs/sampMs/idxMs` của cùng log đó.
3. Ám xanh menu: so sánh với bản desktop cùng phiên bản 1.21.11 nếu còn nghi ngờ.

---

## Session 2026-12-11 (phiên 3) — Flicker nước/texture + Iris/BSL không bật được + hiệu năng + toàn vẹn test (4 subagent điều tra)

### Triệu chứng (bằng chứng: `logTGLMT/latestlog.txt` 15491 dòng + ảnh IMG_3629/3632/3633, iPhone 8 Plus, A11)
- Nước chớp nháy (cùng góc nhìn: có/không có mặt nước), nhiều texture khác cũng vậy; FPS ~18, CPU 100%, GPU ~50%.
- Iris 1.10.8 + BSL_v10.1.9: `Failed to create shader rendering pipeline` ngay program `deferred` (`latestlog.txt:13493-13502`).
- Perf counters: cửa sổ 600f cuối `dt=17188ms drawMs=5170 stallMs=307 noPipe=740(cộng dồn) mipBase=564659`; `glerr` 0x500 lặp trên glEnable/glDisable.

### Nguyên nhân gốc + fix (file:line)
1. **Shader BSL #1 — keyword C++ trong MSL.** Biến GLSL tên `new` (`bool new = texCoord.x > 0.5;`) được SPIRV-Cross giữ nguyên → Metal "expected unqualified-id". Fix: rename identifier trùng keyword Metal/C++ ở tầng SPIR-V (chỉ local Function-storage + tham số/hàm phụ; reflection không đổi) trong `src/gl/glsl_to_msl_spirv.cpp` (khối sau `set_msl_options`, chạy mỗi passAttempt).
2. **Shader BSL #2 — const-ref không bind được constant.** Helper nhận `thread const T&`, chỗ gọi truyền `tglmt_u.<field>` (constant buffer sau fusion) → "address space mismatch". Fix: `PatchConstRefParams` ngay sau `msl.compile()` (`glsl_to_msl_spirv.cpp`): `thread const T&` → by-value `T` (chỉ param đơn-token trong danh sách tham số; inout/mutable giữ nguyên; mảng const-ref là giới hạn đã ghi trong code). Cả 2 đường compile/re-emit cùng qua `ConvertImpl`.
3. **Flicker #1 — stride không phải bội 4.** VAO interleaved stride 27 (POSITION_COLOR_TEX_NORMAL) → iOS Metal từ chối PSO ("Vertex buffer stride is not a multiple of 4 bytes", 740 lần = đúng `noPipe` cộng dồn) và **không negative-cache** nên draw bị drop mọi lần thử + tốn compile fail mỗi draw. Fix: giãn buffer thành stride bội 4 ngay tại draw (cache theo contentGen trong `BufferObject.expanded*`, `include/tglmt/Context.h`; khối 2c trong `src/gl/gl_apple_draw.cpp`) + negative-cache pipeline ở Context (`pipe==nullptr` vẫn insert entry) + `kPipeCacheN` 8→32.
4. **Flicker #2 — pool buffer mốc usedGen lệch ≥1 CB.** Trước đây đóng dấu lúc flush (trước khi draw encode); nay đóng dấu tại điểm bind bằng gen CB sắp chứa draw (`gl_apple_draw.cpp` khối vertex-bind) và mốc flush đổi thành committed+1 (`src/gl/gl_buffer.cpp`).
5. **glEnable cap core bị chối oan.** `IsKnownEnableCap` thiếu CULL_FACE/POLYGON_OFFSET_FILL/LINE/POINT/DEBUG_OUTPUT_SYNCHRONOUS → glEnable bị INVALID_ENUM, cull/polygon-offset không bao giờ bật (`src/gl/gl_raster.cpp:40-60` + log hex khi chối). Kèm bug cùng lớp tìm thấy khi siết test: `glDrawBuffers` từ chối `GL_BACK` với n=1 trên default FB (GL 4.5+ §17.4.1 cho phép) — sửa ở `ValidateDrawBufferArray` (`src/gl/gl_framebuffer.cpp`).
6. **Alias-guard sai với extension đã lên core.** `glSampleCoverageARB` bị chặn vì GL_ARB_multisample không nằm trong kExts ở Core 4.6 dù `glSampleCoverage` là core. Fix: `CoreFnAvailable(fn)` (`src/core/VersionGate.cpp` + `include/tglmt/VersionGate.h`, tra bảng gate theo tên) + generator `tools/gen_ext_aliases.py` OR điều kiện core vào guard; đã regen `gl_ext_aliases_gen.cpp`.
7. **Hiệu năng (an toàn, đo được bằng counter):** `AttachToFBO` chỉ `FlushPendingEncoder` khi (tex,level,layer) thật sự đổi (`src/gl/gl_framebuffer.cpp`) — trước đây flush vô điều kiện kể cả re-attach trùng (~9 lần/frame); thêm timer `nsThrottle` luôn-đo + in `pipeMs/uniMs/uboMs/sampMs/idxMs/thrMs/strExp` vào dòng `ir` (`src/gl/glfw_shim.cpp`) để log thiết bị lần sau quy được 77µs/draw và phần chờ throttle (trước đây nằm ngoài mọi timer); `padBuf` UBO thành thread_local.

### Toàn vẹn test (subagent D rà soát; user yêu cầu kiểm tra trực tiếp)
- **P1 — hằng số sai dùng chung test+impl (PASS giả):** `CURRENT_TEXTURE_COORDS/CURRENT_RASTER_COLOR` hoán đổi 0x0B03/0x0B04 + nhãn SECONDARY sai (`src/gl/gl_get.cpp`, test `test_legacy_immediate`); subroutine stage pname lệch bậc 0x8DE5/0x8DE6/0x8E48/0x8E49 (`src/gl/gl_get_extra.cpp`, test `test_subroutine_api`); `FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE` trả 0x8DE1 thay vì GL_TEXTURE=0x1702 (7 site impl + 2 test). Mọi trị đối chiếu header sinh từ gl.xml trước khi sửa.
- **P2 — lỗi thật bị nuốt thành SKIP:** 9 site đổi sang FAIL (BuildProgram hỏng trong `test_core_draw`/`test_core_uniform_entrypoints`, fixture MSL compile hỏng trong `test_gpu_triangle_apple`, FBO tự dựng incomplete trong mdi/depth_only/query_samples, MSAA target nil sau khi pipeline OK, mesh compile/pipeline nil sau supportsMesh=true trong `test_gs_mesh_apple`). Giữ SKIP chỉ cho thiếu capability thật (no MTL device, fixture file vắng, constraining phần cứng đã query).
- **P3 — cổng rỗng/thiếu tool vẫn PASS:** `test_mc_corpus` thêm ngưỡng `pairs>=35` + convert mọi VS orphan (`debug_point.vsh` trước đây bị bỏ qua âm thầm — nay in "1 VS-only orphan"); `GLSLProbeRunAll` trả -1 khi thiếu Metal toolchain (caller SKIP 77; `tools/glsl_probe` exit 2); các helper Metal-compile trong `test_glsl_builtin_legacy/modern_io`, `test_frag_out_scalar`, `test_helper_overloads`, `test_pack_regressions`, `test_converter_aquarium` đổi sang SKIP 77 khi thiếu tool; ngưỡng `all.size()>=328` cho cổng coverage.
- **G1/§3 — smoke-only + hằng viết tay sai:** siết `test_ext_aliases` (mỗi cụm alias drain lỗi rồi assert glGetError==0 — nhờ đó lộ 4 lỗi thật ở mục 5/6 trên + 2 lỗi dùng sai hằng số ngay trong test: 0x0202 thay vì SRC_ALPHA, DrawBuffers trên default FBO), `test_enum_exts` (đọc lại TEXTURE_MIN_FILTER, check lỗi copy/draw), `test_draw_buffers2_p8` (assert COMPLETE theo spec); sửa trị thật tại `test_enum_behavior` (packed attrib types, REPLACE/NOTEQUAL, thêm readback dpfail/dppass), `test_texture_3d_types` (R16UI=0x8234; RED+DOUBLE thay nhãn R32F bịa), `test_debug_p4` (GL_TEXTURE=0x1702), `test_core41_contract` (RED_INTEGER=0x8D94), `test_fbo_completeness` (DEPTH_COMPONENT24=0x81A6), nhãn usage-hint sai ở 4 file.

### Kiểm chứng (test ID + output thật, mọi con số do script đếm)
- Test mới: `test_spirv_keyword_constref` (FAIL trước fix đúng 3 assert keyword/const-ref → PASS sau fix gồm cổng `xcrun metal`); `test_stride4_pipeline_apple` (Metal macOS PASS: pixel đỏ + `strideExpanded` tăng; lưu ý macOS validation lỏng hơn iOS nên bằng chứng nil-PSO là log A11, test khoá bằng counter giãn + pixel).
- `ctest --test-dir build-work -j8`: **225/225** — đếm bằng script: **141 passed + 84 skipped + 0 failed**, `Total Test time = 68.34 sec`. Nhãn `REFERENCE_ONLY`.
- build-metal-lib (OTHER_GPU, Mac Metal): `test_device_suite_apple` **78/78**, `test_stride4_pipeline_apple` PASS, `test_tess_cull_apple` PASS, `test_argument_table_limits` PASS, `test_mc_corpus` **35/35** (+orphan), `test_glsl_coverage` **324/324**, `test_water_translucent_apple` PASS.

### Trạng thái / NOT_VERIFIED
- `PARTIALLY_IMPLEMENTED`: mọi fix trên có test PASS ở REFERENCE_ONLY/OTHER_GPU; **chưa có nhãn `A11_DEVICE`** — bắt buộc build lại `libtglmt.dylib` từ cây này và đo lại trên iPhone 8 Plus (kỳ vọng: hết dòng `custom pipeline error` lặp, nước không chớp, BSL qua được `deferred`, đọc `thrMs/pipeMs/...` từ dòng `ir` mới để quyết định đợt tối ưu tiếp theo: uniform-generation skip dựng staging + dirty-check bind — cố ý chưa làm đợt này vì rủi ro stale thầm lặng phải đo trước).
- Giới hạn còn lại đã biết: keyword ở struct-member/toàn cục (phase 2, chưa làm), tham số mảng const-ref, error-code INVALID_ENUM-vs-OPERATION ở vài nhánh DrawBuffer cũ giữ nguyên, `GL_TEXTURE_CUBE_MAP`-style cap chưa chốt.
- Backlog test từ subagent D chưa làm đợt này: mustContain cho coverage GLSL (G2), oracle pixel tuyệt đối cho tess spacing (G3), biến thể macro lẫn (G4), quét hex→symbolic toàn bộ + script CI đối chiếu gl.xml (§3 gốc rễ: 5995 hex literal), tách bạch "passed chỉ phần Null" trong số liệu báo cáo (P3 phần đếm).
- Đĩa còn ~1.2GB trống; không tạo build dir mới.

### Bước tiếp theo
1. Build lại dylib cho launcher → chạy lại trên A11: xác nhận 3 mục (nước hết chớp, BSL load được, `noPipe` đứng yên + đọc counters mới).
2. Nếu BSL còn fail ở program khác: lấy dòng lỗi MSL đầu tiên trong log mới (đã có pattern rename/const-ref để mở rộng phase 2 nếu cần).
3. Đợt tối ưu 2 theo số đo counters mới (uniform-gen/dirty-bind/prescan-index).

---

## Session 2026-12-10 (phiên 2) — Fix crash khởi động MC 1.21.11: FS input inactive (`texCoord0`) bị từ chối link ở đường SPIR-V

### Triệu chứng (bằng chứng: `logTGLMT/latestlog.txt` + `crash-2026-12-11_06.29.27-client.txt`, iPhone 8 Plus, Witch 0.0.6, dylib build `143.d77990f+dirty`)
- `Couldn't compile program for pipeline minecraft:pipeline/text_background: … Log output: error: fragment input not written by vertex: texCoord0` (`latestlog.txt:644-645`)
- `Failed to load required shader programs: - minecraft:pipeline/text_background` → crash `Unexpected error` lúc reload đầu tiên.
- Kèm theo: `Couldn't find source for VERTEX/FRAGMENT shader (minecraft:core/gui)` và `(minecraft:core/position_tex_color)` (`latestlog.txt:647-663`).

### Nguyên nhân gốc (đã tái hiện bằng test trước khi sửa)
- Shader 1.21.11 `rendertype_text_background.fsh` khai `in vec2 texCoord0;` nhưng **không đọc** nó trong `main` (inactive input); `.vsh` không output `texCoord0`. Desktop GL cho link OK: chỉ input **active** mới bắt buộc khớp VS output.
- Converter handmade đã strip FS input không dùng (`src/gl/glsl_to_msl.cpp:11606-11671`, comment nêu đúng ca này) — nhưng `#version 330` core đi đường SPIR-V (D-015: VS/FS core ≥330 SPIRV-only), và adapter SPIR-V (`src/gl/glsl_to_msl_spirv.cpp`) chỉ lọc active cho sampled/storage image, uniform/storage buffer, atomic (`:1418-1424`) mà **không lọc `stage_inputs`/`stage_outputs`** ⇒ reflection còn `texCoord0` dù SPIRV-Cross đã prune khỏi MSL (dump thực tế: `TGLMT_FIn` chỉ có `vertexColor`) ⇒ varying-matching ở `src/gl/gl_program.cpp:1766-1778` từ chối link.
- Corpus trong repo là 26.1.2 (fsh không còn khai `texCoord0` thừa) nên `test_mc_corpus` không bắt được.

### Fix (`src/gl/glsl_to_msl_spirv.cpp:1425-1436`)
- Thêm `keepActive(res.stage_inputs)` + `keepActive(res.stage_outputs)` ngay sau các `keepActive` sẵn có, cùng cơ chế `get_active_interface_variables()`. SPIRV-Cross force-enable mọi VS output (output chỉ khai báo vẫn có thể được stage sau đọc) nên lọc outputs là no-op cho VS, đúng ngữ nghĩa cho FS output không ghi; inputs chỉ giữ biến được đọc thật trong code tới được từ entry point.
- Không nới lỏng varying-matching: input **active** mà VS không ghi vẫn fail (negative control trong test).

### Kiểm chứng (test ID + output thật)
- Test mới `tests/regression/test_regression_inactive_fs_input.cpp`: case tối thiểu (inactive `texCoord0` → link PASS + MSL không còn field), case nguyên bản 1.21.11 `rendertype_text_background` (inline `#moj_import` từ corpus → link PASS), negative control (input active thiếu VS output → link FAIL đúng thông điệp). **FAIL trước fix** với đúng chuỗi lỗi của device (`error: fragment input not written by vertex: texCoord0`, cả 2 case dương), **PASS sau fix** (exit 0).
- MSL của cặp 1.21.11 (dump qua test): `xcrun -sdk macosx metal -c` biên dịch sạch cả VS lẫn FS; FS MSL không chứa `texCoord0`. Nhãn: Metal compiler phía macOS (`OTHER_GPU` phía trình biên dịch, chưa phải chạy GPU).
- `ctest --test-dir build-work -j8`: **223/223** — đếm bằng script: **140 passed + 83 skipped (đúng nghĩa, exit 77) + 0 failed**, `Total Test time = 39.74 sec`. Nhãn `REFERENCE_ONLY` (Null backend).
- `build-metal-lib` (`TGLMT_APPLE_METAL=ON`): `test_device_suite_apple` **78 pass, 0 fail, 0 skip** + test hồi quy mới PASS sau fix. Nhãn `OTHER_GPU` (Mac Metal).
- `test_mc_corpus` PASS (`pairs=35 ok=35 variants=40 convertFail=0 linkFail=0 post=9/9`); `test_tess_spirv_raw`, `test_compute_spirv_raw`, `test_raw_abi_slots`, `test_dual_source` PASS.

### Về 2 lỗi `gui` / `position_tex_color` "Couldn't find source"
- Đối chiếu source 1.21.11 (`GlDevice.compileShader`: source lấy qua `ShaderSource.get(id,type)`, null → INVALID + log; `ShaderManager.apply`: gom mọi pipeline invalid vào `failedLoads` rồi mới ném `Failed to load required shader programs`): thông điệp fatal trong log **chỉ liệt kê `text_background`** ⇒ hai pipeline `gui`/`mojang_logo` vẫn hợp lệ tại thời điểm `apply` kiểm tra (cache từ lần compile lúc khởi động). Các dòng "Couldn't find source" xuất hiện ngay trước FATAL, sau khi `apply` gọi `clearPipelineCache()` — lazy-recompile trên đường recovery chạm `defaultShaderSource` cũ. Mẫu này cũng xuất hiện trong các log crash khác (NeoForge/Pojav) mỗi khi một pipeline required đầu tiên fail. Kết luận: triệu chứng phụ của lần reload đầu fail, không phải lỗi TGLMT độc lập; sửa `text_background` là gỡ nút thắt. **Chưa xác minh trên thiết bị** sau fix.

### Trạng thái / NOT_VERIFIED
- `PARTIALLY_IMPLEMENTED`: inactive FS input ở đường SPIR-V đã link đúng spec + có test PASS (Null + Metal compile + Mac GPU device-suite không hồi quy). Chưa có nhãn `A11_DEVICE`: **bắt buộc** build lại `libtglmt.dylib` từ cây nguồn hiện tại, cài vào Witch, chạy lại MC 1.21.11 trên iPhone 8 Plus và đối chiếu log (kỳ vọng: không còn `text_background` link fail; xác nhận luôn số phận 2 dòng `gui`/`position_tex_color`).
- Đĩa: về ~1.7GB trống sau phiên này (đã dọn 226 binary thừa trong `build-metal-lib` do build toàn bộ test một lần; không tạo build dir mới).

### Bước tiếp theo
1. Build lại dylib cho launcher từ nguồn đã fix → test trên A11 thật (nhãn `A11_DEVICE`), cập nhật mục này.
2. Nếu trên máy còn pipeline nào fail vì inactive IO ở stage khác (GS→FS ở `gl_program.cpp:707`, TES→FS), áp cùng nguyên tắc active-reflection thay vì nới matching.

---

## Session 2026-12-10 — D-015: audit toàn diện + fix lỗi nghiêm trọng, glslang/SPIRV-Cross đúng cách

### Đã làm (file:line)
- **Shader routing** (`src/gl/gl_shader.cpp:114-210`): bỏ substring-match trên
  error text của glslang. Parse `#version`/profile/subroutine từ source trước
  khi gọi SPIRV. VS/FS core ≥330: SPIRV-only, lỗi cứng. TCS/TES/compute:
  SPIRV-Cross subset chưa phủ (gl_InstanceID trong tess, gl_in block) nên
  fallback handmade CÓ LOG (link ép legacy khi trộn ABI qua `forceLegacyAll`).
  Legacy <330/compat/subroutine đi thẳng handmade. ES fail rõ (A5).
- **SPIRV-Cross đúng target** (`src/gl/glsl_to_msl_spirv.cpp:1366`): set
  `platform=iOS` khi build iOS (trước mặc định macOS), giữ MSL 2.2.
  Whitelist toàn bộ internal-param `spv*` (drawIndex/bufferSizes/swizzle/
  viewMask/dynamicOffsets + tess) ở mọi stage, reserve slot khi đụng user
  block, recompile lần 2; swizzle/viewMask/dynamicOffsets fail rõ thay vì
  phát MSL vỡ. Location seed đếm slot thật (mat/array). Block offset dùng
  DecorationOffset/ArrayStride/MatrixStride. Sampler array/separate-sampler
  reflection đúng. Toàn bộ ConvertImpl bọc try/catch (exception không bay
  qua C ABI). Clip-z cho raw TES (trước bị sót).
- **Link** (`src/gl/gl_program.cpp`): sửa nullptr-deref trong `forceLegacyAll`;
  VS capture bỏ đổi clip-z sớm (TCS/GS đọc gl_Position nguyên bản), GS
  passthrough + legacy TES đổi đúng 1 lần ở output; raw tess so THEO TÊN
  thay vì chỉ stride (lệch thứ tự → legacy); mọi text-patch MSL verify-hit
  (trượt có điều kiện bắt buộc → link fail có infoLog), nhưng biến bị
  SPIRV-Cross prune khỏi MSL thì không fail oan; FS separable cũng re-emit;
  subroutine compute có reflection + dispatch qua helper.
- **Metal bridge** (`src/metal/AppleMetalBridge.mm`): pipeline-cache key
  bằng serial thay con tr.pop (6 đường) + thêm `normalized` vào
  makeCustomPipeline key; encoder tự endEncoding khi huỷ (hết abort do
  early-return); clearBuf thành pool chống race; uploadTexBytes tuân thủ
  flush-clear-batch + chờ clear trên iOS-shared; MSAA-array guard Apple7
  (A11 không có); stencil dùng cả front/back
  (`setStencilFrontReferenceValue:backReferenceValue:` — tên selector cũ
  bịa không tồn tại trong SDK).
- **Context/draw** (`src/core/Context.cpp`, `src/gl/gl_apple_draw.cpp`):
  counters thành shared_ptr + destructor chờ hết CB đang bay (hết
  use-after-free của completed-handler); CommitAndWait flush cả render
  encoder; gán `lastReadGen` tại điểm sample (guard trước là dead code);
  encoder không reuse xuyên thay đổi depth attachment; sampler cache key
  full-params (bỏ XOR-pack va chạm) + đọc MIN_LOD/WRAP_R; fallback-zero
  buffer theo đúng size block; bind spvDrawIndex/spvBufferSizeConstants;
  fallback context thread_local + sở hữu theo thread; ring 5→16 slot.
- **GL core**: `glGetDoublev` tràn stack bằng API hợp lệ → buffer tạm đúng
  số phần tử (`src/gl/gl_get.cpp:678`); không-context thì GateCheck đóng
  (`src/core/VersionGate.cpp:62`); GetProcAddress + ext-alias wrappers chỉ
  chạy khi extension được advertise (sinh bảng từ gl.xml); buffer
  offset/size âm, hex sai hàng loạt theo registry; Bpp(format,type) đúng
  type; glLineStipple nối implementation thật; validation hàng loạt
  (raster/texture/sampler/framebuffer/draw-indirect Gen-Delete...);
  name-stack/attrib-stack/SELECT-gating theo spec §5.2 (test cũ khoá hành
  vi sai đã viết lại theo spec).
- **Build/tests**: third_party thành submodule thật (gitlink
  glslang 9dbe42fa + SPIRV-Cross 57e4efcc cherry-pick từ origin/main,
  trước đây untracked); CMake thiếu third_party khi option ON →
  FATAL_ERROR (`CMakeLists.txt:68`) thay vì im lặng dùng handmade; static
  `.a` tự chứa qua libtool merge (trước còn 67 undefined symbol);
  symbol glslang/spirv_cross khỏi .dylib: 1766 → 0 (hidden visibility);
  xoá dead `src/compiler/backend/glslang/` (0 caller); CTest
  SKIP_RETURN_CODE 77 + 111 chỗ skip return 77 (trước tính PASS giả).
- **Generator bug**: `tools/gen_ext_aliases.py` dao động 719↔104 wrapper
  tuỳ trạng thái file đích (đếm khai báo là định nghĩa) → sửa điều kiện
  thành chỉ tính ĐỊNH NGHĨA, chạy 2 lần md5 giống nhau; regen
  gen_c_exports/gen_stubs, cả hai `--check` OK (c_exports từ 545 → 1165
  ext entry trong bảng proc).

### Kiểm chứng (test ID + output thật)
- `ctest -j8` build-work (Debug, Null): **222/222, 0 failed** — trong đó
  **139 passed + 83 skipped đúng nghĩa** (SKIP_RETURN_CODE 77; trước đây
  83 test này báo PASS giả trên Null). Nhãn `REFERENCE_ONLY`.
- macOS GPU (`OTHER_GPU`), build-metal-lib bật tests: `test_device_suite_apple`
  **78 pass, 0 fail, 0 skip**; `test_tess_draw_apple PASS` (mid=(255,0,0,255));
  `test_blend_apple PASS`; `test_argument_table_limits PASS`.
- `nm`: .dylib còn 0 symbol spirv_cross/glslang exported; link thử chương
  trình rỗng với duy nhất `build-metal-lib/libtglmt.a` PASS (rc=0).
- Corpus: `test_mc_corpus` 35/35 cặp (sau fix pruned-attribute tolerance),
  `test_glsl_coverage` 324/324.

### Trạng thái / NOT_VERIFIED
- `PARTIALLY_IMPLEMENTED`: bool/half vector layout trong plain-uniform
  reflection (chưa chứng minh được layout struct khớp MSL thật, cần ca
  pixel/Metal-compile riêng); adjacency grouping khi không có GS;
  samplerBuffer fallback còn sai loại (cần bridge API tạo buffer-texture);
  tess input arraySize reflection (CP-array unsized) còn số giả 32;
  glGetStringi chưa lọc extension theo version (inventory không có dữ
  liệu min-version).
- `NOT_VERIFIED` trên A11 thật cho toàn bộ đợt này (`A11_DEVICE` chưa có);
  mọi kết quả trên là `REFERENCE_ONLY` (Null) hoặc `OTHER_GPU` (Mac).

### Blocker
1. Thiếu iPhone 8/X (A11) + Iris pack → chưa có nhãn `A11_DEVICE`.
2. Đĩa còn ~2.2GB — không tạo thêm build dir; mọi build dùng lại
   `build-work` / `build-metal-lib` sẵn có.

### Bước tiếp theo
1. Chạy Iris + pixel trên A11 (D14.9); đo để chốt bool/half layout bằng ca
   Metal-compile thật.
2. D14.8 phần còn lại: argument-buffer fallback khi >31 buffer.
3. Bridge API cho buffer-texture (samplerBuffer fallback đúng loại);
   lọc ext-list theo version khi có dữ liệu registry.

---

## Session 2026-11-28 — D14.8 preflight: sampler 16 / texture 96

### Đã làm (file:line)
- **Helper đếm/validate** (`include/tglmt/ResourceLimits.h`):
  `CountStageTableUse` đếm sampler state + texture slot theo reflection (bỏ
  `samplerBuffer` khỏi sampler count; tính image/buffer vào texture count).
  `ValidateStageTableUse` trả lỗi `HARDWARE_LIMITED` khi >16 sampler hoặc
  >96 texture.
- **Link preflight** (`src/gl/gl_program.cpp:727`): gọi trước khi compile MSL
  cho VS/FS (`:2002`), TCS/TES (`:1253`), compute (`:1394`), geometry
  (`:1453`). Shader vượt limit → `GL_LINK_STATUS=false`, infoLog rõ stage +
  số lượng + limit, không để Metal compiler abort.
- **Query limit** (`src/gl/gl_get.cpp:176`): `GL_MAX_TEXTURE_IMAGE_UNITS` =
  `kMetalMaxSamplersPerStage` = **16** (trước 32). Texture-only vẫn được
  preflight tới 96; combined texture units giữ 48.
- Test mới `tests/integration/test_argument_table_limits.cpp`: 16 sampler
  link PASS; 17 sampler FAIL với `HARDWARE_LIMITED`; helper 96/97 image và
  biên 16/96 PASS; query trả 16.

### Kiểm chứng (test ID + output thật)
- `ctest -j8` trong `build-work`: **222/222 PASS**, `Total Test time (real) =
  48.09 sec` — nhãn `REFERENCE_ONLY` (Null).
- `test_argument_table_limits` PASS trên macOS GPU: `[null]` + `[apple]`,
  16 sampler link compile 3 MSL library, 17 sampler fail preflight; output thật:
  `error: fragment dùng 17 sampler, vượt Metal sampler argument table (16) —
  HARDWARE_LIMITED` — nhãn `OTHER_GPU` cho phần apple.
- `test_glsl_coverage` 324/324 case PASS sau khi đổi query 16.
- `build-work` và `build-metal-lib` rebuild PASS.

### Trạng thái
- `HARDWARE_LIMITED` + preflight: sampler >16 / texture >96 bị chặn ở link;
  `GL_MAX_TEXTURE_IMAGE_UNITS` = 16. Đã xác nhận trên macOS GPU
  (`OTHER_GPU`), chưa trên A11.
- `PARTIALLY_IMPLEMENTED`: argument buffer fallback khi >31 buffer **chưa
  làm**; `GL_MAX_UNIFORM_BUFFER_BINDINGS` vẫn 36 và converter vẫn fail slot
  >30.
- `NOT_VERIFIED`: preflight/limit trên A11 thật; texture table 31 vs 96.

### Blocker
1. Volume `/Volumes/project` còn ~2.6GB — không build full test suite
   `TGLMT_APPLE_METAL=ON`; dùng `build-metal-lib` + test standalone.
2. Thiếu thiết bị A11 + Iris pack.

### Bước tiếp theo
1. D14.8 phần còn lại: argument buffer fallback khi >31 buffer (cần thiết kế
   argument encoder + bind path VS/FS/tess/compute).
2. Chạy Iris + A11; xác nhận texture table thật (31 hay 96).

---

## Session 2026-11-28 — D14.7c: raw tess VS capture/gl_in/gl_out/clip/indexed

### Đã làm (file:line)
- **VS capture cho raw TCS** (`src/gl/gl_program.cpp:648`): link chèn
  `struct TGLMT_TCIn` + `device TGLMT_TCIn* [[buffer(slot)]]` vào kernel
  `TGLMT_vs_capture`; slot trống **17..27**, lưu `rawTessCaptureSlot`.
  Capture ghi `_out.tglmt_position`/`tglmt_ptSize`/field theo tên; field lạ
  hoặc array → fallback legacy. Draw cấp `rawIn` (`inputVerts * stride`) và
  bind slot capture + TCS `spvIn` 22 (`src/gl/gl_apple_draw.cpp:1119,1268,1296`).
- **gl_in.length()** (`src/gl/glsl_to_msl_spirv.cpp:996`): chỉ trong TCS/TES,
  rewrite thành `gl_PatchVerticesIn` trước glslang (SPIRV-Cross raw không biết
  độ dài con trỏ). Link patch TES `uint gl_PatchVerticesIn = 0;` → `outCP`
  (`src/gl/gl_program.cpp:949`).
- **gl_out/gl_ClipDistance**: bỏ guard reject; SPIRV-Cross phát buffer
  `spvOut`/clip attribute; raw draw đã bind. **Indexed/baseVertex** raw: bỏ
  reject `rawTess && indexed` (`src/gl/gl_apple_draw.cpp:825`).
- **Stride interstage** (`src/gl/glsl_to_msl_spirv.cpp:406,525,1750`): parse
  định nghĩa MSL `TGLMT_TCOut/TCIn/TEIn` + alias `main0_patchOut/patchIn`;
  tính sizeof/align thay vì reflection `stage_outputs` (builtin block chứa
  member không active). Nếu TCS out/TES in lệch stride hoặc patch layout →
  `forceLegacyAll` (`src/gl/gl_program.cpp:844`).
- **Image reflection** (`src/gl/glsl_to_msl_spirv.cpp:671`): bỏ
  `readonly/writeonly/coherent/volatile/restrict/highp/mediump/lowp` sau
  `uniform` để `uniform readonly image2D uImg` giữ đúng binding/slot.
- **glslang atomic limits** (`src/gl/glsl_to_msl_spirv.cpp:271`):
  `SpirvResources()` đặt atomic counter binding/size tối thiểu desktop GL 4.6
  (8 binding, 16384 byte) thay default glslang 1 → FS atomic binding 3 raw.
- Test mới `tests/integration/test_tess_raw_input_apple.cpp`; thêm assertion
  raw vào `test_tess_vs_capture_apple`, `test_tess_cull_apple`,
  `test_tess_clip_distance_apple`, `test_tess_tri_cp_apple`,
  `test_tess_quad_apple`.

### Kiểm chứng (test ID + output thật)
- `ctest -j8` trong `build-work`: **221/221 PASS**, `Total Test time (real) =
  41.67 sec` — nhãn `REFERENCE_ONLY`.
- 13/13 test tess standalone trên macOS GPU (`OTHER_GPU`) PASS:
  `test_tess_raw_input_apple PASS (raw TCS gl_in + VS capture)`;
  `test_tess_vs_capture_apple PASS (VS capture + gl_in + indexed baseVertex +
  per-stage uniforms/samplers/UBO/SSBO/image/atomic + TCS gl_out->TES gl_in +
  FBO/MSAA/MRT + instancing)`;
  `test_tess_tri_cp_apple PASS (triangle domain, 2 patches, input CP 3 !=
  output CP 5)`; `test_tess_quad_apple PASS (quad domain, 2 patches, input CP
  3 != output CP 5, runtime counts)`;
  `test_tess_cull_apple PASS (cull + cw/ccw đúng)`;
  `test_tess_clip_distance_apple PASS`; các test tess còn lại PASS.
- `test_tess_vs_capture_apple` không còn log fallback atomic; assertion
  `rawTess` PASS. `test_tess_spacing_apple` PASS nhưng chưa assert raw.
- `build-work` và `build-metal-lib` rebuild PASS.

### Trạng thái
- `PARTIALLY_IMPLEMENTED`: raw TCS/TES subset gồm resource, VS capture,
  `gl_in`/`gl_out`, clip distance, indexed/baseVertex, CP3→CP5.
- Fallback legacy còn lại: isolines, mixed ABI, stride/patch mismatch, capture
  field lạ/array, hết slot capture.
- `NOT_VERIFIED`: raw tess trên A11; Iris shaderpack thật; spacing raw.

### Blocker
1. Volume `/Volumes/project` còn ~2.6GB — không build full test suite
   `TGLMT_APPLE_METAL=ON`; dùng `build-metal-lib` + test standalone.
2. Thiếu thiết bị A11 + Iris pack.

### Bước tiếp theo
1. D14.8: argument buffer fallback khi >31 buffer; báo `HARDWARE_LIMITED`
   khi vượt sampler 16/texture 96 trên A11.
2. Chạy Iris + A11; kiểm tra raw spacing/isolines; mở rộng raw tess nếu cần.
3. Rà soát `third_party/` (submodule/vendor) trước commit.

---

## Session 2026-11-27 — D-014 Phase 3: TCS/TES qua SPIR-V (subset raw + fallback)

### Đã làm (file:line)
- **Adapter raw tess** (`src/gl/glsl_to_msl_spirv.cpp`): nhận stage `0x8E88`
  TCS / `0x8E87` TES; entry `TGLMT_tcs`/`TGLMT_tes`; TCS
  `msl_options.multi_patch_workgroup=true`, TES
  `msl_options.raw_buffer_tese_input=true`; struct rename `TGLMT_TCOut/TCIn`,
  `TGLMT_TEOut/TEIn`; `stageModel`/`MSLResourceBinding::stage` đúng
  TessellationControl/Evaluation; giữ internal params `spvOut`, `spvIn`,
  `spvPatchOut`, `spvPatchIn`, `spvTessLevel`, `spvIndirectParams` khỏi bị coi
  là plain uniform; tính `tessOutStride`/`tessPatchOutStride`/`tessInStride`/
  `tessPatchInStride` từ `base_type_id` + `spv::DecorationPatch`; seed output
  TES không explicit location = **900** để khớp FS.
- **Subset guard**: reject (fallback legacy) isolines; TCS đọc input VS
  capture; source có `gl_in`/`gl_out`/`gl_ClipDistance`. Lý do: cull/depth/
  MRT/clip cần đường legacy đã kiểm chứng.
- **Link** (`src/gl/gl_program.cpp`): raw tess branch; mixed raw/legacy ⇒
  recompile **cả VS/TCS/TES/FS** legacy; patch factor quad→triangle
  (`MTLTriangleTessellationFactorsHalf`, `.insideTessellationFactor` scalar);
  patch TES `spvIn[gl_PrimitiveID * 0]` → `* N`; remap TES output → FS input
  `[[user(locnN)]]` theo tên (sentinel 2000 hai pha); set `rawTess*` fields.
- **Draw** (`src/gl/gl_apple_draw.cpp`): raw path nằm trong `AppleDrawTess`
  (không còn hàm riêng); non-indexed `GL_PATCHES`; TCS dispatch
  `(totalPatches,1,1)` threads `(outputCP,1,1)`; bind `spvOut` 28,
  `spvPatchOut` 27, indirect 29, factor 26; TES bind `spvIn` 22,
  `spvPatchIn` 20, factor 26, `usesStageIn=false`;
  `drawPatches(outputCP,0,totalPatches)`.
- **Phase 3b resource** (`src/gl/glsl_to_msl_spirv.cpp`): bỏ reject
  resource/uniform cho tess; plain uniform 16, UBO/SSBO/atomic 17..19,
  sampler/image raw; reserve 20..30 cho buffer nội bộ SPIRV-Cross. Link dùng
  chung resource lists của tess legacy; draw bind `tcsUniforms`/`tesUniforms`,
  sampler/image/block/atomic theo stage. Test mới
  `tests/integration/test_tess_raw_resources_apple.cpp`.
- **Fallback FS atomic** (`src/gl/gl_shader.cpp`): thêm lỗi
  `atomic_uint binding is too large` vào `legacyErr` để FS quay về converter cũ
  (glslang default limit thấp; test `test_tess_vs_capture_apple` binding 3).
- **Test mới** `tests/unit/test_tess_spirv_raw.cpp`: entry, buffer 22/26/28/29,
  patch 20/27, stride 8/16, factor slot, link `rawTess`, patch triangle,
  `spvIn[gl_PrimitiveID * 3]`.

### Kiểm chứng (test ID + output thật)
- `ctest --test-dir build-work -j8`: **220/220 PASS**, `Total Test time
  (real) = 45.95 sec` — nhãn `REFERENCE_ONLY` (Null backend).
- `test_tess_spirv_raw`: PASS.
- `test_tess_raw_resources_apple` PASS trên macOS GPU:
  `mid=(255,0,0,255)` → raw TCS (plain uniform + sampler + UBO + SSBO +
  atomic + image) và raw TES (plain uniform + sampler + UBO + image) đều đúng.
- `test_tess_draw_apple` raw E2E trên macOS GPU: `mid=(255,0,0,255)` →
  `test_tess_draw_apple PASS (GL tessellation via Metal drawPatches)` — nhãn
  `OTHER_GPU`.
- 12 test tess compile standalone với `build-metal-lib`, chạy macOS GPU:
  `test_tess_draw_apple`, `test_tess_patch_apple`, `test_tess_quad_apple`,
  `test_tess_tri_cp_apple`, `test_tess_spacing_apple`, `test_tess_cull_apple`,
  `test_tess_mrt_msaa_depth_apple`, `test_tess_vs_capture_apple`,
  `test_tess_clip_distance_apple`, `test_tess_instance_id_apple`,
  `test_tess_gl_in_basevertex_apple`, `test_tess_raw_resources_apple` —
  **12/12 PASS**.
- Fallback evidence: `test_tess_vs_capture_apple` log
  `TGLMT legacy fallback (stage 0x8B30): ... atomic_uint binding is too large`
  rồi PASS; `test_tess_cull_apple` `ccw=1(255,0,0) cw=0(0,0,0)`;
  `test_tess_clip_distance_apple` `left=(0,0,255) right=(255,0,0)`.
- `build-work` và `build-metal-lib` rebuild PASS.

### Trạng thái
- `PARTIALLY_IMPLEMENTED`: raw TCS/TES subset (resource + T4a; chưa
  `gl_in`/`gl_out`/clip/VS capture); `EMULATED` đường legacy cho phần còn lại.
- `NOT_VERIFIED`: raw tess trên A11; VS capture/`gl_in`/`gl_out`/clip trong
  raw; Iris shaderpack thật.

### Blocker
1. Volume `/Volumes/project` còn ~2.6GB — không build full test suite
   `TGLMT_APPLE_METAL=ON`; dùng `build-metal-lib` + test standalone.
2. Thiếu thiết bị A11 + Iris pack.

### Bước tiếp theo
1. D14.7c: raw tess VS capture, `gl_out`/`gl_in`, clip distance; bỏ dần
   fallback legacy.
2. Raw FS/TCS atomic binding > default glslang: nâng resource limit hoặc giữ
   fallback có kiểm soát; tránh mixed FS raw + TCS/TES legacy.
3. Chạy Iris + A11; mở rộng raw tess image/atomic cho TES nếu cần.

---

## Session 2026-11-27 — D-014: hybrid ABI, re-emit MSL lúc link, fallback legacy/compat

### Đã làm (file:line)
- **ABI hybrid** (`include/tglmt/GLSLConverter.h`): `GLSLVar` thêm
  `mslBufferSlot/mslTextureSlot/mslSamplerSlot/mslSize/mslStride/isSeparateSampler`;
  `GLSLBlock` thêm `mslBufferSlot`; `GLSLConvertResult` thêm `rawABI/spirv`.
  Plain uniform → slot 16; UBO/SSBO/atomic → 17+; texture/sampler raw.
- **Adapter** (`src/gl/glsl_to_msl_spirv.cpp`):
  - `NormalizeVersion` (`glsl_to_msl_spirv.cpp:47`): đưa `#version` đầu tiên lên đầu, bỏ
    `#version` lặp trong include; xử lý Blaze3D prepend define.
  - `DedupeIdenticalFunctions` (`glsl_to_msl_spirv.cpp:189`): bỏ function trùng byte-identical
    (`rendertype_end_portal.vsh` import `projection.glsl` 2 lần).
  - `ConvertImpl` nhận `prebuiltSpirv` + `finalLocs`; public wrapper
    `ReemitMSLFromSpirv` (`glsl_to_msl_spirv.cpp:1910`).
  - Reflection raw: `mslBufferSlot=16` cho plain uniform, `mslTextureSlot`/
    `mslSamplerSlot` cho sampler, `mslBufferSlot` cho block, image/atomic
    explicit slot; image/sampler tách/atomic có `MSLResourceBinding` tường minh.
  - Dual-source: dùng `v.location` nguồn thay vì location autoMap; re-emit hạ
    `[[color(N), index(I)]]` → `[[color(N+I)]]`.
  - **Binding raw duy nhất** (`glsl_to_msl_spirv.cpp:984-1090`): block
    `100000+slot`, sampled image `200000+k`, storage image `300000+k`,
    separate sampler `310000+k`, atomic `320000+k`. Trước đó SSBO và atomic
    cùng `layout(binding=0)` đè nhau: block mất slot, atomic mất param, image
    trùng `texture(0)` với sampler.
  - **Image tách dùng `storage_images`** (OpenGL) thay vì `separate_images`
    (Vulkan) — trước đó `out->images` rỗng.
  - **Atomic counter**: SPIRV-Cross không phát parameter; adapter chèn
    `device atomic_uint& name [[buffer(N)]]` + bỏ cast `(thread atomic_uint*)`
    (`glsl_to_msl_spirv.cpp:1870+`), giữ `atomicSlots` từ reflection.
  - **Compute raw** (`glsl_to_msl_spirv.cpp:789-810,1023,1330,1370`): nhận
    stage `0x91B9`, entry `TGLMT_cs`, `localSize` từ execution mode; plain
    uniform 16, block/atomic 17+, image/sampler raw; `isCompute` set.
    Sửa block `MSLResourceBinding::stage` cho compute (trước đó hard-code
    Vertex/Fragment ⇒ MSL block rơi về `[[buffer(0)]]` dù reflection slot 17).
  - **Link raw image slot** (`gl_program.cpp:918-935,1514-1525`): dùng
    `im.mslTextureSlot` do adapter cấp; legacy (slot -1) giữ công thức
    `samplerCount+k`.
- **Link re-emit** (`src/gl/gl_program.cpp:1689+`): sau khi tính location cuối,
  gọi `ReemitMSLFromSpirv` cho VS/FS raw, ghi đè `pr.vertexMSL`/`pr.fragmentMSL`;
  set `o.index = outIdx` cho FS raw. Legacy/compute/tess giữ nguyên.
- **Fallback** (`src/gl/gl_shader.cpp:93`): VS/FS core ≥330 + compute →
  SPIR-V; legacy (<330), compatibility, `subroutine`, tess,
  `TGLMT_SPIRV_SHADER=0` → converter cũ. Compute tự fallback nếu adapter raw
  lỗi; VS/FS lỗi shader thật không fallback.
- **Test corpus** (`tests/integration/test_mc_corpus.cpp`): `PORTAL_LAYERS`
  được inject cho cả biến thể base (Blaze3D runtime define, không phải macro
  điều kiện).

### Kiểm chứng (test ID + output thật)
- `ctest -j8` trong `build-work` (Debug, Null, `TGLMT_GLSLANG_SPIRV_CROSS=ON`):
  **218/218 PASS**, `Total Test time (real) = 104.41 sec` — nhãn `REFERENCE_ONLY`.
- `test_mc_corpus`: `pairs=35 ok=35 variants=40 convertFail=0 linkFail=0
  post=9/9` → PASS.
- `test_mc_terrain_ubo_real`: PASS (Fog 48/Globals 64/ChunkSection 96/Projection
  64; atlas ROW_LENGTH/SKIP đúng).
- `test_dual_source`: PASS; `test_subroutine_api`: PASS;
  `test_compute_query_indirect`: PASS; `test_uniform_loc_reflection`: PASS.
- `test_raw_abi_slots`: PASS — plain uniform slot 16, sampler 0, SSBO 17,
  image 1, atomic 18; engine `fsShaderBlocks`/`fsImages`/`fsAtomics` khớp raw;
  MSL compile bằng `xcrun metal` OK.
- `test_compute_spirv_raw` (mới): PASS — compute `rawABI/isCompute`, MSL
  `TGLMT_cs`, `tglmt_u [[buffer(16)]]`, SSBO 17, atomic 18, sampled image 0,
  storage image 1, `localSize=8x4x2`; link `computeMSL`/`computeLocalSize`/
  `computeBlockSlots`/`computeAtomics`/`computeImages`/`computeUBSize` khớp;
  MSL compile `xcrun -sdk macosx metal -x metal -std=metal3.0` OK.
- `test_glsl_coverage` + `test_glsl_builtin_modern_io`: trước đó fail khi
  `ctest -j8` do cùng ghi `/tmp/tglmt-glslprobe`; đã đổi sang thư mục theo PID
  (`glsl_coverage_cases.h:349`) và file modern_io theo PID → PASS, 324/324 case.
- **D14.5b N/A**: `uniform sampler s;`/`texture2D` là cú pháp Vulkan GLSL;
  glslang báo syntax error ở desktop GLSL. Desktop dùng combined `sampler2D` +
  `glBindSampler` (đã có).
- 70 MSL (35 VS + 35 FS) từ corpus sau re-emit location cuối:
  **70/70 compile `xcrun -sdk macosx metal -x metal -std=metal3.0`** (chạy lại
  sau fix binding raw).
- `build-metal-lib` (`TGLMT_APPLE_METAL=ON`, tests OFF): build thư viện PASS.

### NOT_VERIFIED
- Chưa chạy pipeline/GPU trên **A11 thật**; mọi kết quả trên là `REFERENCE_ONLY`
  (Null) hoặc `OTHER_GPU` (Metal compiler macOS, chưa chạy GPU).
- Chưa có shaderpack **Iris thật**; mới có corpus vanilla 26.1.2 + test tự viết.
- Dual-source blending thật trên Metal, separate sampler/image/atomic binding
  trong draw path: reflection có, draw path chưa dùng hết.
- Argument buffer fallback >31 buffer chưa làm; A11 tier 1 giới hạn sampler 16.

### Blocker
1. Volume `/Volumes/project` đầy (2.6GB free) — không build full test suite với
   `TGLMT_APPLE_METAL=ON`; đã xoá `build-metal`/`build-ios-pkg`.
2. Thiếu thiết bị A11 + Iris pack để chuyển nhãn `NOT_VERIFIED`.

### Bước tiếp theo
1. Phase 3: TCS/TES qua SPIR-V; GS vẫn emulation.
2. Draw path dùng `mslTextureSlot`/`mslBufferSlot` cho storage image/atomic
   (reflection đã có, draw chưa dùng hết).
3. Compute nâng cao: specialization-constant local size, shared memory/barrier
   phức tạp, indirect dispatch; thêm test.
4. Argument buffer fallback khi >31 buffer; báo `HARDWARE_LIMITED` khi vượt
   sampler 16/texture 96.
5. Chạy corpus Iris + pixel trên A11.

---

## Session 2026-11-23 — D-013b: SPIR-V là đường duy nhất cho VS/FS, bỏ fallback tự viết khỏi runtime

### Đã làm (file:line)
- **Bỏ fallback converter tự viết khỏi runtime** (`src/gl/gl_shader.cpp:92-141`):
  `glCompileShader` cho VS/FS chỉ đi `ConvertGLLSLtoMSLSpirv()`; adapter từ chối
  → `COMPILE_STATUS=false` + infoLog chi tiết (không còn im lặng rơi về
  `ConvertGLSLtoMSL`). `TGLMT_SPIRV_SHADER=0` giờ báo lỗi rõ thay vì quay lại
  converter cũ. Converter tự viết (`glsl_to_msl.cpp`) không còn được gọi từ
  runtime VS/FS (chỉ còn dùng cho TCS/TES/GS/compute + tool debug).
- **Adapter mở rộng** (`src/gl/glsl_to_msl_spirv.cpp`), các dạng shader pack
  Iris/Minecraft hay dùng không còn bị từ chối:
  - image thuần (image2D/uimage/iimage): reflection `out->images` +
    `imageAccess` từ DecorationNonWritable/NonReadable, `imageBinding` từ
    layout binding (`glsl_to_msl_spirv.cpp:1506-1555`);
  - atomic counter: reflection `out->atomicCounters` + `atomicSlots` (slot bóc
    từ `[[buffer(N)]]` trong MSL, offset scan từ `layout(offset=)`
    `glsl_to_msl_spirv.cpp:1557-1615`);
  - SSBO không còn bị từ chối sớm — `res.storage_buffers` đi đường block chung
    (`glsl_to_msl_spirv.cpp:829-830`, `blockSlots` `isStorage=true`);
  - sampler1D: không còn từ chối — `is1D=true` approx texture2d như converter
    cũ (`glsl_to_msl_spirv.cpp:1408-1416`);
  - struct-bool/mảng-bool uniform: không còn từ chối (`glsl_to_msl_spirv.cpp:958-966`);
  - **MSL 2.2** thay vì 2.0 (`glsl_to_msl_spirv.cpp:705-710`): textureQueryLod
    giờ phát `calculate_unclamped_lod` (MSL 2.0 bị SPIRV-Cross từ chối).
- Build: thư viện + 12 test shader/regression pass (chi tiết dưới). Không tạo
  build dir trong repo (disk full — build ở /var/folders temp).

### Kiểm chứng (test ID + output thật)
- `test_shader_corpus`: 7/7 convert + Metal-compile PASS
- `test_glsl_coverage`: 324/324 feature PASS (4 N/A geometry)
- `test_glsl_legacy_syntax`, `test_glsl_builtin_lang`, `test_glsl_builtin_legacy`,
  `test_glsl_builtin_final`, `test_glsl_builtin_fn_math`, `test_glsl_builtin_fn_texture`,
  `test_glsl_builtin_modern_io`: PASS (exit 0)
- `test_regression_shader_semantics`: PASS (R4 textureQueryLod giờ sinh
  calculate_unclamped_lod qua MSL 2.2)
- `test_core_program_framebuffer_query`, `test_core_uniform_entrypoints`,
  `test_regression_uniform_transpose`: PASS
- Corpus Minecraft 79 shader (`tests/corpus/mc-26.1.2-shaders`): **79/79 OK,
  0 fail** qua probe `tools/spirv_adapter_probe` + `xcrun metal` compile
  (runner temp, không lưu trong repo).
- `test_converter_proof`, `test_spirv_chain_apple`: SKIP "no MTL device"
  (env máy không GPU Metal — pipeline compile thật phải chạy lại trên
  `A11_DEVICE`/Mac GPU: `NOT_VERIFIED` cho pixel path).

### Còn lại / giới hạn
- TCS/TES/GS/compute vẫn dùng converter tự viết (`gl_program.cpp:777`,
  `gl_program.cpp:564` VS-capture prepass, `gl_program.cpp:1006/1723` XFB) —
 Việc mở rộng SPIR-V path sang các stage này là bước tiếp theo.
- Renderer pixel cần GPU: mọi khẳng định runtime Metal trên device ghi
  `NOT_VERIFIED` (máy build không có MTL device).
- Disk volume project đầy: build dir nằm ở temp; build-spirv/ và build-work/
  đã bị xoá khỏi repo.

---

## Session 2026-11-20 — D-013: glslang + SPIRV-Cross thành đường shader chính

### Đã làm (file:line)
- **Adapter mới** `src/gl/glsl_to_msl_spirv.cpp` + `include/tglmt/GLSLToMSLSpirv.h`
  (GLSL→SPIR-V bằng glslang, SPIR-V→MSL bằng SPIRV-Cross) là đường mặc định
  trong `src/gl/gl_shader.cpp:98-101`; env `TGLMT_SPIRV_SHADER=0` quay lại
  converter cũ `glsl_to_msl.cpp` (giữ nguyên, không xoá).
- Hợp nhất plain uniform vào `constant TGLMTUniforms& [[buffer(16)]]`:
  reflection synthesize từ IR (`SPIRType::SampledImage` bị loại — sampler không
  lọt thành float, `glsl_to_msl_spirv.cpp:1028`), double scalar → float 4 byte,
  bool → uint + `!= 0`; `fillIO` dùng `type_id` để giữ `arraySize` khi reflection
  XFB (`glsl_to_msl_spirv.cpp:1145`).
- Block không khai báo binding: gán binding tổng hợp `100000+slot` bằng
  `msl.set_decoration` trước compile, phân loại block theo TÊN (không theo
  `bi>=17`) — sửa lỗi Metal "cannot reserve 'buffer' resource location at index
  17" (`glsl_to_msl_spirv.cpp:811`, `test_sodium_chunk`).
- **Attribute/varying không layout**: seed location tạm 900+ (như converter cũ)
  trước compile, tránh glslang auto-map gán 0 trùng `[[attribute(0)]]`
  (`glsl_to_msl_spirv.cpp:763`); link path `gl_program.cpp:1229-1305` vẫn gán
  location thật theo tên. FS 1 output không layout giữ `color(0)` (Metal giới hạn
  0..7); MRT dùng 900+ rồi link rewrite.
- **Clip z**: chèn `out.gl_Position.z = z*0.5 + w*0.5` trước mọi `return out;` của
  entry VS (`glsl_to_msl_spirv.cpp:1324`) — GL clip z [-1,1] → Metal NDC [0,1]
  (mirror converter cũ). Không gọi `update_active_builtins()` lần hai sau compile:
  lần hai throw "Array size for ClipDistance must be a literal"
  (`glsl_to_msl_spirv.cpp:1350`).
- Iris `in ivec3 iris_Entity`: khai `uint4 tglmt_attr_iris_Entity` +
  `int3 iris_Entity = int3(...)` và thay thân `in.iris_Entity` → local signed
  (`glsl_to_msl_spirv.cpp:1288`).
- XFB matrix: `MatTypeToGL` đủ bảng matN/matCxR (`src/gl/gl_tess_xfb.cpp:126`).
- Test mới `tests/regression/test_shaderpack_iris_entity_helper.cpp` (iris_Entity
  qua helper không layout; MSL shim + reflection) PASS.

### Kiểm chứng (output thật)
- `build-verify` Debug, `TGLMT_GLSLANG_SPIRV_CROSS=ON`, **`TGLMT_APPLE_METAL=ON`**,
  máy Intel UHD 630 / Metal 3 ⇒ nhãn **`OTHER_GPU`** (không phải A11).
- `ctest -j8`: **216/216 PASS** (6 test apple chạy Metal thật).
- `test_device_suite_apple`: **78 pass, 0 fail, 0 skip**
  (gồm depth array, MSAA, stencil, DXT1, GS reflection, clip distance).
- `test_copy_tex_image` PASS (depth copy đúng sau fix clip z);
  `test_attr_fill_apple` PASS (iris_Entity auto loc 1, fill zero);
  `test_ssbo_graphics_apple` PASS; `test_sodium_chunk` PASS.
- Corpus `python3 build-spirv/run_corpus.py`: **79/79 OK, 0 fail**.
- Spot-check `xcrun metal`: MSL `[[flat]]` tách group, bvec4 constant struct,
  iris_Entity uint4 (sau normalize location 900+) đều compile.

### NOT_VERIFIED
- **Chưa chạy trên A11/iOS thật** cho pipeline shader mới; chưa có shaderpack
  Iris thật + log từ người dùng để đối chiếu pixel/pipeline.
- Clip distance >1 vẫn fallback converter cũ (adapter chỉ nhận 1, có guard).

### Blocker / bước tiếp
1. Chạy `apps/aquarium` + shaderpack Iris thật trên iPhone 8/X, thu log
   `TGLMT_SPIRV_DEBUG=1` + ảnh, đối chiếu converter cũ/mới.
2. Nếu gặp shader ngoài subset: fallback cũ đang che lỗi — log rõ lý do fallback
   để mở rộng adapter.
3. Đo benchmark D-013 (A8) trên cùng corpus trước khi chốt runtime vs precompile.

---

## Session 2026-11-17 — Fix crash Minecraft/LWJGL "There is no OpenGL context current in the current thread"

### Triệu chứng (bằng chứng người dùng cung cấp)
- `crash-2026-11-17_14.27.15-client.txt`: `java.lang.IllegalStateException: There is no
  OpenGL context current in the current thread.` tại `org.lwjgl.opengl.GL.createCapabilities`
  (GlDevice.<init> ← Minecraft.<init>), device iPhone 8 Plus jailbroken iOS 16.7.16,
  launcher Witch 0.0.5, libtglmt.dylib backend `apple`.
- `latestlog.txt`: `[TGLMT] glerr#1..#4 code=0x502 <- _ZN5tglmt9GateCheckEi <-
  glGetError/glGetIntegerv/glGetString` ngay sau `[TGLMT] context OK` — đúng chuỗi
  lời gọi đầu tiên của LWJGL `createCapabilities`.

### Nguyên nhân gốc (đã kiểm chứng bằng test thất bại trước khi sửa)
- Lớp version-gate nằm ở **extern "C" wrapper** (`src/gl/gl_c_exports.cpp`, sinh tự động);
  nó chặn mọi lời gọi khi bit của entry trong `Context::glGateMask` = 0.
- `Context` tạo **trực tiếp** (`new Context(backend)` — đường `Renderer::Init` ←
  `GLFWShim::CreateWindow` ← `TGLMT_CreateWindow` mà launcher dùng) **không bao giờ**
  gọi `SetVersionProfile` ⇒ `glGateMask` giữ initializer `{0}` (`include/tglmt/Context.h:661`)
  ⇒ mọi entry bị chặn, `glGetIntegerv(GL_MAJOR_VERSION)` không ghi data (version = 0),
  `glGetError()` trả 0 nhưng error queue có `0x502` ⇒ LWJGL ném IllegalStateException.
  Lớp C++ nội bộ `tglmt::gl::` không gate nên toàn bộ test cũ (gọi qua namespace đó)
  không phát hiện được; `tglmtCreateContextAttribs` (đường versioned C ABI) thì đúng —
  nên `test_context_version` vẫn PASS.
- Đây **cũng** giải thích NV-12/MD-17 (`glBindBuffer` sinh `GL_INVALID_OPERATION` trong
  `bench_runtime`, `Context ctx(backend)` trực tiếp tại `benchmarks/runtime/bench_runtime.cpp:116`).

### Fix
- `src/core/Context.cpp` — constructor `Context::Context(backend)` gọi
  `SetVersionProfile(glMajor, glMinor, glProfile, glContextFlags)` SAU khi tạo device
  ⇒ dựng gate mask mặc định (4.6 Core, đúng với default member initializers
  `include/tglmt/Context.h:650-656`, giờ khớp comment "Mặc định = 4.6 Core Profile").
  `tglmtCreateContextAttribs` gọi lại hàm này với (version, profile) thật — idempotent.

### Kiểm chứng (output thật)
- Test mới `tests/regression/test_regression_default_context_gate.cpp` (gọi PUBLIC
  C ABI, tái tạo đúng chuỗi glGetError/glGetIntegerv/glGetString của LWJGL + fallback
  context + ghi đè 2.1 Legacy): **FAIL trước fix** (in đúng `glerr#… code=0x502 …` như
  device log), **PASS sau fix**.
- `ctest -j8`: **215/215 PASS** (trước fix 214 test; +1 test mới).
- `build-ios-pkg` (Release, iPhoneOS SDK, TGLMT_APPLE_METAL=ON) build OK — dylib
  cho launcher link lại từ source đã sửa.
- **Lưu ý cho launcher:** artifact `Witch.app/Frameworks/libtglmt.dylib` trong log
  được build TRƯỚC fix — phải build lại/thay dylib rồi mới test lại trên A11.
- NOT_VERIFIED: chưa chạy lại trên iPhone 8 Plus thật (log do người dùng cung cấp).

---

## Session 2026-11-16 — FULL GLSL

Mục tiêu: **GLSL đầy đủ** (OpenGL Desktop 1.0–4.6 ⇒ GLSL 110 → 460), giữ nguyên
behavior OpenGL Desktop sau khi compile, đo được bằng **cổng convert + biên dịch
Metal thật**.

### Đã làm

**1. Hạ tầng đo + cổng (verify được):**
- `tests/shaders/glsl_coverage_cases.h` — bảng case dùng chung; mỗi case yêu cầu
  converter không báo lỗi **và** MSL biên dịch được bằng `xcrun -sdk macosx metal -c`
  (000+ case).
- `tools/glsl_probe.cpp` — công cụ chẩn đoán in danh sách gap.
- `tools/gen_glsl_builtin_funcs.py` → `tests/shaders/glsl_builtin_funcs.inc`
  — 155 case built-in **function** (§8 GLSL 4.60), sinh tự động.
- `tests/shaders/test_glsl_coverage.cpp` — **CTest gate** (PASS).

**2. Kiến trúc "built-in pass tự đăng ký"** (để nhiều nhóm làm song song, không
sửa `glsl_to_msl.cpp` — file ~13k dòng):
- `include/tglmt/GLSLBuiltins.h` (+ `GLSLTextUtil.h`)
- `src/gl/glsl_builtins_registry.cpp` — registry tự đăng ký qua static init
  (id sort ⇒ deterministic).
- `glsl_to_msl.cpp`: 1 điểm gắn `RunGLSLBuiltinPasses()` (sau các pass sẵn có)
  + recompute lại uniform layout (uniform được thêm bởi pass) + `RunGLSLSourcePasses()`
  trước parse.

**3. Các nhóm built-in đã implement:**

| Nhóm | File | Nội dung |
|---|---|---|
| fn_math | `glsl_builtins_fn_math.cpp` | modf/frexp/roundEven, pack/unpack, matrixCompMult, outerProduct, not, uaddCarry/usubBorrow/umulExtended/imulExtended, mix(bool), bitcast |
| fn_texture | `glsl_builtins_fn_texture.cpp` | textureProj, textureProjOffset, textureProjLod, textureGatherOffsets, noise1..4, interpolateAt*, atomic counter + SSBO/UBO atomicLoad/Store, legacy texture2D*/Cube/3D |
| modern_io | `glsl_builtins_modern_io.cpp` | gl_SampleMask/MaskIn, gl_FragDepth, gl_Layer, gl_ViewportIndex, gl_PrimitiveID |
| legacy | `glsl_builtins_legacy.cpp` | GLSL 1.20 built-ins: gl_FrontColor/BackColor/SecondaryColor, gl_FogFragCoord, gl_ClipVertex, gl_TexCoord[N] (vec4), gl_ModelViewMatrix/ProjectionMatrix/ModelViewProjectionMatrix/NormalMatrix/TextureMatrix[8], gl_Fog, gl_ClipPlane |
| lang | `glsl_builtins_lang.cpp` | half/f16vec, `flat` varying int, uniform array của struct (source pass), invariant (source pass), SSBO unsized-array (source pass), vec2→vec4 assignment |
| final | `glsl_builtins_final.cpp` | gl_BaseVertex ([[base_vertex]]), gl_DrawID (CPU uniform), gl_NumSamples (CPU uniform), gl_ClipDistance[1] (honest error), TCS `gl_out` block |

**4. Kết quả đo:**
- **GLSL coverage probe: 0 → 324/324** (convert + Metal compile thật).
  4 N/A: 3 GS case (kiểm tra ở `tests/unit/test_geometry_emulation.cpp` — có ca pixel)
  + 1 giới hạn phần cứng (Metal chỉ 1 `[[clip_distance]]`).
- **CTest: 214/214 PASS** (trước: 208 — thêm test coverage + builtin tests).
- **Minecraft corpus (79 shader): MSL byte-identical** so với khi bắt đầu
  tối ưu dịch shader.
- `tools/gen_coverage_report.py` sinh `reports/API_COVERAGE_REPORT.md`:
  core 5830/5830, compatibility 12446/12446 (**100%, 0 stub**).

**5. CMake:** tests link `tglmt_objs` (OBJECT library) thay vì archive tĩnh
`tglmt` — lld loại các object chỉ có static-init registration của builtin pass ⇒
pass là no-op trong binary test. Runtime library không bị ảnh hưởng.

**6. Phụ thuộc backend còn lại (chỉ directive — chưa làm):**
- `gl_DrawID`: CPU phải ghi uniform `tglmt_DrawID` theo MultiDraw ordinal
  (`src/gl/gl_draw.cpp:482-493` thread `order` qua `EmitDraw` → `AppleDrawGL`;
  vòng nạp VS uniform trong `AppleDrawGL` ghi `e.loc >= 0` cho tên
  `tglmt_DrawID`; draw đơn = 0).
- `gl_NumSamples`: vòng nạp uniform FS: nếu `e.name == "tglmt_NumSamples"`
  ghi `target->sampleCount()`.
- `gl_BaseVertex`: `AppleMetalBridge.mm` truyền `baseVertex:` thật vào
  `drawIndexedPrimitives` (thay `baseVertex:0`), và nếu program dùng
  `[[base_vertex]]` thì đi qua đường không-idxRewrite.

### NOT_VERIFIED
- Chưa chạy trên Apple A11 thật (toàn bộ test là `REFERENCE_ONLY`/Null).
- Corpus Minecraft MSL: byte-identical bằng cổng thủ công (dump diff), không phải
  bằng pixel thật trên thiết bị.
- gl_DrawID/gl_NumSamples: converter path compile OK; giá trị chưa đúng khi chạy
  MultiDraw/fbo không đủ samples (chờ backend).

### Blocker còn lại (phần khác — xem prompt cho phiên kế)
- GLU chưa có (`glu*`).
- Extensions: 76 extension có hàm thật chưa implement.
- T0.7 `tglmtGetProcAddress` trả NULL cho extension chưa advertise.
- Accumulation buffer chưa có implementation thật (chỉ có state).
- GS còn: layered rendering (`gl_Layer` trong GS), XFB+GS, `invocations > 1`.
- gl_FogCoord per-vertex; gl_FrontColor… trong helper fn.
- gl_ClipDistance[1]: giới hạn phần cứng (documented, không fix được).

### Bước tiếp theo
1. Viết prompt cho phiên kế (GLU + tất cả phần còn lại) — xem báo cáo cuối.
2. Commit trạng thái GLSL đầy đủ.

---

## Session 2026-11-15 — Compatibility Profile 100 % + GS emulation + GLSL cũ + tối ưu dịch shader

### Bối cảnh

Session trước còn **203 stub** của Compatibility Profile. Session này đóng hết,
**không stub nào còn lại**, rồi làm tiếp 3 việc còn treo: GLSL ≤1.20,
**emulation geometry shader** (A6 bắt buộc), và **đo + tối ưu tốc độ dịch
shader**.

**Lưu ý vận hành (quan trọng cho session sau):** máy đã đầy phân vùng vì
mỗi agent tạo một build dir riêng (~2 GB). Đã dọn phân vùng chính
(4,1 GB → 9,1 GB trống) và **đổi quy trình**: agent **không** tạo build dir nữa
— dùng `tools/agent_syntax_check.sh` (`-fsyntax-only`) để tự bắt lỗi, còn
build + ctest chạy tập trung ở main agent.

---

### Đã làm

#### 1. Compatibility Profile: **203 → 0 stub**

State mở rộng trước (`include/tglmt/LegacyState.h`: clip plane, raster
position, stipple, point params, color index, accum, client vertex array,
pixel transfer/maps, evaluator maps, display list, selection/feedback, attrib
stack), rồi 11 nhóm lệnh:

| Nhóm | File | Lệnh | Test |
|---|---|---|---|
| Type-variant (i/s/ub) | `src/gl/gl_legacy_typevariants.cpp` | 62 | `test_legacy_typevariants` |
| Raster / window pos / clip / stipple | `src/gl/gl_legacy_raster.cpp` | 44 | `test_legacy_raster` |
| Evaluator | `src/gl/gl_legacy_evaluator.cpp` | 23 | `test_legacy_evaluator` |
| Display list | `src/gl/gl_legacy_displaylist.cpp` | 8 | `test_legacy_displaylist` |
| Selection & feedback | `src/gl/gl_legacy_selection.cpp` | 7 | `test_legacy_selection` |
| Client vertex array | `src/gl/gl_legacy_clientarrays.cpp` | 13 | `test_legacy_clientarrays` |
| Color index / accum / attrib stack | `src/gl/gl_legacy_colorindex.cpp`, `gl_legacy_attribstack.cpp` | 18 | `test_legacy_colorindex`, `test_legacy_attribstack` |
| Pixel ops / rect / misc / texenv query | `src/gl/gl_legacy_pixelops.cpp`, `gl_legacy_rect.cpp`, `gl_legacy_misc.cpp` | 28 | `test_legacy_pixelops`, `test_legacy_rect`, `test_legacy_misc` |

**Coverage đo được** (từ `data/version_inventory.json`): **mọi version 1.0 → 4.6,
cả Core lẫn Compatibility: 100 %**, 0 stub.

#### 2. Sửa lỗi spec thật phát hiện khi đối chiếu PDF

| Lỗi | Sửa |
|---|---|
| **Table 2.9 áp sai phạm vi**: agent áp `(2c+1)/(2^n−1)` cho **vertex/texture coord**; GL 2.1 §2.14 (PDF p.73) nói rõ chỉ *"Color, normal, and depth components"* | Sửa `gl_legacy_typevariants.cpp` (vertex/texcoord/multitexcoord → **cast thẳng**), cập nhật test |
| `LegacyState::renderMode` mặc định = `0x1C01` (GL_FEEDBACK) thay vì GL_RENDER | Sửa → `GL_RENDER` |
| `gl_get.cpp` map sai `0x0D37` (MAX_NAME_STACK_DEPTH bị ghi nhãn MAX_PROJECTION) + thiếu 7 pname render-mode/select/feedback | Sửa + thêm pname |
| `glWindowPos*` chưa nằm trong bảng lệnh cấm trong `glBegin/glEnd` (spec 4.2C §2.6.3 p.51) | Thêm vào `src/gl/gl_legacy_beginend.cpp` |
| `glGetProgramiv(GEOMETRY_*)` không trả giá trị | Sửa `src/gl/gl_get.cpp` |

#### 3. GLSL ≤ 1.20: `attribute` / `varying`

`src/gl/glsl_to_msl.cpp` nay hiểu `attribute`/`varying` (map sang `in`/`out` +
`[[attribute(N)]]` / `[[user(locnN)]]`), kèm built-in GLSL 1.20
(`gl_Vertex`, `gl_Normal`, `gl_Color`, `gl_MultiTexCoord0..7`, `gl_TexCoord0..7`).
Gate **đúng theo profile**: ≤1.20 OK · 1.30/1.40 OK (deprecated, spec 1.30
§1.2.1) · ≥1.50 **chỉ** profile `compatibility`.
→ `tests/shaders/test_glsl_legacy_syntax.cpp` PASS.

#### 4. Geometry shader **emulation** (A6)

Trước đó: GS **link OK** nhưng draw im lặng không vẽ (`gl_apple_draw.cpp:1936`)
⇒ vi phạm chính sách "fail rõ tại link" của repo. Nay: GS dịch thành **MSL
compute kernel** + draw buffer mở rộng (`EmitVertex` → ghi vào buffer, kèm
index + ranh giới primitive), có **ca pixel thật** trong test.
→ `include/tglmt/GeometryEmulation.h`, `src/gl/gl_geometry_emulation.cpp`,
`src/gl/gl_program.cpp` (link), `src/gl/gl_apple_draw.cpp` (draw),
`docs/GEOMETRY_SHADER_EMULATION.md`, `tests/unit/test_geometry_emulation.cpp`.
Phần chưa hỗ trợ **fail rõ tại link** (không link-OK-rồi-vẽ-câm).

#### 5. Đo + tối ưu tốc độ dịch GLSL → MSL

Benchmark riêng phần dịch (không Metal) trên corpus 86 shader thật:
`benchmarks/compilation/bench_translate.cpp` (+ `--dump <dir>` cho cổng đối
chiếu byte-identical).

Tối ưu trong `src/gl/glsl_to_msl.cpp`: tra cứu tên O(1) (hash map thay quét
tuyến tính) · `string_view` thay `std::string` tạm trong scanner · copy **theo
lô** thay push_back từng ký tự · guard *"token kích hoạt không có ⇒ pass không
thể đổi gì"* cho 5 pass.

**Kết quả đo (best-of-7, chạy đan xen baseline/optimized):**

| Chỉ số | Trước | Sau | Cải thiện |
|---|---|---|---|
| median của median (86 shader) | 63 350,9 µs | 53 347,7 µs | **−15,8 %** |
| µs / shader | 736,6 µs | 620,3 µs | **−15,8 %** |
| throughput | 2,013 MB/s | 2,380 MB/s | **+18,2 %** |

**Cổng đúng đắn:** corpus 86/86 **byte-identical** (`diff -rq` rỗng) +
`ctest` **207/207 PASS**. Cổng này đã **bắt được 1 bug thật** (nhân bản text
trong `RewriteIdents`) và `test_pack_regressions` bắt được 1 guard sai.
→ `docs/SHADER_TRANSLATION_PERFORMANCE.md`, `reports/SHADER_TRANSLATION_BENCHMARK.md`.

### Test

`ctest -j8` → **207/207 PASS** (baseline 194 → 207: +13 file test mới).

### NOT_VERIFIED

- **Chưa chạy trên Apple A11 thật** — mọi test chạy backend Null ⇒ nhãn môi
  trường `REFERENCE_ONLY` (không phải `A11_DEVICE`). Đường draw fixed-function,
  GS emulation: **có case pixel** nhưng mới trên Null backend.
- **Accumulation buffer**: chỉ có **state** (Metal không có accumulation
  buffer — không giả vờ có).
- **GS**: `gl_Layer`/layered rendering, XFB + GS, `invocations > 1`, input
  adjacency chưa hỗ trợ (fail rõ tại link).
- **GLSL 1.20**: `gl_FrontColor`/`gl_BackColor`/`gl_FogFragCoord`/`gl_ClipVertex`
  và built-in uniform (`gl_ModelViewMatrix`…) chưa hỗ trợ.
- **Color-index rendering**: Metal không có color-index framebuffer ⇒ chỉ có
  state + query.

### Blocker (còn lại)

1. **Chạy test trên iPhone 8/X (A11)** ⇒ nhãn `A11_DEVICE` + pixel thật.
2. `tglmtGetProcAddress` trả con trỏ cho entry point extension **chưa advertise**
   (T0.7).
3. Accumulation buffer thật (cần texture riêng).
4. GS: layered rendering + XFB + `invocations > 1`.
5. GLSL 1.20: built-in uniform + `gl_FrontColor`/`gl_FogFragCoord`.

### Bước tiếp theo

1. Chạy `apps/aquarium` trên iPhone 8/X (A11) — đối chiếu pixel của draw
   fixed-function + GS emulation.
2. T0.7 — `tglmtGetProcAddress` trả `NULL` cho extension chưa advertise.
3. GS: layered rendering (`gl_Layer`) + XFB.
4. Accumulation buffer thật (texture RGBA16F + full-screen pass).
5. GLSL 1.20: built-in uniform matrix + `gl_FrontColor`/`gl_FogFragCoord`.

---

## Session 2026-11-11 — Mở rộng từ "GL 4.6 Core" sang "GL 1.0–4.6 Core + Compatibility"

### Bối cảnh

Nhiệm vụ mới (`other/prompt.md`): TGLMT phải trở thành implementation **toàn bộ
Desktop OpenGL 1.0–4.6**, gồm Core Profile **và** Compatibility Profile, legacy
fixed-function pipeline, chạy thật trên Metal, target Apple A11.

Trạng thái trước session: repo có **54 195 LOC** (`src/**` + `include/**`),
**185** test CTest, implementation **OpenGL 4.6 Core Profile** — **không có**
bất kỳ entry point fixed-function nào (đo được: 348/1048 lệnh của bề mặt
GL 4.6 Compatibility chưa có; 18/39 nhóm chức năng legacy hoàn toàn vắng mặt).

---

### Đã làm

#### PHASE 0 — Full Repository Discovery

| Tài liệu | Nội dung |
|---|---|
| `docs/REPO_DISCOVERY.md` | Báo cáo kiến trúc thực tế + tầng nào tồn tại / không tồn tại (715 dòng, 470 trích dẫn `file:line`) |
| `docs/SOURCE_MAP.md` | Bảng từng file source + LOC + subsystem + test groups (197 dòng) |
| `docs/SUBSYSTEM_DEPENDENCY_GRAPH.md` | Đồ thị phụ thuộc thật (phân tích `#include`) + 8 vòng phụ thuộc (424 dòng) |

Kết luận quan trọng (có bằng chứng): **không tồn tại** "legacy compatibility
engine" trong code; state fixed-function **không có chỗ để ở** (`StateTracker`
không có field nào cho light/material/fog/texenv/matrix); `GetProcAddress` là
bảng ~70 entry viết tay ⇒ app legacy resolve `glBegin` sẽ crash lúc load.

#### PHASE 1 — Specification Inventory (tự động, theo version × profile)

| Tài liệu / file | Nội dung |
|---|---|
| `tools/gen_version_inventory.py` (1257 dòng) | Parse `docs/khronos/gl.xml` theo semantics `reg.py` PASS 1 → JSON theo (version × profile) |
| `data/version_inventory.json` (4.2 MB) | Inventory máy đọc được: 1048 command + 1808 enum + extension tách riêng |
| `tools/gen_version_gate.py` | Sinh bảng runtime gate (1048 entry, mask 38 bit) |
| `src/gl/gl_version_gate_gen.cpp` | Bảng gate sinh tự động |
| `docs/OPENGL_VERSION_MATRIX.md` | Ma trận 19 version × 2 profile, sinh từ JSON |
| `docs/GLSL_VERSION_MATRIX.md` | 13 version GLSL (1.10 → 4.60) + provenance `[PDF]`/`[KNOWLEDGE]` |
| `docs/OPENGL_PROFILE_MATRIX.md` | Ranh giới profile (bắt đầu ở **3.2**), 391 lệnh "có trong compat nhưng không có trong core" phân loại L01–L20 |
| `docs/OPENGL_API_COVERAGE.md` | Đo coverage hiện tại bằng `nm -gU` (700/1048 = 66.8 %) |

**Số đo thật** (từ `data/version_inventory.json`, tự kiểm tra trong tool):
GL 4.6 **core = 657**, **compat = 1048**; compat-only theo registry = 42;
"trong compat nhưng không có trong core" = 391 (349 legacy fixed-function +
30 `gl*P*ui` + 12 `glGetn*`). Profile split bắt đầu ở **GL 3.2**, **không** ở
2.0 như một số tài liệu cũ nói.

#### PHASE 2 — Legacy Pipeline Audit

| Tài liệu | Nội dung |
|---|---|
| `docs/LEGACY_PIPELINE_AUDIT.md` | Audit 20 nhóm fixed-function, mỗi nhóm có STATUS + bằng chứng grep/file:line |
| `docs/LEGACY_TO_METAL_MAPPING.md` | Chiến lược Metal cho từng cơ chế legacy + MSL sketch + khoảng cách semantic |
| `docs/COMPATIBILITY_IMPLEMENTATION_PLAN.md` | 17 stage, 348 entry point, thứ tự phụ thuộc + nhóm song song hóa |

#### PHASE 3 — Metal A11 Feasibility

| Tài liệu | Nội dung |
|---|---|
| `docs/METAL_A11_CAPABILITIES.md` | Capability query + 19 kết luận HARDWARE_LIMITED (mỗi cái có capability query + phương án emulation bị loại) |
| `docs/METAL_FEATURE_MAPPING.md` | Ánh xạ từng nhóm feature GL → Metal (DIRECT / GENERATED_SHADER / GPU_EMU / CPU_EMU / HYBRID / LIMITED / BLOCKED) |
| `docs/HARDWARE_LIMITATIONS.md` | Phân biệt "giới hạn phần cứng thật" vs "thiếu implementation", trạng thái OPEN/CLOSED |

**Sửa 2 sai lệch trong tài liệu cũ (do agent phát hiện, có bằng chứng):**
- Dual-source blending **CÓ** trên A11 (`MTLGPUFamily4_v1` ✓, `MTLBlendFactorSource1*` từ iOS 11.0) ⇒ mapping cũ của TGLMT sai, không phải phần cứng thiếu.
- Metal dùng provoking vertex = **vertex ĐẦU**, không phải cuối ⇒ `docs/LEGACY_TO_METAL_MAPPING.md` §1.5 đã sửa.

---

### Code mới (T0 + T1)

#### T0 — Context versioned + profile + version-gate

| File | Vai trò |
|---|---|
| `include/tglmt/VersionGate.h` | Kiểu `GlProfile`, bảng gate, `VersionGateAllows()` |
| `src/core/VersionGate.cpp` | `GlVersionSlotIndex()`, `FindVersionGateIndex()`, `GateCheck()` |
| `src/gl/gl_version_gate_gen.cpp` | **Sinh tự động** — 1048 entry, mask 38 bit |
| `include/tglmt/gl_context_api.h` | **Public C ABI** tạo/quản lý context theo version+profile+flags |
| `src/gl/gl_context_api.cpp` | `tglmtCreateContextAttribs`, `tglmtMakeCurrent`, `tglmtGetProcAddress` (gate theo version/profile) |
| `include/tglmt/gl_c_api.h` | **Sinh tự động** — 1049 prototype `extern "C"` (đây mới là API công khai) |
| `include/tglmt/Context.h` | + `glMajor/glMinor/glProfile/glContextFlags/glVersionSlot/glGateMask`; + `SetVersionProfile()`, `VersionAtLeast()`, `ShadingLanguageVersion()` |
| `src/core/Context.cpp` | `SetVersionProfile()` dựng bitmap gate 1 lần/context; validate profile/flags |
| `src/gl/gl_error_string_debug.cpp` | `glGetString(GL_VERSION)` phản ánh version thật; `GL_SHADING_LANGUAGE_VERSION` theo version; `< 2.0` ⇒ INVALID_ENUM |
| `src/gl/gl_get.cpp` | `GL_MAJOR/MINOR_VERSION`, `GL_CONTEXT_FLAGS`, `GL_CONTEXT_PROFILE_MASK` theo context; pname version-gated; pname compat-only ⇒ INVALID_ENUM ở Core |
| `src/gl/glfw_shim.cpp` | `GetProcAddress` fallback sang bảng đầy đủ (1049 core/legacy + 1066 extension) |

**Quy tắc đã chốt (docs/DECISIONS.md D-002, D-003):**
- Profile hợp lệ: `Legacy` (< 3.2), `Core` / `Compatibility` (≥ 3.2). Yêu cầu
  mâu thuẫn ⇒ `tglmtCreateContextAttribs` trả `NULL`.
- Entry point không có trong (version, profile) ⇒ **GL_INVALID_OPERATION** và
  **không thực thi** (gate ở lớp C ABI).
- `glGetProcAddress` trả `NULL` cho entry point không hợp lệ trong context.

#### T1 — Legacy fixed-function (bước đầu)

| File | Vai trò |
|---|---|
| `include/tglmt/LegacyState.h` | `GLMatrix` (column-major 4x4), `MatrixStack` (depth 32), `LegacyState` |
| `src/gl/gl_legacy_matrix.cpp` | **26 entry point matrix stack** triển khai thật: glMatrixMode, glLoadIdentity, glLoadMatrixf/d, glLoadTransposeMatrixf/d, glMultMatrixf/d, glMultTransposeMatrixf/d, glPushMatrix, glPopMatrix, glTranslate*, glScale*, glRotate*, glOrtho, glFrustum |
| `include/tglmt/gl_legacy_types.h` | **Sinh tự động** — 428 enum compat-only (`GL_QUADS`, `GL_ACCUM`, `GL_LIGHT0`, `GL_MODULATE`, …) |
| `include/tglmt/gl_legacy.h` | **Sinh tự động** — 349 prototype legacy |
| `src/gl/gl_get.cpp` | `GL_MODELVIEW/PROJECTION/TEXTURE_MATRIX`, `*_STACK_DEPTH`, `GL_CURRENT_COLOR/NORMAL/TEXTURE_COORDS` |
| `src/gl/gl_legacy_vertex.cpp` | **83 lệnh** immediate mode + current vertex attributes: `glBegin`/`glEnd`, `glVertex*` (18), `glColor*` (32), `glNormal*` (4), `glTexCoord*` (16), `glMultiTexCoord*` (16), `glSecondaryColor*` (4), `glIndex*` (12), `glEdgeFlag*` (2) + **ghép primitive** theo spec |
| `src/gl/gl_texture.cpp` | `glActiveTexture` đồng bộ `legacy.activeTextureUnit` (spec GL 1.3 §2.8.1) |

**Semantics matrix stack đã kiểm chứng** (spec OpenGL 1.x/2.1):
ma trận column-major; `current = current * M` (M áp trước); transpose khi
nạp `glLoadTransposeMatrix`; `glOrtho`/`glFrustum` **chỉ** hợp lệ ở
`GL_PROJECTION` (nếu không ⇒ `GL_INVALID_OPERATION`); push/pop vượt độ sâu ⇒
`GL_STACK_OVERFLOW` / `GL_STACK_UNDERFLOW`; `r==l` ⇒ `GL_INVALID_VALUE`.

---

### Test

| Test ID | Nội dung | Kết quả |
|---|---|---|
| `test_context_version` | Tạo context cho **mọi** version 1.0–4.6 × profile hợp lệ (28 context), `GL_VERSION`/`GL_MAJOR_VERSION`/`GL_MINOR_VERSION`/`GL_CONTEXT_PROFILE_MASK`/`GL_CONTEXT_FLAGS`/`GL_SHADING_LANGUAGE_VERSION`, pname version-gating, gate entry point theo 4 ca, `getProcAddress` theo profile, từ chối attribs mâu thuẫn, self-check bảng gate (657/1048) | **PASS** |
| `test_legacy_matrix` | Matrix stack: identity, translate, thứ tự nhân (2 chiều), transpose, push/pop, stack overflow/underflow, ortho/frustum + lỗi, matrix mode sai, stack riêng theo mode, `GL_PROJECTION_MATRIX` đọc lại, Core Profile ⇒ INVALID_OPERATION + INVALID_ENUM | **PASS** |
| `test_legacy_immediate` | Immediate mode: cân bằng glBegin/glEnd, glBegin lồng, glBegin mode sai, glVertex ngoài glBegin, chụp current attributes theo từng đỉnh, ghép primitive cho 9 mode (kể cả `GL_QUAD_STRIP` = `(2i,2i+1,2i+3,2i+2)` và winding đảo của `GL_TRIANGLE_STRIP`), multi-texture current texcoord theo unit, Core Profile ⇒ INVALID_OPERATION | **PASS** |

**Output thật:**
```
100% tests passed out of 188
```
(`ctest -j8` trong `build-work`, build Debug, backend Null — nhãn môi trường
`REFERENCE_ONLY` cho state machine, **không** phải `A11_DEVICE`.)

---

### Trạng thái coverage (đo được, `docs/OPENGL_API_COVERAGE.md`)

- GL 4.6 **Core**: 657/657 command có prototype export (**PARTIAL**: mới có
  version-gate, hành vi runtime từng lệnh chưa đổi).
- GL 4.6 **Compatibility**: 1048 lệnh; **349 legacy fixed-function đã có
  prototype + gate**, trong đó **109** đã implement thật + test (26 matrix
  stack + 83 immediate mode / current vertex attributes); **240** còn là stub
  trung thực (`UNIMPLEMENTED` + giá trị an toàn).
- Extension: 1066 entry point trong bảng `getProcAddress`.

### NOT_VERIFIED

- **Chưa chạy trên Apple A11 thật.** Mọi test mới chạy trên backend Null
  (`SIMULATOR`/`REFERENCE_ONLY`). Cần chạy lại `tests/unit/test_context_version`
  và `test_legacy_matrix` trên iPhone 8/X để gắn nhãn `A11_DEVICE`.
- **Đường draw legacy chưa tồn tại**: matrix stack + current vertex attributes +
  immediate mode đã có state, đã gom đỉnh và **đã ghép primitive** (test kiểm
  được thứ tự đỉnh), nhưng **chưa** nối vào Metal draw path ⇒ chưa render được
  hình fixed-function. Trạng thái: `PARTIALLY_IMPLEMENTED`.
- **Lighting / fog / texture env / display list / evaluator / selection-feedback /
  pixel ops / accumulation** chưa implement.
- **GLSL cũ (1.10 → 3.30)** chưa có; `glsl_to_msl.cpp` mới chỉ hiểu GLSL 4.60.
- **Geometry shader emulation** chưa viết (A6 bắt buộc emulation — hiện chưa
  có, không được kết luận `HARDWARE_LIMITED`).
- 2 giới hạn Metal cần đo trên thiết bị: số texture argument table và giới hạn
  `[[stage_in]]` của fragment — tài liệu Apple hai ấn bản mâu thuẫn (31 vs 96;
  60 vs 124). Đã có đoạn đo trong `docs/METAL_A11_CAPABILITIES.md` §4.
- `docs/METAL_A11_LIMITATIONS.md` (bản cũ) **không** được sửa; bản mới ở
  `docs/HARDWARE_LIMITATIONS.md` (đã ghi rõ chỗ nào sai).

### Blocker

1. **Đường draw legacy** cần một chương trình MSL sinh cho fixed-function
   (lighting/fog/texenv) + pipeline key riêng + vertex layout legacy. Thiết kế
   đề xuất: `docs/LEGACY_TO_METAL_MAPPING.md` §"coexistence".
2. **Quy tắc API không hợp lệ bên trong `glBegin`/`glEnd`** cần bảng riêng
   (spec GL 1.x §2.6 liệt kê ~20 lệnh bị cấm).
3. **`glGetIntegerv` pname-level gate** hiện mới phủ 12 pname compat-only; các
   pname fixed-function còn lại (light/material/fog/texenv) chưa có → sẽ phải
   mở rộng `CompatOnlyPname` khi implement.
---

## Session 2026-11-12 — Fixed-function thật: lighting/material/fog/texenv + đường draw legacy + gate Core↔Compat

### Bối cảnh

Session trước dừng ở "state có, chưa render". Session này đóng lỗ hổng đó:
implement **fixed-function pipeline thật** (lighting/material/fog/texture env) +
**đường draw fixed-function** + **gate Core/Compatibility đúng theo registry**.

**Nguồn spec đã tải và đọc trực tiếp** (registry.khronos.org trả 403, dùng
mirror GitHub chính thức `KhronosGroup/OpenGL-Registry`):
`glspec21.pdf` (394 trang) + `glspec42.compatibility.20110808.withchanges.pdf`
(741 trang) + `glspec13.pdf` (296 trang). Mọi công thức dưới đây đã đối chiếu
với văn bản PDF, không suy đoán.

---

### Đã làm

#### 1. State fixed-function mở rộng (`include/tglmt/LegacyState.h`)

| Struct | Nội dung |
|---|---|
| `LegacyLight` | 8 nguồn sáng (spec §2.14.4 "at least 8 sets of light parameters"): acli/dcli/scli/Ppli/sdli/srli/crli/k0/k1/k2 + cờ enabled |
| `LegacyMaterial` | acm/dcm/scm/ecm/srm + color-index (am,dm,sm) |
| `LegacyLightModel` | acs, vbs (local viewer), tbs (two-side), ces (color control) |
| `LegacyColorMaterial` | face + mode |
| `LegacyFog` | mode, d, s, e, Cf, coordSrc, hint, fog coord hiện tại |
| `LegacyTexEnv` | mode, env colour, đủ tham số GL_COMBINE (RGB/ALPHA combiner, SRCn, OPERANDn, scale) |
| `LegacyTexGen` | 4 coord × (mode + plane) |

**Mặc định đúng spec** (spec GL 2.1 Table 2.10, PDF p.61) — đã ghi trong code:
material ambient (0.2,0.2,0.2,1), diffuse (0.8,0.8,0.8,1); **dcli/scli của
LIGHT0 = (1,1,1,1) nhưng của LIGHTi (i>0) = (0,0,0,1)**; Ppli = (0,0,1,0);
**vbs (LOCAL_VIEWER) mặc định = FALSE**; acs = (0.2,0.2,0.2,1);
ColorMaterial face=FRONT_AND_BACK, mode=AMBIENT_AND_DIFFUSE (spec §2.14.4).

#### 2. Entry point mới (38 lệnh, `src/gl/gl_legacy_{light,fog,texenv,alpha}.cpp`)

- **T1-S5 — Lighting & materials (18)**: `glLight{f,i,fv,iv}`,
  `glMaterial{f,i,fv,iv}`, `glLightModel{f,i,fv,iv}`, `glColorMaterial`,
  `glShadeModel`, `glGetLight{fv,iv}`, `glGetMaterial{fv,iv}`.
- **T1-S6 — Fog (4)**: `glFog{f,i,fv,iv}` + `glFogCoord{f,d,fv,dv}`.
- **T1-S7 — Texture env & gen (15)**: `glTexEnv{f,i,fv,iv}`, `glTexGen{f,i,fv,iv,d,dv}`.
- **Alpha test (1)**: `glAlphaFunc` (trước đây là stub).

**Quy tắc đặc biệt đã implement đúng spec:**

- **`glLight` POSITION/SPOT_DIRECTION transform bằng modelview TẠI LÚC GỌI**
  (spec GL 2.1 §2.14.2, PDF p.66): "The current model-view matrix is applied to
  the position parameter … when that position is specified"; SPOT_DIRECTION chỉ
  bằng 3×3 trên-trái. Sau đó đổi modelview KHÔNG di chuyển light đã đặt.
  → `src/gl/gl_legacy_light.cpp` (`TransformLightPosition`).
- **Table 2.9 (`(2c+1)/(2^31−1)`) CHỈ áp cho tham số MÀU**; position/direction/
  real (shininess, spot exponent, attenuation) chuyển kiểu TRỰC TIẾP
  (spec §2.14.2). Sai ở đây ⇒ vị trí (1,0,0,1) ra 1e-9.
  → `src/gl/gl_legacy_light.cpp` (`IntToFloat` vs `CopyIntsDirect`).
- **`glGetMaterialfv(FRONT|BACK)` trả CHỈ giá trị của mặt đó** (spec 4.2C §6.1.3
  p.493: "face must be either FRONT or BACK"); bản `FRONT_AND_BACK` trả 2×count
  (tương thích Mesa). Trước đó ghi 8 float vào buffer 4 float của caller ⇒
  **buffer overflow** (crash).
- **`glGetLightfv` trong eye space** — spec 4.2C p.493: "POSITION and
  SPOT_DIRECTION return values in eye coordinates".
- Lỗi: enum sai ⇒ INVALID_ENUM; spot exponent ∉[0,128], spot cutoff ∉[0,90]∪{180},
  attenuation < 0, shininess ∉[0,128] ⇒ INVALID_VALUE; lệnh bị từ chối **toàn bộ**
  (không ghi một phần).
- **Fog**: 3 phương trình spec eq. 3.29/3.30/3.31; f clamp [0,1]; chỉ RGB bị ảnh
  hưởng; `FOG_DENSITY < 0` ⇒ INVALID_VALUE (spec 4.2C p.366).
- **Texture env**: mode GL_REPLACE/MODULATE/DECAL/BLEND/ADD/COMBINE; đủ
  GL_COMBINE_RGB/ALPHA + SRCn_RGB/ALPHA + OPERANDn_RGB/ALPHA + scale.
- **TexGen**: OBJECT_LINEAR / EYE_LINEAR / SPHERE_MAP / REFLECTION_MAP /
  NORMAL_MAP; **SPHERE_MAP/REFLECTION_MAP/NORMAL_MAP với R hoặc Q ⇒
  INVALID_ENUM** (spec GL 1.3 §2.11 p.38–39).

#### 3. T0.9 + T0.8 — Gate Core ↔ Compatibility theo REGISTRY (không hardcode)

`tools/gen_compat_tables.py` (292 dòng) sinh `src/gl/gl_compat_tables_gen.cpp`:
- **48 enable cap compat-only** ⇒ ở Core Profile `glEnable`/`glDisable`/
  `glIsEnabled` sinh **GL_INVALID_ENUM** (trước đây chấp nhận im lặng ⇒
  "state nói dối app").
- **189 pname compat-only** ⇒ `glGetIntegerv`/`glGetFloatv` sinh
  **GL_INVALID_ENUM** ở Core (bảng tay cũ chỉ phủ 12 pname).

**Phát hiện ALIAS quan trọng** — registry dùng CÙNG giá trị cho cap core và
cap compat-only: `0x3000` = `GL_CLIP_PLANE0` (compat) **và** `GL_CLIP_DISTANCE0`
(core). Generator **loại** mọi giá trị có alias core ⇒ nếu không,
`glEnable(GL_CLIP_DISTANCE0)` ở Core sẽ bị từ chối oan ⇒ hỏng app dùng shader
thật. Cùng kiểu: `0x0D32` = `GL_MAX_CLIP_PLANES`/`GL_MAX_CLIP_DISTANCES`.
→ `tools/gen_compat_tables.py` (`build_group`, phát hiện alias).

#### 4. B.2 — Bảng lệnh BỊ CẤM trong glBegin/glEnd

`src/gl/gl_legacy_beginend.cpp` (129 dòng) + `include/tglmt/LegacyBeginEnd.h`.
Danh sách lấy từ spec GL 2.1 §2.6.3 (glspec21.pdf PDF p.19–20) — khớp văn bản spec:
- **Được phép**: Vertex/Color/SecondaryColor/Index/Normal/TexCoord/
  MultiTexCoord/VertexAttrib/FogCoord, ArrayElement, EvalCoord/EvalPoint,
  **Material**, CallList/CallLists, EdgeFlag.
- **Bị cấm** ⇒ INVALID_OPERATION: ma trận, viewport, lighting/lightmodel/
  colormaterial/shademodel, fog, texenv/texgen, enable/disable, draw*, pixel ops,
  selection/feedback/render mode, eval mesh, map1/map2, clip plane, alpha func,
  polygon mode/offset, point size, stipple, và **client-state** (spec cho phép
  "may or may not be generated" — TGLMT sinh lỗi cho an toàn).
- **Khớp TÊN lệnh, không khớp tiền tố**: `glColorMaterial` phải khớp base
  cấm `glColorMaterial`, KHÔNG được coi là lệnh được phép `glColor`
  (`NameIs` + `IsTypeSuffix`).
- Guard được cài vào **69 entry point** (26 matrix + 18 light + 4 fog +
  10 texenv + 1 alpha + 8 raster + 1 draw + glBegin/glEnd).

#### 5. T1-S4 — Đường draw fixed-function (BLOCKER B.1 đã đóng)

`src/gl/gl_legacy_draw.cpp` (1223 dòng) + `include/tglmt/LegacyDraw.h`:
- **Chương trình fixed-function = cặp `metal::ILibrary` (VS+FS) sinh ra**, nằm
  NGOÀI `Context::programs` ⇒ không phải GL program object (không xuất hiện
  trong `glGetProgramiv`, `glUseProgram` không chọn được).
- **Không sửa `Context::PipelineKey`**: `vsLib`/`fsLib`/`programGen` đã đủ tách
  chương trình legacy khỏi mọi program modern (đúng như
  `docs/LEGACY_TO_METAL_MAPPING.md` §2.4 dự đoán).
- **Dispatch**: fixed-function chỉ dùng khi (a) không có program object nào in
  use, (b) profile ≠ Core, (c) đó là draw fixed-function thật.
- **"Hình dạng"** (lighting/fog/alpha test/two-sided/flat/số texture unit) được
  BAKED vào MSL; **giá trị** (light, material, fog, ma trận, texenv) đi qua
  uniform staging sẵn có. Đổi shape ⇒ sinh lại chương trình (`linkGen++`).
- **`glEnd` giờ render NGAY** (spec GL 2.1 §2.6) — trước đó batch chỉ được
  flush khi có draw/clear kế tiếp ⇒ sai thứ tự GL.
- Vertex layout cố định 6×float4 = 96 B ⇒ `PipelineKey::stride` ổn định.

#### 6. Sửa 8 lỗi enum thật (do dùng số viết tay thay vì header sinh tự động)

| Enum | Sai | Đúng | Hậu quả nếu không sửa |
|---|---|---|---|
| `GL_SMOOTH` | 0x8DDA | **0x1D01** | `glShadeModel(GL_FLAT)` trả INVALID_ENUM |
| `GL_FLAT` | 0x8DDB | **0x1D00** | như trên |
| `GL_REPLACE` | 0x8001 | **0x1E01** | `glTexEnvi(..., GL_REPLACE)` bị từ chối |
| `GL_SUBTRACT` | 0x800A | **0x84E7** | combiner sai |
| `GL_DOT3_RGB` | 0x8570 | **0x86AE** | `0x8570` là `GL_COMBINE` — nhầm 2 khái niệm |
| `GL_EYE_LINEAR`/`GL_OBJECT_LINEAR` | đảo | **0x2400 / 0x2401** | texgen dùng sai mode |
| `GL_CONSTANT/LINEAR/QUADRATIC_ATTENUATION` | 0x0B47-49 | **0x1207-1209** | attenuation query trả sai |
| `GL_COLOR_INDEXES` | 0x8D56 | **0x1603** | material color-index sai |

**Sửa triệt để**: mọi hằng số enum trong code legacy giờ lấy từ header **sinh
tự động** (`gl46_types.h` / `gl_legacy_types.h`, từ `docs/khronos/gl.xml`) —
không còn số viết tay.

#### 7. Sửa 3 lỗi hành vi phát hiện qua bảng state registry

- **`glGetMaterialfv` ghi 8 float vào buffer 4 float của caller** ⇒ buffer
  overflow (crash). Đã sửa theo spec 4.2C §6.1.3.
- **`glGetIntegerv(GL_LOGIC_OP)`** — `GL_LOGIC_OP` (0x0BF1) đã bị **gỡ khỏi
  Core Profile từ 3.2** (registry); pname Core là `GL_LOGIC_OP_MODE` (0x0BF0).
  Test cũ `test_logic_op_state` assert hành vi KHÔNG đúng theo spec ⇒ đã sửa
  test + dùng khoá shadow 0x0BF0.
- **`include/tglmt/gl46_pnames.h` cũ** (964 pname) ⇒ sinh INVALID_ENUM oan cho
  pname hợp lệ. Đã regenerate (1011 pname).

---

### Test (6 test mới, tất cả PASS)

| Test ID | Nội dung | Kết quả |
|---|---|---|
| `test_legacy_lighting` | Mặc định spec (material/light/light model/color material/shade model), round-trip setter/getter, **transform POSITION theo modelview tại lúc gọi**, ràng buộc giá trị → INVALID_VALUE, enum sai → INVALID_ENUM, lệnh bị từ chối **toàn bộ**, `glGetMaterialfv` chỉ trả mặt được hỏi, Core ⇒ INVALID_OPERATION + pname ⇒ INVALID_ENUM, Compatibility ⇒ chạy thật | **PASS** |
| `test_legacy_fog` | Mặc định (EXP, d=1, s=0, e=1, Cf=(0,0,0,0), FRAGMENT_DEPTH), round-trip 4 biến thể, density<0 ⇒ INVALID_VALUE, mode sai ⇒ INVALID_ENUM, ptr null ⇒ INVALID_VALUE, Core ⇒ gate, Compatibility ⇒ chạy thật | **PASS** |
| `test_legacy_texenv` | Mặc định env + combiner theo spec GL 1.3 p.147, mặc định TexGen theo p.39, round-trip, **state per-texture-unit** (env lẫn texgen), R/Q + SPHERE_MAP ⇒ INVALID_ENUM, Core ⇒ gate | **PASS** |
| `test_legacy_begin_end` | 20 lệnh cấm ⇒ INVALID_OPERATION, 12 lệnh được phép ⇒ không lỗi, **lệnh bị cấm KHÔNG được thực thi** (state không đổi), glBegin lồng/glEnd lạ, Core ⇒ INVALID_OPERATION | **PASS** |
| `test_compat_profile_gates` | Self-check 2 bảng sinh tự động (48 cap / 189 pname), cap/pname core KHÔNG nằm trong bảng, **alias 0x3000 không bị reject**, Core ⇒ reject mọi cap + pname compat-only, Compatibility/Legacy 1.5 ⇒ cho phép | **PASS** |
| `test_legacy_draw` | Chương trình legacy nằm NGOÀI `Context::programs`, `GL_CURRENT_PROGRAM` = 0, geometry (3 đỉnh / 3 index), trace Null (Triangle, 3 index), uniform theo state (model-view, light, material, fog), 6 shape khác nhau, glEnd render ngay | **PASS** |

**Output thật:**
```
100% tests passed out of 194
Total Test time (real):   9.98 sec
```
(`ctest -j8` trong `build-work`, build Debug, backend Null — nhãn môi trường
`REFERENCE_ONLY`, **không** phải `A11_DEVICE`.)

---

### NOT_VERIFIED (quan trọng — chưa được chứng minh)

- **Chưa chạy trên Apple A11 thật.** Mọi test chạy backend Null ⇒ đường draw
  legacy **chưa** được đối chiếu với pixel thật. Trạng thái của đường draw:
  `PARTIALLY_IMPLEMENTED` (code + state + trace đúng; **pixel chưa verify**).
- **12 MSL sinh ra (6 shape × VS+FS) đã biên dịch được bằng compiler Metal
  thật** (`xcrun -sdk macosx metal -c` → 12/12 OK) nhưng **chưa** chạy trên GPU.
- **`GL_FLAT` (shade model)** có code + `[[flat]]` nhưng **chưa verify** pixel.
- **`GL_FOG_COORD`** (fog coord theo client attribute) mới chỉ có uniform
  `currentCoord`, **chưa** per-vertex ⇒ `PARTIALLY_IMPLEMENTED`.
- **Fixed-function kiểu vertex-array** (`glVertexPointer` + `glDrawArrays`
  không qua immediate mode) **chưa** triển khai ⇒ draw đó vẫn bị bỏ.
- **Display list / evaluator / selection+feedback / pixel ops / accumulation**
  chưa implement.
- **GLSL cũ (1.10 → 3.30)** chưa có; `glsl_to_msl.cpp` mới chỉ hiểu GLSL 4.60.
- **Geometry shader emulation** chưa viết (A6 bắt buộc — không được kết
  luận `HARDWARE_LIMITED`).

### Blocker (còn lại)

1. **Chạy test trên iPhone 8/X (A11)** để chuyển nhãn `REFERENCE_ONLY` →
   `A11_DEVICE` và **đối chiếu pixel** của đường draw fixed-function.
2. **Fixed-function vertex-array** (`glVertexPointer`/`glArrayElement`) — hiện
   đường draw chỉ nhận dữ liệu từ immediate mode.
3. **`GL_FOG_COORD` per-vertex** + **`GL_FLAT` verify pixel**.
4. **`tglmtGetProcAddress` trả `NULL` cho entry point extension chưa advertise**
   (T0.7) — hiện vẫn trả con trỏ cho mọi entry point trong bảng.
5. **GLSL 1.10/1.20/1.30/1.40/1.50/3.30** trong `glsl_to_msl.cpp`.

### Bước tiếp theo (đề xuất session kế)

1. **T1-S8 — Legacy rasterization** (clip plane, polygon stipple, line stipple,
   point size, polygon mode) + **T1-S15 — client-side vertex arrays** (mở
   khóa fixed-function vertex-array).
2. **T1-S11 — Display lists** (command stream + `GL_COMPILE`/`GL_COMPILE_AND_EXECUTE`).
3. **T1-S13 — Selection & feedback** (CPU) + **T1-S10 — Pixel ops**.
4. **T2.1 — GLSL 1.30/1.40/1.50/3.30** trong `glsl_to_msl.cpp`.
5. **Chạy `apps/aquarium` trên iPhone 8/X** để lấy pixel thật của đường draw
   fixed-function.
