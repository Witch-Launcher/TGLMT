# TODO.md — TGLMT

Ưu tiên theo tier (xem `docs/prompts/TGLMT_GLSL_SHADER_RELIABILITY.md`). Mỗi mục ghi rõ:
**vì sao**, **file dự kiến**, **test ID**, **exit criteria**.

Trạng thái: `[ ]` chưa làm · `[~]` đang làm · `[x]` xong (có test PASS).

## Shaderpack errors từ log A11 (đã chẩn đoán, regression tests đã thêm + PASS)

- [x] Tái hiện lỗi MSL return type (`int` nhận biểu thức `float3`) của
  `ComplementaryReimagined_r5.9.3`; regression `test_regression_shaderpack_return_type`
  PASS (pow2 overload vec3→float3, int literal→int). *File:* `src/gl/glsl_to_msl.cpp`.
  *Note:* cần tiếp cận source pack thật để khóa chặt sự gốc lỗi.
- [x] Tái hiện lỗi thiếu `iris_Entity` trong `TGLMT_VIn` của shader `TEXTURED`;
  regression `test_regression_shaderpack_iris_entity` PASS (active attribute,
  location, forceUnsignedAttr, MSL field). *File:* `src/gl/glsl_to_msl.cpp`,
  `src/gl/gl_program.cpp`.
- [x] Tái hiện lỗi converter báo `helper dayBlend` sai arity;
  regression `test_regression_shaderpack_helper_overload` PASS (3-param OK,
  2-param overload OK, 1-param fail rõ arity). *File:* `src/gl/glsl_to_msl.cpp`.

---

## Compiler mới (theo ADR docs/compiler/ADR/) — pipeline hoàn thiện, đang implement pass chi tiết + nối GL lifecycle

- [x] Nền tảng: `include/tglmt/compiler/ShaderIR.h` (IR core, Compiler interface),
  `include/tglmt/compiler/Lexer.h` + `src/compiler/Lexer.cpp` (lexer),
  `src/compiler/Compiler.cpp` (RealCompiler pipeline, không silent success).
  CMake: `src/compiler/*.cpp` + ir/passes/backend/metal vào `tglmt_objs`.
