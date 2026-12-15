# glslang (third_party) đòi CMake >= 3.22.1 — third_party/glslang/CMakeLists.txt:33.
cmake_minimum_required(VERSION 3.22.1)
project(TGLMT VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TGLMT_APPLE_METAL "Biên dịch AppleMetalBridge.mm (chỉ macOS/iOS)" OFF)
option(TGLMT_BUILD_TESTS "Build tests" ON)
option(TGLMT_BUILD_SHARED "Build tglmt.dylib shared cho launcher render" ON)
option(TGLMT_FORCE_DIAG "Chẩn đoán luôn-on (máy thật; TGLMT_DIAG=1 không set được từ launcher)" OFF)
option(TGLMT_GLSLANG_SPIRV_CROSS "Dùng glslang + SPIRV-Cross để dịch GLSL → MSL (D-013)" ON)
if(TGLMT_FORCE_DIAG)
  add_compile_definitions(TGLMT_FORCE_DIAG=1)
endif()

include_directories(include)

# Linker nhanh: lld (LLVM) link nhanh hơn ld64 ~40%. Có sẵn trên máy dev thì
# dùng, không có thì fallback ld64 (build vẫn đúng, chỉ chậm hơn).
find_program(TGLMT_LLD ld.lld)
if(TGLMT_LLD)
  set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fuse-ld=lld")
  set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -fuse-ld=lld")
endif()

# Số bản dựng TGLMT — nguồn duy nhất cho glGetString(GL_VERSION) (hiện trên F3
# qua GpuDevice.getVersion) và dòng diag [TGLMT] build=. Lấy từ git lúc
# configure; commit mới tự kích hoạt configure lại nhờ CONFIGURE_DEPENDS trên
# .git/logs/HEAD (mất git → "dev").
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS .git/logs/HEAD)
execute_process(COMMAND git rev-list --count HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE TGLMT_BUILD_NUM OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE TGLMT_BUILD_HASH OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
execute_process(COMMAND git status --porcelain --untracked-files=no
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE TGLMT_BUILD_DIRTY OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(TGLMT_BUILD_NUM MATCHES "^[0-9]+$" AND TGLMT_BUILD_HASH)
  set(TGLMT_BUILD_STRING "${TGLMT_BUILD_NUM}.${TGLMT_BUILD_HASH}")
  if(TGLMT_BUILD_DIRTY)
    string(APPEND TGLMT_BUILD_STRING "+dirty")
  endif()
else()
  set(TGLMT_BUILD_STRING "dev")
endif()
configure_file(cmake/tglmt_buildinfo.h.in ${CMAKE_BINARY_DIR}/generated/tglmt_buildinfo.h @ONLY)
include_directories(${CMAKE_BINARY_DIR}/generated)

file(GLOB TGLMT_CORE CONFIGURE_DEPENDS src/core/*.cpp)
file(GLOB TGLMT_GL CONFIGURE_DEPENDS src/gl/*.cpp)
list(FILTER TGLMT_GL EXCLUDE REGEX ".*AppleMetalBridge.*")
file(GLOB TGLMT_COMPILER CONFIGURE_DEPENDS src/compiler/*.cpp)
file(GLOB TGLMT_COMPILER_IR CONFIGURE_DEPENDS src/compiler/ir/*.cpp)
file(GLOB TGLMT_COMPILER_PASSES CONFIGURE_DEPENDS src/compiler/passes/*.cpp)
file(GLOB TGLMT_COMPILER_BACKEND CONFIGURE_DEPENDS src/compiler/backend/metal/*.cpp)
if(TGLMT_GLSLANG_SPIRV_CROSS)
  file(GLOB TGLMT_COMPILER_BACKEND_GLSLANG CONFIGURE_DEPENDS src/compiler/backend/glslang/*.cpp)
  list(APPEND TGLMT_COMPILER_BACKEND ${TGLMT_COMPILER_BACKEND_GLSLANG})
endif()

# glslang + SPIRV-Cross (D-013): đường dịch GLSL→SPIR-V→MSL thật nằm ở
# src/gl/glsl_to_msl_spirv.cpp (đi qua glob src/gl/*.cpp như mọi file src/gl
# khác). Lớp backend/IR tự viết ở src/compiler/backend/glslang
# đã bị xoá: 0 caller (chỉ có định nghĩa CreateGlslangCompiler, không ai gọi).
set(TGLMT_GLSLANG_LIBS "")
if(TGLMT_GLSLANG_SPIRV_CROSS)
  # FAIL-LOUD: thiếu submodule mà vẫn im lặng rơi về đường handmade là lỗi
  # nghiêm trọng (test/link chạy nhưng không dùng glslang thật). Muốn build
  # không-glslang thì tắt hẳn option: -DTGLMT_GLSLANG_SPIRV_CROSS=OFF.
  if(NOT EXISTS ${CMAKE_SOURCE_DIR}/third_party/glslang/CMakeLists.txt OR
     NOT EXISTS ${CMAKE_SOURCE_DIR}/third_party/SPIRV-Cross/CMakeLists.txt)
    message(FATAL_ERROR
      "TGLMT_GLSLANG_SPIRV_CROSS=ON nhưng third_party/glslang hoặc "
      "third_party/SPIRV-Cross không có (thiếu git submodule). Chạy: "
      "git clone --recurse-submodules <repo> (hoặc git submodule update "
      "--init --recursive), hoặc tắt option -DTGLMT_GLSLANG_SPIRV_CROSS=OFF.")
  endif()
  set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
  set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
  set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
  set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
  set(ENABLE_PCH OFF CACHE BOOL "" FORCE)
  set(BUILD_EXTERNAL OFF CACHE BOOL "" FORCE)
  add_subdirectory(third_party/glslang EXCLUDE_FROM_ALL)

  set(SPIRV_CROSS_CLI OFF CACHE BOOL "" FORCE)
  set(SPIRV_CROSS_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
  set(SPIRV_CROSS_ENABLE_CPP OFF CACHE BOOL "" FORCE)
  set(SPIRV_CROSS_SKIP_INSTALL ON CACHE BOOL "" FORCE)
  add_subdirectory(third_party/SPIRV-Cross EXCLUDE_FROM_ALL)

  list(APPEND TGLMT_GLSLANG_LIBS glslang glslang-default-resource-limits spirv-cross-msl)
  # spirv-cross-msl PRIVATE-link spirv-cross-glsl, spirv-cross-glsl PRIVATE-link
  # spirv-cross-core (third_party/SPIRV-Cross/CMakeLists.txt). CMake tự truyền
  # các dep PRIVATE của static lib khi link executable/shared, nhưng merge tĩnh
  # (§ dưới, libtool) cần liệt kê đủ — nên đưa cả hai vào danh sách đầy đủ.
  foreach(_sc spirv-cross-glsl spirv-cross-core)
    if(TARGET ${_sc})
      list(APPEND TGLMT_GLSLANG_LIBS ${_sc})
    endif()
  endforeach()
  # Ẩn symbol glslang/SPIRV-Cross khỏi dylib: nếu không, libtglmt.dylib xuất
  # hàng nghìn symbol toàn cục của chúng (kể cả yyparse/yylex). Chỉ áp cho các
  # target third_party; tglmt_shared/tglmt_objs GIỮ visibility mặc định vì cần
  # export C ABI gl*/tglmt* cho dlsym. Đã kiểm chứng: third_party không tự đặt
  # visibility khác (glslang chỉ đặt khi BUILD_SHARED_LIBS — xem hàm
  # glslang_only_export_explicit_symbols; SPIRV-Cross macro không đặt).
  foreach(_t IN LISTS TGLMT_GLSLANG_LIBS)
    if(TARGET ${_t})
      set_target_properties(${_t} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        C_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON)
    endif()
  endforeach()
  add_compile_definitions(TGLMT_GLSLANG_SPIRV_CROSS=1)
endif()

set(TGLMT_METAL src/metal/NullMetalBackend.cpp)
if(TGLMT_APPLE_METAL AND APPLE)
  enable_language(OBJCXX)
  list(APPEND TGLMT_METAL src/metal/AppleMetalBridge.mm)
  add_compile_definitions(TGLMT_APPLE_METAL=1)
  # ARC cho file ObjC++ cầu (quản lý id<MTL*> an toàn)
  set_source_files_properties(src/metal/AppleMetalBridge.mm PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
endif()

# Object library: nguồn cho CẢ static lẫn shared. Trước đây add_library cho
# từng target với cùng danh sách source → MỖI file .cpp biên dịch HAI LẦN
# (một cho tglmt static, một cho tglmt_shared) → build sạch tốn ~2× thời gian.
# Giờ biên dịch 1 lần, link ra 2 target.
add_library(tglmt_objs OBJECT ${TGLMT_CORE} ${TGLMT_GL} ${TGLMT_METAL} ${TGLMT_COMPILER} ${TGLMT_COMPILER_IR} ${TGLMT_COMPILER_PASSES} ${TGLMT_COMPILER_BACKEND})
target_include_directories(tglmt_objs PUBLIC include)
if(TGLMT_GLSLANG_SPIRV_CROSS)
  target_include_directories(tglmt_objs PUBLIC
    ${CMAKE_SOURCE_DIR}/third_party/glslang
    ${CMAKE_SOURCE_DIR}/third_party/SPIRV-Cross)
  target_link_libraries(tglmt_objs PUBLIC ${TGLMT_GLSLANG_LIBS})
endif()
set_target_properties(tglmt_objs PROPERTIES POSITION_INDEPENDENT_CODE ON)

# glsl_to_msl.cpp biên dịch -O3 mất ~29s (file này có MỘT hàm ConvertGLSLtoMSL
# ~4200 dòng → LLVM CodeGen + optimizer superlinear theo kích thước hàm).
# Converter CHỈ chạy lúc compile/link shader (không phải mỗi frame) nên hạ
# optim xuống -O1 không tốn runtime: đo thực tế 0.71ms/convert (-O3) vs
# 0.74ms (-O1) trên shader nặng nhất → +4% ở thời điểm load, đổi lại build
# nhanh hơn ~6s.
set_source_files_properties(src/gl/glsl_to_msl.cpp PROPERTIES COMPILE_OPTIONS "-O1")
# TU này include header của spirv-cross/glslang: template/inline của chúng emit
# symbol với visibility mặc định của TU → rò vào .dylib dù target third_party đã
# hidden. Hidden cho riêng TU này (symbol C++ nội bộ vẫn link tĩnh bình thường,
# chỉ không export khỏi .dylib).
set_source_files_properties(src/gl/glsl_to_msl_spirv.cpp PROPERTIES COMPILE_OPTIONS "-fvisibility=hidden")

add_library(tglmt STATIC $<TARGET_OBJECTS:tglmt_objs>)
target_include_directories(tglmt PUBLIC include)
if(TGLMT_GLSLANG_SPIRV_CROSS)
  target_link_libraries(tglmt PUBLIC ${TGLMT_GLSLANG_LIBS})
endif()

if(APPLE AND TGLMT_APPLE_METAL)
  target_link_libraries(tglmt PUBLIC "-framework Metal" "-framework Foundation" "-framework QuartzCore" "-framework CoreGraphics")
endif()

# STATIC lib TỰ CHỨA (APPLE + glslang): archive tĩnh mặc định chỉ chứa object
# của tglmt_objs — consumer link file .a sẽ ăn undefined symbols của glslang/
# SPIRV-Cross. Merge mọi archive trong TGLMT_GLSLANG_LIBS vào libtglmt.a bằng
# libtool rồi thay file gốc, để file .a dùng độc lập được.
if(APPLE AND TGLMT_GLSLANG_SPIRV_CROSS AND TGLMT_GLSLANG_LIBS)
  set(_tglmt_merge_libs "")
  foreach(_l IN LISTS TGLMT_GLSLANG_LIBS)
    list(APPEND _tglmt_merge_libs "$<TARGET_FILE:${_l}>")
  endforeach()
  add_custom_command(TARGET tglmt POST_BUILD
    COMMAND libtool -static -o "$<TARGET_FILE:tglmt>.merged"
            "$<TARGET_FILE:tglmt>" ${_tglmt_merge_libs}
    COMMAND ${CMAKE_COMMAND} -E rename "$<TARGET_FILE:tglmt>.merged" "$<TARGET_FILE:tglmt>"
    COMMENT "Merge glslang/SPIRV-Cross vào libtglmt.a tĩnh (libtool)")
endif()

# Shared dylib cho launcher (dlopen/dlsym lwjgl): cùng sources với static.
# Output: libtglmt.dylib (macOS) / libtglmt.dylib arm64 (iOS device).
if(TGLMT_BUILD_SHARED)
  add_library(tglmt_shared SHARED $<TARGET_OBJECTS:tglmt_objs>)
  target_include_directories(tglmt_shared PUBLIC include)
  if(TGLMT_GLSLANG_SPIRV_CROSS)
    target_link_libraries(tglmt_shared PRIVATE ${TGLMT_GLSLANG_LIBS})
  endif()
  set_target_properties(tglmt_shared PROPERTIES
    OUTPUT_NAME tglmt
    VERSION ${PROJECT_VERSION}
    SOVERSION 0
    CXX_VISIBILITY_PRESET default
    VISIBILITY_INLINES_HIDDEN OFF
    BUILD_WITH_INSTALL_RPATH TRUE
  )
  if(APPLE AND TGLMT_APPLE_METAL)
    target_link_libraries(tglmt_shared PUBLIC "-framework Metal" "-framework Foundation" "-framework QuartzCore" "-framework CoreGraphics")
  endif()
endif()

if(TGLMT_BUILD_TESTS)
  enable_testing()
  file(GLOB TGLMT_TESTS CONFIGURE_DEPENDS
       tests/unit/*.cpp tests/integration/*.cpp tests/regression/*.cpp
       tests/api/*.cpp tests/conformance/*.cpp tests/shaders/*.cpp)
  # PCH DÙNG CHUNG cho mọi test: đa số test đều include "tglmt/gl46.h" +
  # "tglmt/Context.h" (Context.h kéo theo MetalInterface.h + GLSLConverter.h).
  # Không có PCH thì mỗi test parse lại ~4k dòng header → ~1.2s/test.
  # Một PCH cho TẤT CẢ test (REUSE_FROM) — không phải PCH riêng cho từng
  # target: mỗi bản PCH (~30MB) nhân theo số test sẽ đầy đĩa.
  add_library(tglmt_test_pch OBJECT EXCLUDE_FROM_ALL tests/pch_stub.cpp)
  target_precompile_headers(tglmt_test_pch PRIVATE
    <tglmt/gl46.h> <tglmt/Context.h>)
  # Link test với OBJECT library `tglmt_objs` (không phải archive tĩnh
  # `tglmt`) — lld sẽ LOẠI các object chỉ chứa static-init registration của
  # các built-in pass (src/gl/glsl_builtins_*.cpp) vì không có symbol nào được
  # tham chiếu ⇒ mọi pass là NO-OP trong binary test ⇒ test sai (đỏ oan / xanh
  # giả). `tglmt_objs` là OBJECT library nên mọi object đều được đưa vào link.
  foreach(T ${TGLMT_TESTS})
    get_filename_component(NAME ${T} NAME_WE)
    add_executable(${NAME} ${T})
    target_link_libraries(${NAME} PRIVATE tglmt_objs)
    if(APPLE AND TGLMT_APPLE_METAL)
      target_link_libraries(${NAME} PRIVATE "-framework Metal" "-framework Foundation" "-framework QuartzCore" "-framework CoreGraphics")
    endif()
    target_precompile_headers(${NAME} REUSE_FROM tglmt_test_pch)
    target_include_directories(${NAME} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    target_compile_definitions(${NAME} PRIVATE
      TGLMT_CORPUS_DIR="${CMAKE_SOURCE_DIR}/tests/corpus/mc-26.1.2-shaders"
      TGLMT_ROOT="${CMAKE_SOURCE_DIR}")
    # WORKING_DIRECTORY = source dir: 10 test dùng đường dẫn tương đối tới
    # fixture (shaders/*.metal, apps/aquarium/shaders/...) nên khi chạy từ
    # build dir chúng tự SKIP (exit 77, xem SKIP_RETURN_CODE ở trên) ⇒ mất
    # ngay các test pixel mạnh nhất của repo (blend, msaa, raster, rop,
    # spirv chain, tess...).
    add_test(NAME ${NAME} COMMAND ${NAME} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    # SKIP ≠ PASS: test tự exit 77 khi thiếu điều kiện chạy (device/corpus/tool)
    # ⇒ CTest báo Skipped thay vì Passed giả.
    set_tests_properties(${NAME} PROPERTIES SKIP_RETURN_CODE 77)
  endforeach()

  if(TARGET test_mc_corpus)
    set_tests_properties(test_mc_corpus PROPERTIES
      ENVIRONMENT "TGLMT_NEW_COMPILER_SHADOW=1")
  endif()

  # Diagnostic runtime probe for known static gaps (not a CTest gate).
  add_executable(truth_probe tests/truth/probe_gaps.cpp)
  target_link_libraries(truth_probe PRIVATE tglmt)

  # --- Benchmarks -------------------------------------------------------
  # Đo thời gian biên dịch shader + hiệu năng runtime. KHÔNG phải CTest gate
  # (số đo phụ thuộc máy) — chạy tay và lưu JSON vào benchmarks/<phase>/.
  file(GLOB TGLMT_BENCH CONFIGURE_DEPENDS
       benchmarks/compilation/*.cpp benchmarks/compilation/*.mm
       benchmarks/runtime/*.cpp)
  foreach(B ${TGLMT_BENCH})
    get_filename_component(BN ${B} NAME_WE)
    add_executable(${BN} ${B})
    target_link_libraries(${BN} PRIVATE tglmt)
    target_include_directories(${BN} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    if(B MATCHES "\\.mm$")
      # bench_upload.mm đo API Metal thô (đường shared storage = iOS/A11).
      enable_language(OBJCXX)
      set_source_files_properties(${B} PROPERTIES
        COMPILE_OPTIONS "-fobjc-arc" LANGUAGE OBJCXX)
      if(APPLE)
        target_link_libraries(${BN} PRIVATE "-framework Metal" "-framework Foundation")
      endif()
    endif()
  endforeach()
endif()