- [x] Preprocessor (ý nghĩa chuẩn: macro, #if biểu thức, defined, nested,
  #version/#extension/#line, include/import). Test `test_preprocessor` PASS.
- [x] Parser/AST: TU, declaration, struct, interface block, layout, function
  overload, expression, statement, array, constructor, swizzle, control flow.
  Test `test_parser` PASS.
- [x] Bảng ký hiệu/phạm vi, kiểu hệ/type-checker, phân giải overload,
  l-value/r-value, ngữ nghĩa stage (vertex/fragment/geometry/tess/compute).
  Test `test_semantic` PASS (ca phải fail đổi sang `pow2(bvec3)` vì GLSL
  §4.1.10 cho implicit `ivec3→vec3`).
- [x] Typed IR + verifier (`src/compiler/ir/IR.h/.cpp`, `verifyModule/Function/Block`).
  AstToIR AST→IR (`src/compiler/ir/AstToIR.h/.cpp`).
- [~] Các pass: ConstantFolding, DCE, Canonicalization, LayoutLowering —
  khai báo xong, chạy OK (đệm), chưa implement chi tiết SSA transform.
- [x] MSL backend thật (`src/compiler/backend/metal/MSLBackend.cpp`): emit từ
  structured IR (entry VS/FS/compute, helper params, mutable globals, scoped
  local rename, numeric casts, matrix resize/`radians` helper, `[[stage_in]]`
  attributes). 79/79 corpus emit MSL và qua `xcrun metal -c`
  (`tests/integration/test_compiler_msl_metal_corpus.cpp`, 8 worker, 6.21s).
- [x] Corpus Minecraft 26.1.2 (`tests/corpus/mc-26.1.2-shaders`): 79/79 file ×
  2 biến thể compile PASS qua pipeline mới — `tests/integration/test_compiler_new_pipeline_corpus.cpp`
  (CTest #10). Fix lexer (nhiều comment liên tiếp, `&&`/`||`/`^^`) + parser
  (shift, logical, qualifier, interface instance, array ctor, for-init, postfix
  ++/--) + semantic (implicit conversion §4.1.10, matrix/vector result, sampler
  dims/scalar, textureProj/textureLod/textureGrad, texelFetch buffer, function
  trùng signature).
- [x] Shadow validation trong GL lifecycle: compile (`glCompileShader`) +
  link interface (`glLinkProgram` → `ShadowValidateLink`, `LNK-001/002`) sau
  env `TGLMT_NEW_COMPILER_SHADOW=1`; `test_mc_corpus` 0 failure. Converter cũ
  vẫn là đường render (D-011). `tests/unit/test_compiler_link_interface.cpp`
  PASS.
- [x] Tối ưu thời gian biên dịch pipeline mới: sửa `Lexer::locationAt` O(n²)
  → line-index, reserve token vector, keyword `string_view`; corpus
  577.6ms → ~148ms (3.9×, median 5.37 → ~1.89ms/shader). `ctest` serial
  225/225 PASS, 115.30s.
- [x] **glslang + SPIRV-Cross** (submodule) thay frontend tự viết cho đường
  dịch GLSL: `src/compiler/backend/glslang/GlslangBackend.cpp`,
  `CreateGlslangCompiler()`. Corpus 79/79 MSL + `xcrun metal -c` PASS
  (`test_glslang_spirv_cross_corpus`); varying location khớp sau link
  (`test_glslang_stage_io`); shadow `TGLMT_GLSLANG_SHADOW=1` chạy `test_mc_corpus`
  0 fail; iOS build + link `libtglmt.a` (đã merge deps) PASS. D-013/ADR-007.
- [ ] Chuyển **đường render** từ `glsl_to_msl.cpp` sang glslang khi có
  pixel/differential trên A11; giữ converter cũ đến lúc đó (D-011).
- [ ] Verify GLSL legacy/compatibility (`#version 110–150`) qua glslang +
  SPIRV-Cross; hiện mới đo corpus 330 core ⇒ `NOT_VERIFIED`.
- [x] Chạy lại **full ctest** sau tích hợp glslang: **227/227 PASS,
  190.77s serial** (build từng target + `strip -x` để vừa đĩa).
- [ ] Tối ưu tiếp semantic (62–73ms/corpus) và cache metallib runtime
  (cold/warm benchmark trước khi chọn cache).
- [~] Regression test byte-identical MSL (cổng D-009) + pixel differential.
  Shaderpack regressions (pow2, iris_Entity, dayBlend) đã có test PASS nhưng
  qua converter cũ, chưa qua pipeline mới.

---

## D-014 — Hybrid ABI + raw VS/FS path (2026-11-27)

- [x] **D14.1** Adapter raw VS/FS core ≥330: plain uniform slot 16, UBO/SSBO/
  atomic 17+, texture/sampler raw; reflection `msl*Slot`; explicit image/atomic
  binding. Test: `test_mc_corpus`, `test_dual_source`, `test_mc_terrain_ubo_real`.
- [x] **D14.2** Re-emit MSL lúc link với location cuối; overwrite
  `pr.vertexMSL`/`pr.fragmentMSL`. Test: `test_mc_corpus` 35/35 + 70/70 MSL
  compile `xcrun metal`.
- [x] **D14.3** Compatibility shim: `NormalizeVersion`,
  `DedupeIdenticalUniformBlocks`, `DedupeIdenticalFunctions`. Test:
  `test_mc_corpus` (end_portal, terrain).
- [x] **D14.4** Fallback converter cũ cho legacy/compatibility/subroutine/
  compute (khi adapter raw lỗi)/tess/`TGLMT_SPIRV_SHADER=0`. Test:
  `test_subroutine_api`, `test_compute_query_indirect`,
  `test_uniform_loc_reflection`.
- [x] **D14.5a** Image/atomic raw slot + binding duy nhất (block 100000+,
  sampled image 200000+, storage image 300000+, atomic 320000+); sửa
  `storage_images` vs `separate_images`; chèn atomic param. Test:
  `test_raw_abi_slots` PASS, 217/217 ctest, 70/70 MSL Metal compile.
- [x] **D14.5b** **N/A desktop GL**: `uniform sampler s`/`texture2D` là cú pháp
  Vulkan GLSL; glslang từ chối ở desktop GL. Desktop dùng combined `sampler2D`
  + `glBindSampler` (đã có). Không thêm list riêng.
- [x] **D14.6** Compute qua SPIR-V (Phase 2) — adapter + link + dispatch slot
  raw; fallback converter cũ khi adapter lỗi. Test: `test_compute_spirv_raw`
  (plain uniform 16, SSBO 17, atomic 18, image 0/1, localSize 8x4x2), MSL
  compile `xcrun metal`; `ctest` 218/218.
- [x] **D14.7** TCS/TES qua SPIR-V (Phase 3) — subset raw chạy E2E; phần
  ngoài subset (isolines, stride/patch mismatch) vẫn fallback legacy.
  - [x] **D14.7a** Adapter/link/draw raw cho TCS/TES không resource, không
    `gl_in`/`gl_out`/`gl_ClipDistance`; patch factor quad→triangle, TES
    `spvIn` stride, TES→FS location. Test: `test_tess_spirv_raw` PASS;
    `test_tess_draw_apple` raw E2E PASS trên macOS (`OTHER_GPU`); 11 test tess
    PASS; `ctest` 219/219.
  - [x] **D14.7b** Raw tess resource: plain uniform 16, UBO/SSBO/atomic
    17..19, sampler/image; reserve buffer nội bộ 20..30. Test:
    `test_tess_raw_resources_apple` PASS (TCS: uniform + sampler + UBO + SSBO
    + atomic + image; TES: uniform + sampler + UBO + image), `ctest` 220/220.
  - [x] **D14.7c** Raw tess VS capture (`gl_in` từ VS), `gl_out`/`gl_in`
    control-point position, clip distance, indexed/baseVertex. Test:
    `test_tess_raw_input_apple` PASS; `test_tess_vs_capture_apple` PASS raw;
    tri/quad CP3→CP5 PASS raw; cull/clip PASS raw; 13/13 test tess PASS;
    `ctest` 221/221.
- [~] **D14.8** Argument table limits: preflight sampler 16/texture 96;
  argument buffer fallback khi >31 buffer (deferred).
  - [x] Preflight sampler/texture per stage trước MSL compile; link fail với
    infoLog `HARDWARE_LIMITED`; `GL_MAX_TEXTURE_IMAGE_UNITS` = 16. Test:
    `test_argument_table_limits` (16 PASS, 17 FAIL; macOS `OTHER_GPU`),
    `ctest` 222/222.
  - [ ] Argument buffer fallback khi >31 buffer (chưa làm).
- [ ] **D14.9** Chạy Iris shaderpack thật + pipeline/pixel trên A11; chuyển nhãn
  `REFERENCE_ONLY` → `A11_DEVICE`.

---

## D-015 — Audit fixes (2026-12-10) — backlog còn lại

- [~] **Shaderpack Iris 1.21.11 qua ApiBridge: 11 pack đã test trên Mac, 4 fix adapter — chờ xác nhận `A11_DEVICE`** (session 2026-12-14 (17) phần 2)
  (chi tiết bảng kết quả trong PROGRESS phiên 17 phần 2; ảnh/log ở `/tmp/shaderpacks-run/runs/`):
  chạy ngon: MakeUp 9.6b, Complementary Reimagined/Unbound r5.10.1 (compile lâu), BSL 10.1.9,
  Bliss 2.1.2, Sildur's v2.02, SDV 1.3.9.h (sau fix pad FS output), Complementary v4.7 (lỗi hẹp).
  Fix kèm test FAIL→PASS: struct-IO expansion (`test_spirv_struct_io`), `length_squared`
  rename (ca F `test_spirv_bias_shadow`), pad FS output <4 comp → vec4 `(0,0,1)`
  (ca B `test_spirv_struct_io`; SDV pipeline error 83→0), GetProcAddress extension
  fallback (`test_context_version` ca mới). IPA fix8 (dylib `0fb9bc16…`).
  Còn mở: **Solas** — LWJGL capability `glClearTexImage`=0 trong harness Mac (JNI
  provider không qua GetProcAddress của TGLMT, đã diag 0 query; unit fallback PASS
  nhưng không chữa được harness ⇒ `NOT_VERIFIED` cho iOS); **Photon** — chặn ở
  sampler thứ 17 > giới hạn Metal 16/stage (cần argument-buffer fallback D14.8);
  **IterationVX** — Iris `ClosedFileSystemException` lúc load (trước GL, không phải
  TGLMT; GL thật GPU-hang trên Intel nên không đối chứng được);
  `iris_Entity` Float3 (2 prog sky của Complementary v4.7) + `frameCounter`
  INT/FLOAT chưa kết luận phía.
- [~] **Nước 1.21.11: crash mip-chain + 2 lỗ hổng atlas đã fix (fix7) — chờ xác nhận `A11_DEVICE`**
  (session 2026-12-14 (17)): harness Mac chạy MC 1.21.11 thật (assets 29 +
  stage natives snapshot + ApiBridge 1.21.11 có screenshot/shaderpack endpoint
  ở `/tmp/api12111`). Crash `16x16 requests 6 mipmap levels` = TexImage level
  thừa của MC truyền thẳng xuống Metal → clamp levels ở 5 site bridge
  (`AppleMetalBridge.mm` newTextureLevels/Cube/Array/3D/Compressed);
  `test_mipchain_clamp_apple` abort→PASS. Hai lỗ hổng nữa chứng minh bằng
  pixel test `test_water_holes_apple` (FAIL→PASS): (A) `wasRT` chặn
  `PromoteGpuMipChain` khiến TexImage level>0 sau attach-RT chỉ ghi shadow
  (fix bỏ guard ở `gl_texture.cpp`); (B) wildcard deferred-clear (Resize)
  áp lên mọi FBO → xoá tile tĩnh của atlas (fix chỉ cho FBO 0,
  `gl_apple_draw.cpp` deferApplies). 16 test liên quan PASS (`OTHER_GPU`).
  GL thật đối chứng: vanilla khớp TGLMT (wedge là fog đúng); Iris+GL thật
  GPU-hang trên Intel ⇒ đường Iris `NOT_VERIFIED` theo reference. IPA
  `Witch-0.0.6-ios-tglmt-fix7.ipa` (dylib `a140d36e…`). **Còn nợ `A11_DEVICE`**:
  user cài fix7 nhìn nước vanilla + Iris. Còn mở: promote wasRT cho
  Cube/3D/Array chưa sửa; `iris_Entity` uint4 bị descriptor Float3 (2 prog
  sky khi chạy Iris+Sodium — tái hiện được, chưa sửa); `frameCounter`
  INT/FLOAT trên Complementary v4.7 (chưa kết luận phía TGLMT);
  ubodump Fog/ChunkVis budget cháy ở frame đầu dưới nước.
  **Follow-up cùng phiên:** user test tay trên Mac interactive qua TGLMT xác nhận
  nước ổn (bản trước là bản cũ đóng gói nhầm) — `OTHER_GPU`; burst 80+140 frame
  ngoài biển (đứng yên + bay) không thấy vanish. Vẫn nợ nhãn `A11_DEVICE`:
  cài fix9 trên iPhone xác nhận lại nước vanilla + Iris (fix8 user báo vẫn chớp
  trên máy thật — Mac không tái hiện được, REFERENCE ≡ TGLMT ở các điểm đã thử).
- [~] **Mây cắt hình thoi khi nhìn lên trên iOS (fix8) — khung texture-buffer + unmap gen; IPA fix9 — chờ xác nhận `A11_DEVICE`**
  (session 2026-12-15 (18)): mây 1.21.11 là 1 draw `isamplerBuffer CloudFaces`;
  SPIRV-Cross khung `spvTexelBufferCoord` W=4096 nhưng `BindBufTex` đóng khung
  W=16384 (`src/gl/gl_readpixels_dsa.cpp`) ⇒ index ≥4096 đọc sai hàng (vòng thoi);
  cộng `glUnmapBuffer`/`glUnmapNamedBuffer` không tăng `contentGen`
  (`src/gl/gl_buffer.cpp`) ⇒ cache `glTexBuffer` giữ mặt mây lần đầu. Đã fix cả hai
  + `glNamedBufferData` thiếu `storageFlags`; test hồi quy
  `test_texbuffer_unmap_apple` (B/D FAIL→PASS) + `test_texbuffer_metal_apple`;
  12 test liên quan PASS (`OTHER_GPU`). IPA fix9 (dylib `7258cc5e…`).
  **Còn nợ `A11_DEVICE`**: cài fix9 nhìn lên trời chụp lại đối chiếu `IMG_3784`.
- [~] **Nước/kelp ẩn hiện trên iOS: 4 lỗ hổng hazard atlas R1/R2/R5/R6 đã fix (fix10) — chờ xác nhận `A11_DEVICE`**
  (session 2026-12-15 (19)): (R1) ghi qua RT không đóng dấu `lastReadGen` → CPU ghi
  tức thì không chờ pass animate đang bay (`src/gl/gl_apple_draw.cpp:3186`;
  `WaitTextureInflightRead` `src/gl/gl_texture.cpp:143`); (R2) `glGenerateMipmap`
  không flush encoder → mipgen chạy trước draw (`gl_texture.cpp:1814,1829`);
  (R5) `glCopyTexImage2D`/`CompressedSyncGpu` thay gpu không xoá view cache
  (`gl_texture.cpp:2239,2706`); (R6) attach level>0 không đặt `wasRT`
  (`src/gl/gl_framebuffer.cpp:331`). Test `test_atlas_hazard_apple` ca A–D
  FAIL→PASS + 29 test liên quan PASS (`OTHER_GPU`); burst 40 shot trên Mac không
  vanish (flicker A11-only như các phiên trước). IPA fix10 (dylib `deb38989…`).
  **Còn nợ `A11_DEVICE`**: cài fix10, đứng yên dưới nước chụp đoạn kelp/mặt nước.
  Chưa sửa (ứng viên nếu còn chớp): R3 gen-stamp prediction/observer mọi đường
  commit; R4 `contentUndefined` theo từng level; sampler-array bind lặp phần tử
  (không thuộc đường animate); `gl.example` feedback-loop trong cùng pass.
- [~] **fix10 vẫn chớp kể cả Vanilla — đợt fix gen-stamp R3/R4 + contentGen (fix11), chờ xác nhận `A11_DEVICE`**
  (session 2026-12-15 (20)): ảnh `IMG_3829–3831` flip nhạt↔xanh đậm theo vùng khi
  nhìn xuống bờ; log Vanilla (`latestlog 2.txt`) cũng bị. Đã sửa: slot xoay vào
  `pendingPoolStamps` (`src/gl/gl_buffer.cpp:308`); fallback restamp chỉ khi có
  commit thật (`src/core/Context.cpp` FlushPendingEncoder); `NoteRingRef` cho
  drawIndex/bufferSizes (`src/gl/gl_apple_draw.cpp:4233`); `contentGen` bump cho
  `glClearBufferData`/Named + `glFlushMappedBufferRange` + compute-write;
  `contentUndefinedMask` theo level (`include/tglmt/Context.h:188`). Test
  `test_stale_gen_apple` (A–D FAIL→PASS, F khoá R4 trên Intel) + 15 test liên quan
  PASS (`OTHER_GPU`); Mac đối chứng GL thật: mặt khối nước giữa đã khớp sau fix
  (trước fix nhạt lệch 20.7% ô giữa). IPA fix11 (dylib `4e6d7a3e…`).
  **Còn nợ `A11_DEVICE`**: cài fix11 nhìn xuống bờ + dưới nước; nếu còn flip gửi
  log đúng đoạn để đọc ubodump ChunkSection cùng frame.
- [~] **fix11 vẫn chớp kể cả Vanilla — diag bắt flip (fix12-diag), chờ log máy thật để khoanh khâu lệch**
  (session 2026-12-15 (21)): Mac (`OTHER_GPU`) kể cả FIF=256 không tái hiện; macOS
  cấm Shared texture nên đường iOS không dựng được trên Mac. Đã thêm: dump
  ChunkSection origin `org=(x,y,z)` vài draw đầu/frame + dòng `sampnew`
  (lodMin/lodMax/noMip/gpuLv) mỗi sampler mới của texture nhiều level
  (`src/gl/gl_apple_draw.cpp`). IPA fix12 (dylib `582fe428…`). **Cần user**:
  Vanilla, đứng yên nhìn xuống mặt nước ~60s, chụp lúc flip + ghi giờ, gửi log;
  kèm giá trị Video Settings → Mipmaps hiện tại. Sau đó đối chiếu origin/sampnew
  theo frame để khoanh UBO vs sampler/LOD vs atlas content.
- [~] **fix12 vẫn chớp — diag đợt 1 đọc sai offset/cháy budget; đã sửa diag ra fix13, chờ log để khoanh UBO vs sampler vs atlas**
  (session 2026-12-15 (22)): `sampnew` cháy 300 budget ở frame 122 vào texture
  2-level; dump ChunkSection đọc org ở +0 thay vì +80 và texSize ở +68 thay vì
  +72 (struct thật `mat4@0, vis@64, texSize@72, ChunkPosition@80`). Đã sửa cả hai
  + lọc sampnew ≥4 level. IPA fix13-diag (dylib `02a8c0b6…`). **Cần user**:
  Vanilla, đứng yên nhìn xuống mặt nước ~60s + ngụp nhìn lên, ghi giờ lúc flip;
  kèm giá trị Video Settings → Mipmaps (đã hỏi nhiều lần, chưa thấy trả lời).
- [~] **fix13: ChunkSection CPU lành + Mipmaps=0 lộ rõ từ log; Fog hết budget trước frame dưới nước — diag fix14 chờ chạy**
  (session 2026-12-15 (23)): 15,494 dòng ChunkSection — texSize/org/mapped lành,
  0 xung đột cùng slice, `chunkVis<1` chỉ là ramp fade-in; mọi atlas `Created …x0`
  ⇒ Mipmaps=0, blocks tex#1272 chỉ 1 level (đường `singleLevel→noMip`); budget Fog
  cháy ở frame ~2601 nên chưa có mẫu Fog ở frame ảnh 20:58–20:59 (~3757–6388);
  dome ảnh đo ≈(20,21,22) trung tính ≠ fog dưới nước (0.025,0.025,0.253).
  Đã sửa diag: Fog trần 4/frame suốt session + `sampnew` lọc theo cỡ atlas.
  IPA fix14-diag (dylib `aa77434d…`). **Cần user**: Vanilla, đứng yên (không
  bơi/di chuyển) nhìn xuống mặt nước ~60s + ngụp nhìn lên ~30s, gửi log mới.
- [~] **fix14: sampler LOẠI TRỪ + Fog/ChunkSection nguồn lành; còn lại phía GPU-bind — diag fix15 (`fogchg`+`texprobe`) chờ chạy**
  (session 2026-12-15 (24)): `sampnew` tex#1272 đúng 1 sampler cả session;
  Fog 18,836 dòng toàn sky-fog hợp lệ (camera trên mặt nước), 0 zero;
  ChunkSection 18,838 dòng lành. Ảnh cùng góc: đen→xanh (3880/3888→3889),
  seagrass hiện dần (3893→3894→3900→3901). Đã thêm `fogchg#` (đổi Fog trong
  frame ở MỌI bind) + `texprobe#` (readback GPU lightmap/atlas mỗi 120 frame).
  IPA fix15-diag (dylib `2e9398cb…`). **Cần user**: Vanilla đứng yên nhìn bờ/
  mặt nước ~90s như đợt trước, gửi log mới.
- [~] **fix15: nước TÀNG HÌNH cả 2 map — fogchg=0/texprobe lành/draw vẫn chạy; fix16 dời texprobe + dump translucent + csbad, chờ chạy lại**
  (session 2026-12-15 (25)): ảnh 3919–3936 nước biến mất hoàn toàn;
  `fogchg#`=0 (Fog mọi bind khớp nhau kể cả translucent ⇒ LOẠI TRỪ Fog bind);
  texprobe lightmap/atlas nz ổn định cả 2 world; translucent vẫn ~240 draw/frame.
  Nghi phạm: geometry/FS của draw translucent (slice ChunkSection/attrib/alpha)
  + vị trí texprobe sau encode (flush+wait giữa AppleDrawGL). Fix16: dời
  texprobe trước tạo encoder, thêm `csbad#` (ChunkSection toàn 0 ở mọi bind),
  force-dump 4 draw translucent đầu. IPA fix16 (dylib `5f4d0a58…`).
  **Cần user**: chạy lại 1 map cũ (ưu tiên map sườn dốc), nhìn mặt nước ~60s,
  gửi log + ảnh.
- [~] **fix16: nước hiện lại (texprobe sau-encode = thủ phạm tàng hình, đã khẳng định) nhưng chớp gốc còn; kelp kéo vệt — fix17 gpuchk GPU-vs-shadow chờ chạy**
  (session 2026-12-15 (26)): ảnh 3941–3946 cùng góc: khô→nước đầy→khô + vệt
  kelp dài xuyên địa hình. Log: `csbad#`=0, `fogchg#`=0, texprobe 74 lành;
  ubodump ChunkSection 17,860 dòng toàn prog@281, prog@196 = 0 (budget cháy ở
  solid); dump translucent duy nhất (prog@196) CPU lành. Fix17: force-dump 2
  draw/mọi terrain prog (gồm cutout prog257) + `gpuchk` so GPU contents
  (main+pool) với CPU shadow cho Position/UBO. IPA fix17 (dylib `01552c7f…`).
  **Cần user**: chạy fix17 map sườn dốc ~60s đứng yên, chụp khoảnh khắc chớp/
  vệt nếu lặp lại, gửi log + ảnh.
- [~] **fix17 vô hiệu (`gpuchk`=0 vì Apple backend xoá shadow) — fix18 `vtxbad` quét đỉnh GPU trong dump, chờ chạy**
  (session 2026-12-15 (27)): ảnh 3956–3990 chớp còn nguyên (3957 nước ↔
  3958/3990 khô). Dump terrain 121/124/272 lành phía CPU. `gpuchk` không bao
  giờ in vì `glBufferData` xoá shadow trên Apple (`src/gl/gl_buffer.cpp`) —
  lỗi thiết kế probe fix17. Fix18: `vtxscan` quét mọi đỉnh của khoảng draw
  (min/max index GPU + baseVertex) tìm NaN/huge trực tiếp trên GPU contents,
  không cần shadow. IPA fix18 (dylib `016cdc31…`).
  **Cần user**: chạy fix18 cùng protocol, chụp khoảnh khắc vệt/chớp, gửi log.
- [~] **Video fix18: frame đen = phủ đúng footprint nước (abrupt, biên shoreline), entity sáng; vtxscan bắt hụt draw lỗi — fix19 colscan+ubochg, chờ quay lại**
  (session 2026-12-15 (28)): trích 53 frame từ `RPReplay_Final1797354747.mp4`
  (26.7s): nước 0s → đen dưới mực nước 1s (cát trên mực sáng, rùa/cá sáng) →
  nước 7.5s → đen+vệt kelp ~10s → nước ~22.5s. Log fix18: vtxscan 3 dòng
  bad=0 (chưa trúng draw lỗi), Fog mẫu toàn sky-blue. Fix19: `colscan`
  (Color=0 trong khoảng draw), force-dump terrain 6/prog, `ubochg#` bắt
  Fog/Globals đổi qua các frame. IPA fix19 (dylib `f3fe4945…`).
  **Cần user**: quay video ~30s bằng fix19 cùng góc nhìn cũ, gửi video+log.
- [~] **fix19: colscan/vtxscan vẫn chỉ 3 dump sạch (dedup key khóa coverage); ubochg bình thường — fix20 dump xoay vòng 180-frame, chờ quay kiểu fix18**
  (session 2026-12-15 (29)): log fix19 (37k dòng): colscan/vtxscan 3 dòng
  đều sạch; ubochg 292 dòng toàn drift Fog theo giờ ngày + Globals mẫu ổn
  định. Nguyên nhân coverage: key `(prog,vao,tex0)` trùng nhau cho mọi
  section draw ⇒ tối đa ~3 dump/session. Video fix19 góc khác (cạnh crater)
  ít thông tin chuyển đổi. Fix20: dump terrain xoay vòng mỗi 180 frame bỏ
  qua dedup (budget 120). IPA fix20 (dylib `5e446ba8…`).
  **Cần user**: quay video kiểu fix18 (trên bờ nhìn xuống mặt nước ~30s)
  bằng fix20, gửi video+log.
- [~] **fix20: 17 dump xoay vòng sạch toàn diện (kể cả translucent lành mọi mặt) ⇒ nghi pool-slot encoder bind — fix21 poolchk + dump translucent, chờ chạy**
  (session 2026-12-15 (30)): video fix20 hồ đen kéo dài; log: 17 terrain
  dump (solid ×16 + translucent prog@124 ×1) đều sạch vtxscan/colscan/UBO/
  sampler. Dump đọc main slot; encoder có thể bind pool slot stale/zero khi
  xoay slot (bufRot ~3.5/frame) — khớp đen+vệt lẻ tẻ. Fix21: `poolchk`
  main-vs-pool tại đỉnh đầu/giữa (Position+Color) + dump xoay vòng riêng
  cho translucent. IPA fix21 (dylib `58e08697…`).
  **Cần user**: chạy fix21 nhìn mặt nước 60–90s tới khi đen lặp lại, gửi log.
- [~] **fix21: poolchk im lặng (section buffer không dùng pool — giả thuyết pool chết); 6 dump translucent lành — fix22 uv2scan + encbind, chờ chạy**
  (session 2026-12-15 (31)): video fix21 (teleport ocean) đen+vệt kelp ~120s;
  log: prog@271 translucent ×6 lành mọi mặt; poolchk=0 (pool rỗng với buffer
  tĩnh); đọc code: vertex bind đồng bộ cùng draw, UBO qua RingUpload copy.
  Chưa kiểm chứng: giá trị UV2 + resolved buffer tại điểm bind. Fix22:
  `uv2scan` raw range trong dump + `encbind#` tại setVertexBuffer thật.
  IPA fix22 (dylib `fdaff37c…`).
  **Cần user**: chạy fix22 nhìn mặt nước tới khi đen lặp lại, gửi log.
- [~] **fix22: mọi lớp dữ liệu đã đo đều sạch (uv2scan/encbind không kết luận được) — fix23 thí nghiệm bỏ ring-copy UBO, chờ kết quả chớp còn/hết**
  (session 2026-12-15 (32)): video fix22 hồ đen kéo dài; uv2scan theo buffer
  không nhất quán (có thể dữ liệu gốc); encbind sạch nhưng cháy budget
  trong frame 1440. Chuyển sang thí nghiệm: fix23 ép UBO bind trực tiếp app
  buffer khi DiagOn (bỏ RingUpload+memo). IPA fix23 (dylib `1ae5180e…`).
  **Cần user**: chạy fix23 ~60s nhìn mặt nước, quay video ngắn, báo chớp
  còn hay hết.
- [~] **fix23: chớp VẪN CÒN (ring-copy UBO vô tội) — fix24 tắt texprobe, chờ kết quả**
  (session 2026-12-15 (33)): video fix23 nước↔khô xen kẽ rõ rệt; log sạch
  mọi probe. Nghi phạm còn lại: texprobe FlushPendingEncoder+CommitAndWait
  giữa frame mỗi 120f (lớp lỗi đã gây họa fix15) làm lệch gen-stamp dự đoán
  cho ring/pool. Fix24 = fix23 + texProbeBudget=0. IPA fix24
  (dylib `14d9df57…`).
  **Cần user**: chạy fix24 ~60s nhìn mặt nước, quay video ngắn, báo
  chớp còn hay hết.
- [~] **fix24: đen/chớp VẪN CÒN khi tắt texprobe (texprobe vô tội) — fix25 tắt pipeline cache, chờ kết quả**
  (session 2026-12-15 (34)): video fix24 (teleport (579,104,-578)) đen kéo
  dài + vệt kelp; log texprobe=0 đúng thiết kế, probe khác sạch. Đã đối
  chiếu code: encoder shadow reset đầy đủ, PipelineKey/identity đầy đủ.
  Fix25 (DiagOn): bỏ qua pipeCache, tạo pipeline mỗi draw (FPS tụt mạnh).
  IPA fix25 (dylib `7266cdf6…`).
  **Cần user**: chạy fix25 30–60s (chậm là bình thường), quay video ngắn,
  báo đen/chớp còn hay hết.
- [~] **Gốc nước/kelp biến mất trên A11: frame texture 16×16 2 level bị zero do CPU upload Shared chạy trước CB promote blit — fix đã tái hiện FAIL→PASS trên Mac; chờ IPA fix26 trên A11**
  (session 2026-12-17 (35)): log fix24 `gpunz=0/256` khớp MC 1.21.11 `animate_sprite` (`ilk.java:229` `lv = byMipLevel.length + 1`).
  `PromoteGpuMipChain` (`gl_texture.cpp:691`) blit async cũ→mới không wait; `uploadTexBytes` nhánh Shared (`replaceRegion`) không xếp hàng sau CB đó ⇒ promote blit đè zero lên level0.
  Fix `AppleMetalBridge.mm`: `AppleTexture::noteGpuWrite/waitPendingGpuWrite`, gọi ở `blitTex`/`blitCopy`/`blitCopySlices` và chờ trong `uploadTexBytes` (owner); hook `TGLMT_APPLE_STORAGE_SHARED=1`.
  Test `test_mc12111_atlas_anim_apple`: bỏ wait (code cũ) + Shared = **FAIL** `gpunz=0/256`; có fix = **PASS** `gpunz=256/256`, atlas `(0,255,0,255)`. 6/6 test Apple liên quan PASS (Mac `OTHER_GPU`).
  IPA **`Witch-0.0.6-ios-tglmt-fix26.ipa`** (dylib `e4f0d489…`, 302.771.579 byte, 759 entries, testzip sạch) tại `Angel-Aura-Amethyst-iOS/Angel-Aura-Amethyst-iOS/artifacts/`.
  **Cần user**: cài fix26, test vùng nước/kelp ~30–60s (fix25 làm chậm khi DiagOn — bình thường), quay video ngắn + gửi log nếu còn lỗi.
- [~] **Chuỗi F3 mới: `DuyAnh662, Za_d626, Apple GPU <chip>, Metal <tầng>, iOS <ver>` / `OpenGL 4.6 TLGMT, build <số>` — chờ xác nhận `A11_DEVICE`**
  (session 2026-12-15 (19)): renderer từ MTLDevice (`gpuModelName`,
  `metalFamilyTier`, `osVersionString` ở `include/tglmt/MetalInterface.h:518`,
  `src/metal/AppleMetalBridge.mm:1265`), ghép ở `src/gl/gl_error_string_debug.cpp:24`;
  version giữ chữ "TLGMT" như user yêu cầu. Test `test_f3_strings_apple` +
  `test_core_registry` PASS; harness Mac hiện đúng cả hai dòng trên F3
  (`Intel(R) KBL Unknown, Metal 2, macOS 15.7.7` / `4.6 TLGMT, build 152.…`, `OTHER_GPU`).
  **Còn nợ `A11_DEVICE`**: chụp F3 trên iPhone để đọc chuỗi `Apple GPU A11, Metal 3, iOS 16.7.x`.
- [~] **Tint 1.20.1 ĐÃ TÌM RA GỐC (writeMask đảo nibble) + fix6 — chờ xác nhận `A11_DEVICE`**
  (session 2026-12-14 (16)): `MTLColorWriteMask` đảo ngược GL (R=8,G=4,B=2,A=1) nhưng bridge cast
  thẳng ⇒ mask RGB(7) thành A+B+G, kênh R không ghi ⇒ giữ màu clear (239) = tint đỏ. Fix đảo
  nibble 2 site (`AppleMetalBridge.mm:3057`, `:3249`) + test hồi quy ca6 PASS trên Mac Intel.
  Dựng harness chạy MC 1.20.1 thật trên Mac Intel qua TGLMT (`tools/macos-minecraft/`:
  libglfw shim + interposer) — title đúng màu, pxgrid src==def. IPA
  `Witch-0.0.6-ios-tglmt-fix6.ipa` (dylib `abf04413…`). **Còn nợ `A11_DEVICE`**: cài fix6
  xác nhận menu/F3/nước trên iPhone. Squid méo 1.21.11 mở riêng sau.
- [~] **Tint 1.20.1: ringbindlate sạch ⇒ không ghi đè sau bind; tintprev fix4 lỗi guard — chờ log fix5**
  (session 2026-12-14 (15)): fix4 (len 7602176) đã chạy; `ringbindlate#`=0 qua
  3 frame ⇒ loại trừ overwrite. `tintprev#`=0 do guard `cl>=4` sai (cl=0) —
  đã sửa (`gl_apple_draw.cpp:3729`), log cửa sổ 10 float. Mac Intel (OTHER_GPU)
  ctest build-metal-lib: 49P/0F/190NotRun (thiếu binary). IPA
  `Witch-0.0.6-ios-tglmt-fix5.ipa` (dylib `916e6e1b…`). **Còn nợ `A11_DEVICE`**:
  cài fix5 gửi log, đọc tintprev prog105 (vị trí {2.0,0.41,0} trong cửa sổ).
- [~] **Tint 1.20.1 còn sau fix3: struct/staged/ringbind sạch, tint R-only đổi pha — diag tintprev+late-verify, chờ log A11**
  (session 2026-12-14 (14)): đo pixel button xám 111: pha đỏ multiplier
  (2.01,1.06,1.04), pha teal (0.41,0.98,0.99), F3 cyan R≈0 ⇒ chỉ R sai.
  `tintstruct#` prog105: CM offset 0 duy nhất; `ringbind#`=0 tới biên frame.
  Giả thuyết: GPU đọc CM lệch −4B (R=float trước trong ring). Diag v3:
  `tintprev#` (gl_apple_draw.cpp:3739) + `ringbindlate#` giữ record 3 frame
  (Context.cpp:378/394). 5 test Metal PASS, Null lib OK. IPA
  `Witch-0.0.6-ios-tglmt-fix4.ipa` (dylib `e034352b…`). **Còn nợ `A11_DEVICE`**:
  cài fix4 gửi log, đọc tintprev prog105 + ringbindlate#. Riêng: squid 1.21.11
  méo (IMG_3772/3777) mở sau.
- [~] **Tint 1.20.1 còn sau fix2 (staged đúng vẫn tint) — diag ringbind/tintstruct, chờ log A11**
  (session 2026-12-14 (13)): fix2 đã chạy trên máy; `tintstage#` prog 41/26/23
  toàn (1,1,1,1) nhưng màn hình vẫn nhân màu ⇒ hỏng sau staging hoặc ở prog105
  (budget cũ chưa phủ). Thêm: dedupe tintstage theo prog + dump struct FS
  (`tintstruct#`, gl_apple_draw.cpp:3644) + ring-bind verify đầu NextFrame
  (`ringbind#`, Context.cpp:334/350/882). Metal tests PASS; Null 142P+4S+93NotRun
  (thiếu apple binary đã xoá lấy chỗ; 0 fail). IPA `Witch-0.0.6-ios-tglmt-fix3.ipa`
  (dylib `9a914c70…`). **Còn nợ `A11_DEVICE`**: cài fix3, gửi log — đọc tintstruct
  prog105 / tintstage prog105 / ringbind#. Nước 1.21.11 vẫn tối-sọc + chớp (chưa ubodump terrain).
- [~] **Tint 1.20.1 còn sau phiên 11 — thêm fix ring-lifetime + diag tintstage, chờ log A11 mới**
  (session 2026-12-14 (12)): log máy thật xác nhận dylib phiên 11 đã chạy
  (`__TEXT filesize` 7585792 khớp artifact) nhưng 1.20.1 vẫn nhân màu toàn khung
  (đỏ ↔ xanh-teal theo thời điểm, F3 cyan), trong khi 1.21.11 đúng màu.
  `tintdraw` CPU-side toàn (1,1,1,*). Subagent loại trừ layout/vertex-color/
  NextFrame-frequency; tìm thấy + chứng minh bằng pixel test lỗ hổng còn sót:
  gen-hit/memcmp-hit/index/UBO-memo bind lại region ring cũ không đóng dấu ⇒
  reset cursor ghi đè CB chưa đọc xong (`test_ring_rebind_apple` FAIL→PASS,
  tắt tạm rào cũng FAIL lại). Fix: `pendingRingRefs` + restamp-at-commit +
  rào tuyệt đối ở NextFrame (`Context.cpp:334,361,870`). Thêm diag
  `tintstage#`/`tintgenhit#` (`gl_apple_draw.cpp:3607,3493`) để lần chạy A11
  kế phân biệt hỏng-trước/sau-staging. Null ctest 239 = 145P+94S+0F.
  IPA mới `Witch-0.0.6-ios-tglmt-fix2.ipa` (dylib sha256 `ba8b23eb…`).
  **Còn nợ `A11_DEVICE`**: cài fix2 → gửi log (đọc tintstage/tintgenhit);
  nước 1.21.11 vẫn chớp (ubodump Fog/Globals terrain vẫn 0 dòng — gate chưa bắt prog shaderpack).
- [~] **Atlas mất sprite từng nhóm + ám màu — 8 fix đã chứng minh bằng pixel test, chờ chốt A11**
  (session 2026-12-13 (11), 3 subagent read-only + test FAIL→PASS):
  (1) encoder reuse không xét color level/layer/view (`gl_apple_draw.cpp`
  attachmentsMatch) — `test_atlas_animate_mip_apple`;
  (2) deferred clear áp sai FBO + màu không snapshot
  (`gl_apple_draw.cpp` deferApplies, `gl_framebuffer.cpp:1169`) +
  (3) ring guard lệch 1 CB (`Context.cpp` NextFrame `<=`→`<`, hết viện dẫn
  FIF≤8) — `test_ring_guard_apple`;
  (4) TexImage2D realloc không xoá levelViews (`gl_texture.cpp:1012`);
  (5) P1 repack đếm phủ thô (chồng lấn+hở ⇒ zero-fill) → union bitmap
  (`gl_texture.cpp:265`) — `test_atlas_cpu_repack_apple`;
  (6) glClear bỏ qua colorMask (`gl_apple_draw.cpp:703` clrmask#, mask!=0xF
  bỏ clear màu — mask từng phần là sai lệch bảo thủ đã ghi nhận);
  (7) PipelineKey thiếu depthFmt (`Context.h:1128`) — `test_pipeline_key_depthfmt`;
  (8) bppOf xét type như Bpp() (chưa có pixel test) + present opaque/writeMask
  tường minh. Kiểm chứng: 5 test mới FAIL→PASS; 17 test liên quan + device_suite
  78/78 PASS (OTHER_GPU); Null ctest 238 = 145P+93S+0F. Dylib iOS mới ở
  `build-iphoneos/` (arm64 minos 16.0). **Còn nợ `A11_DEVICE`**: user chạy máy thật
  (nước/kelp 1.20.1+1.21.11, menu/F3) rồi gửi log. Chưa sửa: B6 stamp dùng chung
  render/compute; deferred depth chưa snapshot; ubodump chunkVis/useRgss vẫn vắng.
- [~] **Nước đen/chớp + menu ám màu — đối chiếu source MC thật, còn tint 1.20.1 chưa chốt**
  (session 2026-12-13 (10)): commit `7445fcf` theo yêu cầu. Bug spec binding
  (classic VertexAttribPointer phải đặt binding=i) đã sửa + test khoá
  (`test_legacy150_tint_apple` FAIL→PASS, `gl_vertex.cpp` + `gl_ext_dsa_state.cpp`).
  Source thật: `/Volumes/project/mcsrc-out` = MC 26.1.2 full decompile; jar
  1.20.1 + mojmap tải về thư mục tạm, CFR decompile đối chiếu. Subagent:
  (a) MC 1.20.1 setup = classic interleaved + BindAttribLocation theo format;
  test với shader thật (`test_legacy150_mcsetup_apple`) PASS Mac ⇒ B1 không
  phủ đường này, tint A11 còn trống ở QUADS/EBO-sequential/blend/A11 — đang
  mở rộng test; (b) prog124 fog-zero = GUI text FogMode.NONE theo thiết kế
  (emptyBuffer), nước = TRANSLUCENT_TERRAIN prog114/147/220/276/284 fog sane
  xoay vòng đúng ring — giả thuyết fog-zero cho nước bị bác bỏ.
  Đã sửa thêm: flush-sync staged trong uploadBlock + ubodump src1/mapped.
  `ctest` 232 (144P+88S+0F); dylib 09:04. Còn nợ `A11_DEVICE`: nước elip,
  tint 1.20.1, panorama 1.21.11 — cần log máy thật với dylib mới.
- [x] **Shader BSL mới + present aspect + compute stamps + tối ưu đợt 2/3**
  (session 2026-12-13 (8), làm bằng subagent theo đợt disrupt file):
  adapter rename `bias/level/gradient*` (kèm sửa get_name mangle `bias(f1;`)
  + rename local shadow uniform ở tầng IR + fix bool-array; test
  `test_spirv_bias_shadow` PASS. Present letterbox aspect-fit (log xác nhận
  drawable dọc/target ngang). Compute stamps + `pendingComputeUsedBuffers`
  + guard 3 điểm ghi thẳng; test `test_compute_stamp_apple` PASS. Pipeline
  gen combine + ext writers bump + expanded `baseOff` key. Perf: clamp env
  fif tối thiểu 16 (launcher ép 4), cùng-CB batching encoders (observer
  restamp tại batch-commit), index/UBO ring memo theo frameSeq, diag probe
  split. `ctest` 231 (144P+87S+0F); Metal suites PASS. Chưa commit; nợ nhãn
  `A11_DEVICE` — cần log máy thật để chốt (`cbC`/f, `thrMs`, hết nhấp nháy?).
- [ ] **Tối ưu đợt 2 phần còn lại:** sampler param-gen fast-path + resolved
  arrays theo program; UBO `StageBlockSlot` bake binding ở link; per-resource
  staging flush thay `FlushAll*` (rủi ro correctness đã ghi trong code);
  gộp present double-copy. Đo lại bằng counters A11 đợt này trước khi làm.
- [x] **Flicker đợt 2 + menu ám xanh + tối ưu đợt 1** (session 2026-12-13 (7)):
  restamp pool/texture bằng gen CB thật tại `FlushPendingEncoder` (+
  `NoteBufferUsed` cho SSBO/atomic, xoay slot khi encoder đang mở dùng
  buffer); texture guard theo CB-gen + chờ có mục tiêu (thay waitGen mù);
  gắn sRGB colorspace cho drawable ở bridge present (menu hết ám xanh);
  throttle ngân sách 4→32 CB + pool 4→8; uniform gen-skip; index prescan
  bỏ qua khi cache-hit; pipeline-key hash + swap-to-front; diag oracle
  gate. Test `test_pool_stamp_texture_guard_apple` (+ca A2) PASS;
  `test_perf_draw_apple` 37,5→23–27µs/draw (Mac); `ctest` 229 (143P+86S).
  Phần sửa phiên 7 **chưa commit** (theo yêu cầu: chỉ commit khi user nói).
  Còn nợ nhãn `A11_DEVICE` — cần log máy thật mới (`thrMs`, hết chớp?).
- [ ] **Tối ưu đợt 2 (xếp theo subagent phiên 7, chờ counters A11):**
  xoay encoder cùng-CB thay commit-per-encoder + deferred clear per-FBO;
  sampler param-gen fast-path; UBO cache theo (contentGen,mapGen);
  gộp present double-copy. Thêm counters lý do flush encoder trước khi làm.
- [x] **Docs glslang/SPIRV-Cross + tích hợp chuẩn + flicker còn lại** (session
  2026-12-12 (5)): `docs/GLSLANG_SPIRV_INTEGRATION.md` đối chiếu docs chính
  thức; sửa `setEnvInput` dialect=100, `texture_1D_as_2D=true`,
  `fixup_clipspace` thay text-patch clip-z, `RewriteLocn` dạng gộp
  (`src/gl/glsl_to_msl_spirv.cpp`). Test `test_spirv_adapter_docs_fixes` PASS.
  Flicker: `StampBufferPoolGen` cho index/SSBO/atomic/tess binds +
  `WaitTextureInflightRead` cho mọi đường ghi texture tức thì level>0
  (`src/gl/gl_apple_draw.cpp`, `src/gl/gl_texture.cpp`). Test
  `test_pool_stamp_texture_guard_apple` PASS (`OTHER_GPU`). `ctest` build-work
  229 (143P+86S+0F). Còn nợ nhãn `A11_DEVICE` (build lại `make lib-ios`).
- [x] **Regression tess raw có từ trước — ĐÃ FIX (phiên 6, 2026-12-13):**
  `test_tess_vs_capture_apple`: varSeq đổi sang subsequence + chèn field
  inactive (`tcBias`) vào struct `TGLMT_TEIn`/`main0_patchIn` đúng layout TCS
  (`AlignTessInStruct` trong `src/gl/gl_program.cpp`); `test_tess_raw_input_apple`:
  test dùng z=0.0 dựa vào leak clip-convert vào capture — capture đọc z
  nguyên bản đúng spec, test nay đặt z=0.5; kèm fix tìm thêm text-patch (a)
  factor (`test_tess_tri_cp_apple`): bỏ điều kiện đòi ≥1 hit `[0]`. Toàn bộ
  suite tess Metal PASS (`OTHER_GPU`); `ctest` build-work 229 (143P+86S+0F).
  Còn nợ nhãn `A11_DEVICE`.
- [x] **Build libtglmt iOS cho máy thật (phiên 6):** `build-iphoneos/libtglmt.dylib`
  (arm64, minos 16.0, 9,1MB, 0 symbol glslang/spirv_cross export) +
  `libtglmt.a` 15MB, build Release bằng cấu hình `make lib-ios` trong thư mục
  tạm (đĩa repo sắp đầy) rồi chép artifact về. Chờ user chạy trên A11 để gắn
  nhãn `A11_DEVICE` và đọc counters flicker mới.
- [x] **Flicker + BSL + hiệu năng + toàn vẹn test** (session 2026-12-11 (3)):
  rename keyword Metal ở tầng SPIR-V + const-ref→by-value
  (`src/gl/glsl_to_msl_spirv.cpp`, test `test_spirv_keyword_constref`);
  giãn stride không-bội-4 + negative-cache pipeline + pool usedGen đóng dấu
  tại draw (`gl_apple_draw.cpp`/`gl_buffer.cpp`, test
  `test_stride4_pipeline_apple`); enable-cap core còn thiếu + DrawBuffers
  GL_BACK n=1 + alias-guard core-fallback; AttachToFBO flush có điều kiện +
  counters `pipeMs/uniMs/uboMs/sampMs/idxMs/thrMs` trong dòng `ir`.
  Test toàn vẹn: P1 hằng-sai test+impl, P2 failure-as-skip (9 site), P3
  ngưỡng corpus/coverage + tool-missing→SKIP. `ctest` 225 (141P+84S).
  Còn nợ nhãn `A11_DEVICE` (build lại dylib + đo lại trên máy thật).
- [x] **Tail-rewrite uniform của adapter SPIR-V** (BSL `viewWidth` /
  MakeUp `nightMixer` undeclared, bản build sau phiên 3): tính lại cửa sổ
  thân entry cho từng member (`src/gl/glsl_to_msl_spirv.cpp`). Test:
  `test_spirv_uniform_tail_rewrite` PASS; `ctest` 227 (142 passed + 85 skipped).
  Chưa có trên dylib của user — cần build lại lần nữa rồi đo A11.
- [x] **Ám xanh panorama menu:** kiểm chứng asset vanilla 1.21.11 là cảnh
  đêm nướng sẵn + test `test_cube_orientation_apple` 30/30 khớp GL
  Table 8.19 trên Metal → không thấy lỗi TGLMT. (Đối chiếu pixel với
  desktop cùng góc spin nếu user còn nghi ngờ.)
- [ ] **Đợt tối ưu 2 sau khi có số đo trên A11:** uniform-generation skip
  dựng staging mỗi draw; dirty-check vertex/texture/sampler bind trong
  encoder; cache prescan index cho đường baseVertex. Điều kiện: đọc
  `nsUniform/nsSamp/nsIdx/thrMs` từ log mới trước khi chạm.
- [ ] **Backlog toàn vẹn test còn lại (subagent D, phiên 3):** mustContain
  cho các nhóm built-in trong coverage GLSL (G2); oracle pixel tuyệt đối
  cho tess-spacing (G3); biến thể macro lẫn ở corpus (G4); quét
  hex→symbolic + script CI đối chiếu `0x… /*NAME*/` ↔ gl.xml; ghi rõ
  "N passed (M chỉ chạy phần Null)" khi báo cáo.
- [ ] **Keyword phase 2:** struct-member/global tên keyword Metal + tham số
  mảng const-ref trong adapter SPIR-V (hiện chỉ local/param/hàm phụ).
- [x] **Inactive FS input ở đường SPIR-V** (crash khởi động MC 1.21.11,
  `text_background`/`texCoord0`): adapter lọc `stage_inputs`/`stage_outputs`
  theo active-interface-variables như các resource khác
  (`src/gl/glsl_to_msl_spirv.cpp`). Test:
  `test_regression_inactive_fs_input` PASS (kèm negative control);
  `ctest` 223/223 (140 passed + 83 skipped). Còn nợ: nhãn `A11_DEVICE`
  (build lại dylib + chạy trên iPhone 8 Plus) — xem PROGRESS 2026-12-10 (phiên 2).
- [ ] **Bool/half layout** trong plain-uniform reflection: chứng minh bằng ca
  Metal-compile + pixel trước khi đổi kích thước.
- [ ] **Adjacency grouping** khi không có GS (hiện map về topology gốc, mất
  grouping) + **samplerBuffer fallback** đúng loại (cần bridge API).
- [ ] **Lọc `glGetStringi` theo version** của extension (cần dữ liệu
  min-version trong inventory; hiện giữ nguyên danh sách).
- [ ] **Caps exotic** trong validation `glEnable*` chưa phủ 100% — mở rộng
  khi có app thật dùng.
- [ ] **TES input arraySize reflection** (CP-array unsized) còn số giả 32.

---

## T0 — Nền tảng (exit gate: tạo được context cho mọi version/profile; inventory tự động; harness chạy được)

- [x] **T0.1** Inventory tự động (version × profile) từ `gl.xml`
  → `tools/gen_version_inventory.py`, `data/version_inventory.json`
  → self-check 657 / 42 / 1048 PASS.
- [x] **T0.2** Bảng version-gate runtime (1048 entry, mask 38 bit)
  → `tools/gen_version_gate.py`, `src/gl/gl_version_gate_gen.cpp`.
- [x] **T0.3** Context versioned + profile + flags (public C ABI)
  → `include/tglmt/gl_context_api.h`, `src/gl/gl_context_api.cpp`
  → test `test_context_version` PASS.
- [x] **T0.4** Version-gate mọi entry point ở lớp C ABI
  → `src/gl/gl_c_exports.cpp` (sinh), `src/core/VersionGate.cpp`
  → test `test_context_version` PASS.
  → **Fix 2026-11-17**: Context tạo trực tiếp (Renderer/GLFWShim) không dựng
  mask ⇒ mọi lời gọi bị `GL_INVALID_OPERATION` (crash LWJGL/Minecraft).
  Constructor dựng mask mặc định (4.6 Core). Test
  `test_regression_default_context_gate` PASS (215/215 ctest).
- [x] **T0.5** Public C ABI header (`gl_c_api.h`) + `getProcAddress` đầy đủ,
  gate theo version/profile.
- [x] **T0.6** `glGetString(GL_VERSION)` / `GL_MAJOR_VERSION` / `GL_MINOR_VERSION` /
  `GL_CONTEXT_FLAGS` / `GL_CONTEXT_PROFILE_MASK` / `GL_SHADING_LANGUAGE_VERSION`
  theo context thật.
- [x] **T0.7** `tglmtGetProcAddress` phải trả `NULL` cho entry point của
  extension **chưa** advertise (hiện trả con trỏ cho mọi entry point trong bảng).
  *Vì sao:* app dựa vào kết quả để quyết định dùng extension; trả con trỏ cho
  extension không có là nói dối.
  *File:* `src/gl/gl_context_api.cpp`. *Test:* `test_context_version`.
- [x] **T0.8** `glGetIntegerv`/`glGetFloatv` gate **pname** theo version+profile cho
  **toàn bộ** pname fixed-function.
  → Bảng **sinh tự động** từ `docs/khronos/gl.xml` (nhóm `GetPName` + nhóm bổ
  sung): `tools/gen_compat_tables.py` → `src/gl/gl_compat_tables_gen.cpp`
  (189 pname compat-only). `src/gl/gl_get.cpp` (`CompatOnlyPname`) dùng bảng này.
  *Test:* `test_compat_profile_gates` PASS.
- [x] **T0.9** `glEnable`/`glDisable`/`glIsEnabled` phải **từ chối** enum
  fixed-function ở Core Profile.
  → Bảng **sinh tự động** từ registry (48 cap compat-only, có xử lý ALIAS
  `0x3000` = `GL_CLIP_PLANE0`/`GL_CLIP_DISTANCE0`): `tools/gen_compat_tables.py`
  → `src/gl/gl_compat_tables_gen.cpp`; gate tại `src/gl/gl_raster.cpp`
  (`RejectCompatOnlyCapInCore`).
  *Test:* `test_compat_profile_gates` PASS.
- [ ] **T0.10** Chia sẻ context (share group) + vòng đời resource khi hủy context
  (GL 4.6 spec §2.6.2). *Vì sao:* app dùng nhiều context share texture.
- [ ] **T0.11** `GL_EXTENSIONS`/`glGetStringi` phải phản ánh đúng extension khả
  dụng theo (version, profile).

---

## T1 — GL 1.0–2.1 + Compatibility (exit gate: chương trình legacy thực tế đạt
ngưỡng differential test)

- [x] **T1-S1** Matrix stack (26 entry point) — state + semantics + test.
  → `src/gl/gl_legacy_matrix.cpp`, test `test_legacy_matrix` PASS.
- [x] **T1-S2** Current vertex attributes + current texture coords theo unit +
  `glActiveTexture` đồng bộ đường legacy.
  → `src/gl/gl_legacy_vertex.cpp`, `src/gl/gl_texture.cpp`.
  *Test:* `test_legacy_immediate` PASS.
- [x] **T1-S3** Immediate mode: `glBegin`/`glEnd` + `glVertex*`/`glColor*`/
  `glNormal*`/`glTexCoord*`/`glMultiTexCoord*`/`glEdgeFlag*`/`glIndex*` +
  **ghép primitive**.
  *Đã xong:* 83 lệnh + ghép primitive cho 9 mode + **bảng lệnh bị cấm
  trong glBegin/glEnd** (spec GL 2.1 §2.6.3, `src/gl/gl_legacy_beginend.cpp`,
  guard trong 69 entry point) + `glEnd` **render ngay** (spec §2.6).
  *Còn lại:* `glArrayElement` (evaluator, thuộc T1-S12).
  *Test:* `test_legacy_immediate` + `test_legacy_begin_end` PASS.
- [x] **T1-S4** Đường draw legacy: MSL sinh cho fixed-function + nối vào
  `AppleDrawGL` mà **không** phá pipeline key.
  → `src/gl/gl_legacy_draw.cpp` (1223 dòng) + `include/tglmt/LegacyDraw.h`.
  Chương trình legacy = cặp `metal::ILibrary` nằm NGOÀI `Context::programs`;
  **không sửa `Context::PipelineKey`** (`vsLib`/`fsLib`/`programGen` đã đủ);
  shape baked vào MSL, giá trị đi qua uniform staging sẵn có.
  *Exit (ĐÃ ĐẠT):* vẽ được tam giác fixed-function qua đường draw chung.
  **CÒN LẠI:** đối chiếu **pixel** trên Metal thật (backend Null chỉ verify
  được state/trace/uniform ⇒ `PARTIALLY_IMPLEMENTED`).
  *Test:* `test_legacy_draw` PASS.
- [x] **T1-S5** Lighting & materials (18 lệnh: `glLight*`, `glLightModel*`,
  `glMaterial*`, `glColorMaterial`) + `glGetLight*`/`glGetMaterial*`.
  → `src/gl/gl_legacy_light.cpp`; state `LegacyLight`/`LegacyMaterial`/
  `LegacyLightModel`/`LegacyColorMaterial` trong `include/tglmt/LegacyState.h`.
  *Test:* `test_legacy_lighting` PASS.
- [x] **T1-S6** Fog (4 lệnh: `glFog*`) + `glFogCoord*`.
  → `src/gl/gl_legacy_fog.cpp`; state `LegacyFog`.
  *Test:* `test_legacy_fog` PASS.
- [x] **T1-S7** Texture environment & generation (15 lệnh).
  → `src/gl/gl_legacy_texenv.cpp`; state `LegacyTexEnv`/`LegacyTexGen`.
  *Test:* `test_legacy_texenv` PASS.
- [x] **T1-S8** Legacy rasterization: alpha test (`src/gl/gl_legacy_alpha.cpp`),
  clip plane, stipple, polygon mode, polygon offset, point size, color mask.
  → `src/gl/gl_legacy_raster.cpp` (clip plane, polygon/line stipple, point
  params) + `src/gl/gl_legacy_alpha.cpp`.
  *Test:* `test_legacy_raster` PASS (44 lệnh).
- [x] **T1-S9** Raster position / window position (48 lệnh).
  → `src/gl/gl_legacy_raster.cpp` (`glRasterPos*`, `glWindowPos*`).
  *Test:* `test_legacy_raster` PASS.
- [x] **T1-S10** Pixel ops: `glBitmap`, `glDrawPixels`, `glCopyPixels`,
  `glPixelTransfer*`, pixel maps, zoom.
  → `src/gl/gl_legacy_pixelops.cpp`. *Test:* `test_legacy_pixelops` PASS.
  *Còn lại:* `glPixelStore*` vẫn stub (xem T0.10).
- [x] **T1-S11** Display lists (8 lệnh) — command stream, `GL_COMPILE` /
  `GL_COMPILE_AND_EXECUTE`, nesting.
  → `src/gl/gl_legacy_displaylist.cpp` (+ `include/tglmt/LegacyDisplayList.h`
  cho recorder API). *Test:* `test_legacy_displaylist` PASS.
  *Ghi chú:* record được geometry + nhóm state (enable/disable, blend, depth,
  cull, front-face, polygon-offset, viewport, scissor, line/point width,
  matrix, shade-model, light, material, texenv, texgen).
- [x] **T1-S12** Evaluators (23 lệnh) — `glMap1*`, `glMap2*`, `glEvalCoord*`,
  `glEvalMesh*`, `glEvalPoint*`.
  → `src/gl/gl_legacy_evaluator.cpp`. *Test:* `test_legacy_evaluator` PASS.
  *Ghi chú:* đánh giá theo **Bernstein** (spec §5.1 eq. 5.1), `glGetMap*`
  theo signature thật `(map, value, data)` (ORDER/COEFF/DOMAIN).
- [x] **T1-S13** Selection & feedback (8 lệnh) — `glSelectBuffer`,
  `glRenderMode(GL_SELECT/GL_FEEDBACK)`, name stack, hit records.
  → `src/gl/gl_legacy_selection.cpp` (+ hook vào `src/gl/gl_legacy_draw.cpp`).
  *Test:* `test_legacy_selection` PASS.
- [x] **T1-S14** Accumulation buffer (2 lệnh) — **state only** (Metal không
  có accumulation buffer; KHÔNG giả vờ có).
  → `src/gl/gl_legacy_colorindex.cpp`. *Test:* `test_legacy_colorindex` PASS.
  *Còn lại:* buffer tích luỹ thật cần texture riêng (xem `docs/LEGACY_TO_METAL_MAPPING.md` §12).
- [x] **T1-S15** Client-side vertex arrays (13 lệnh) + client attribute state.
  → `src/gl/gl_legacy_clientarrays.cpp` + hook trong `src/gl/gl_draw.cpp`
  (`LegacyDrawClientArrays` → đọc client memory **hoặc** VBO theo offset).
  *Test:* `test_legacy_clientarrays` PASS.
  *Ghi chú:* quy tắc chuyển kiểu theo bảng "Integer Handling" của spec 4.2C
  p.60 (Vertex/TexCoord/Index: **cast thẳng**; Normal/Color: **normalize**).
- [x] **T1-S16** Attribute stack (4 lệnh) — `glPushAttrib`/`glPopAttrib`/
  `glPushClientAttrib`/`glPopClientAttrib`.
  → `src/gl/gl_legacy_attribstack.cpp`. *Test:* `test_legacy_attribstack` PASS.
- [ ] **T1-S17** GLU (tessellator, quadrics, `gluBuild2DMipmaps`, GLU matrix
  stack, `gluErrorString`, `gluLookAt`…) — A3 nói CÓ. Chưa có `glu*` nào.

---

## T1.9 — Hiệu năng dịch shader (đo được, tối ưu được)

- [x] **T1.9.1** Benchmark **riêng phần dịch GLSL→MSL** (không Metal) trên
  corpus 86 shader thật (79 Minecraft + 7 của repo), theo protocol
  `benchmarks/README.md`.
  → `benchmarks/compilation/bench_translate.cpp` (target `bench_translate`),
  `--dump <dir>` cho cổng đối chiếu byte-identical.
- [x] **T1.9.2** Tối ưu translator **không đổi 1 byte MSL**: tra cứu tên O(1),
  `string_view` thay `std::string` tạm, copy theo lô thay push_back từng ký tự,
  guard "token kích hoạt không có ⇒ pass không thể đổi gì".
  → `src/gl/glsl_to_msl.cpp`. *Kết quả:* **−15,8 %** (736,6 → 620,3 µs/shader).
  *Cổng:* corpus 86/86 **byte-identical** + `ctest` 207/207 PASS.
  *Tài liệu:* `docs/SHADER_TRANSLATION_PERFORMANCE.md`,
  `reports/SHADER_TRANSLATION_BENCHMARK.md`.
- [x] **T1.9.3** GLSL đầy đủ (110→460): `attribute`/`varying`, built-in
  variable + function theo spec 4.60, legacy 1.20 built-ins.
  → kiến trúc **builtin pass tự đăng ký** (`include/tglmt/GLSLBuiltins.h`,
  `src/gl/glsl_builtins_{registry,fn_math,fn_texture,modern_io,legacy,lang,final}.cpp`,
  `include/tglmt/GLSLTextUtil.h`).
  *Coverage:* **324/324** feature GLSL (convert + Metal-compile), 4 N/A
  (3 GS + 1 giới hạn phần cứng `gl_ClipDistance[1]`).
  *Gate:* `tools/glsl_probe.cpp` + `tests/shaders/test_glsl_coverage.cpp`
  (CTest) — còn test `test_glsl_coverage` PASS (324/324).
- [x] **T1.9.4** **D-013** — glslang + SPIRV-Cross thành đường shader chính
  (fallback `glsl_to_msl.cpp` qua `TGLMT_SPIRV_SHADER=0`).
  → `src/gl/glsl_to_msl_spirv.cpp`, `include/tglmt/GLSLToMSLSpirv.h`,
  `src/gl/gl_shader.cpp:98-101`.
  *Test:* `ctest` **216/216 PASS** với `TGLMT_APPLE_METAL=ON` (OTHER_GPU,
  Intel UHD 630/Metal 3); `test_device_suite_apple` 78/78; `test_copy_tex_image`,
  `test_attr_fill_apple`, `test_ssbo_graphics_apple`, `test_sodium_chunk` PASS;
  corpus `build-spirv/run_corpus.py` **79/79 OK**.
  *Ghi chú:* uniform hợp nhất buffer(16), block binding tổng hợp, attribute loc
  tạm 900+, clip-z conversion, iris_Entity shim.
- [x] **T1.9.6** **D-013b** — SPIR-V là đường DUY NHẤT cho VS/FS (bỏ fallback
  converter tự viết khỏi runtime).
  → `src/gl/gl_shader.cpp:92-141` (compile fail rõ khi adapter từ chối, không
  còn rơi `ConvertGLSLtoMSL`); adapter mở rộng không còn từ chối: image thuần
  (`glsl_to_msl_spirv.cpp:1506+`), atomic counters + atomicSlots, SSBO đi đường
  block chung, sampler1D (is1D approx), struct-bool uniform, MSL **2.2** cho
  textureQueryLod→calculate_unclamped_lod.
  *Test:* test_shader_corpus 7/7; test_glsl_coverage 324/324; 8 test
  glsl_builtin/legacy PASS; test_regression_shader_semantics PASS (R4);
  corpus Minecraft **79/79 OK** (probe + xcrun metal).
  *Còn lại:* TCS/TES/GS/compute vẫn dùng converter cũ (gl_program.cpp:777,
  :564, :1006, :1723); mở rộng SPIR-V cho các stage này = bước tiếp.
- [ ] **T1.9.5** Xác minh D-013/D-013b trên **A11/iOS thật** với shaderpack Iris thật
  (macro lồng, struct varying, overload, `#if`): thu log `TGLMT_SPIRV_DEBUG=1`
  + ảnh, đối chiếu converter cũ; log rõ shader nào fallback và vì sao.
  *Vì sao:* mọi test hiện tại là `OTHER_GPU`/corpus compile, **chưa** chứng minh
  pipeline shader thật trên A11.

---

## T2 — GL 3.0–3.3 (Core + Compat)

- [x] **T2.1** GLSL cũ (`attribute`/`varying` của ≤1.20) trong
  `glsl_to_msl.cpp` — map sang `in`/`out` + `[[attribute(N)]]`/`[[user(locnN)]]`.
  Gate đúng theo profile: ≤1.20 OK, 1.30/1.40 OK (deprecated), ≥1.50 **chỉ**
  profile `compatibility`.
  *Test:* `tests/shaders/test_glsl_legacy_syntax.cpp` PASS.
  *Còn lại:* `gl_FrontColor`/`gl_BackColor`/`gl_FogFragCoord`/`gl_ClipVertex`,
  built-in uniform (`gl_ModelViewMatrix`…) chưa hỗ trợ.
- [x] **T2.2** Geometry shader **emulation** (A6: bắt buộc, không `HARDWARE_LIMITED`).
  → GS dịch thành **MSL compute kernel** + draw buffer mở rộng:
  `include/tglmt/GeometryEmulation.h`, `src/gl/gl_geometry_emulation.cpp`,
  link path `src/gl/gl_program.cpp`, draw path `src/gl/gl_apple_draw.cpp`.
  *Test:* `test_geometry_emulation` PASS (có **ca pixel thật**).
  *Thiết kế:* `docs/GEOMETRY_SHADER_EMULATION.md`.
  *Còn lại:* `gl_Layer`/layered rendering, XFB + GS, `invocations > 1`,
  input adjacency (đều **fail rõ tại link**, không link-OK-rồi-vẽ-câm).
- [ ] **T2.3** Core/Compat behaviour difference còn sót (state, defaults,
  `glGetString` theo profile).

---

## T3 — GL 4.0–4.6

- [ ] **T3.1** GLSL 4.00 → 4.60 (chi tiết khác 4.60).
- [ ] **T3.2** Tessellation (TCS/TES ↔ compute + post-tessellation vertex) — đã có
  một đường tess cơ bản, cần kiểm chứng theo spec.
- [ ] **T3.3** Geometry shader emulation (nếu chưa xong ở T2).
- [ ] **T3.4** SPIR-V ingestion (`GL_ARB_gl_spirv`) — A1 cho phép, nhưng KHÔNG
  đưa SPIR-V vào đường chạy của GLSL→MSL (§6.3).
- [ ] **T3.5** Program pipeline objects + separate shader objects — đã có một
  phần, cần kiểm chứng đầy đủ.

---

## T4 — Extensions

- [ ] **T4.1** Kiểm kê extension riêng (đã có `docs/EXTENSION_MATRIX.md` +
  `docs/ext_matrix.json`) — chỉ công bố extension khi implementation thực sự
  đạt spec của extension đó.

---

## Hạ tầng / công cụ (làm song song được)

- [ ] **I.1** `docs/TESTING_STRATEGY.md`: định nghĩa metric so ảnh (max channel
  diff, % pixel lệch, SSIM) + ngưỡng theo nhóm **trước khi** chạy.
- [ ] **I.2** Bộ test hình ảnh (reference images) cho fixed-function, legacy
  compat, modern, offscreen, MSAA, texture/framebuffer ops.
- [ ] **I.3** Harness chạy test trên **thiết bị A11** + xuất log (đã có
  `apps/`, cần chạy lại cho 2 test mới).
- [ ] **I.4** Benchmark harness có baseline/warm-cache/cold-cache/median/p95
  (§10.4) cho cả legacy lẫn modern.
- [ ] **I.5** `xcodebuild -create-xcframework` + kiểm tra `lipo -info`,
  `otool -L`, `nm -gU` (A4).
- [ ] **I.6** Đo để chốt A7 (metal-cpp) và A8 (runtime vs precompile shader).
- [ ] **I.7** Symbol export policy: `OpenGLES.framework` của iOS có symbol `gl*`
  trùng tên ⇒ phải có export list rõ ràng + test app link đồng thời cả hai.

---

## Việc cần làm ngay (chặn các mục trên)

- [ ] **B.3** Đối chiếu **pixel** của đường draw fixed-function trên Metal thật
  (A11). Hiện mới verify được state/uniform/trace trên backend Null ⇒ trạng thái
  đường draw là `PARTIALLY_IMPLEMENTED`, **không** được ghi là hoàn chỉnh.
  *Cần:* chạy `apps/aquarium` (hoặc test tương tự) trên iPhone 8/X, chụp
  framebuffer, so với ảnh reference; gắn nhãn `A11_DEVICE`.
- [ ] **B.4** `GL_FOG_COORD` per-vertex + verify `GL_FLAT` bằng pixel.
  `GL_FOG_COORD_SRC == GL_FOG_COORD` hiện chỉ truyền uniform `currentCoord`
  (không theo từng đỉnh) ⇒ sai spec cho client-attribute fog coord.
- [x] **B.5** `tglmtGetProcAddress` phải trả `NULL` cho entry point của
  extension **chưa** advertise (T0.7) — hiện vẫn trả con trỏ cho mọi entry
  point trong bảng ⇒ app tưởng extension có sẵn.
- [ ] **B.6** Kiểm tra lại enum của `gen_gl_headers.py` — session 2026-11-12 đã
  phát hiện 8 enum sai trong code legacy vì viết tay thay vì dùng header sinh
  tự động; nay code legacy đã dùng header ⇒ **không còn số viết tay**. Vẫn
  nên kiểm tra định kỳ bằng script đối chiếu `gl.xml` ↔ header.
