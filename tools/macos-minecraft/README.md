# Chạy Minecraft Java trên macOS (Intel x86_64) qua TGLMT

Mục đích: chạy Minecraft Java thật (mặc định Fabric 1.20.1) trên Mac bằng
TGLMT dịch OpenGL→Metal, để debug trên máy này thay vì vòng iPhone.
Đã chạy được tới title screen + world (2026-12-14, Intel UHD 630):
menu đúng màu sau fix writeMask (xem PROGRESS phiên 16).

## Vì sao cần 2 lớp chặn

1. `DYLD_INSERT_LIBRARIES=libtglmt.dylib` **không đủ**: LWJGL lấy hàm GL qua
   `dlsym(handle của libGL)` tường minh — symbol của TGLMT không bao giờ được
   gọi (đã chứng minh bằng chương trình C nhỏ).
2. Lớp 1 — thay `libglfw.dylib` của LWJGL bằng `glfw_tglmt.mm` (nguồn trong
   thư mục này): tạo NSWindow + CAMetalLayer, context qua `TGLMT_*` C API
   (`include/tglmt/GLFWShim.h`), `glfwGetProcAddress` trả hàm TGLMT.
3. Lớp 2 — interposer dylib (`gen_interpose.py`): dyld `__interpose` mọi
   symbol `gl*` → trampoline → hàm thật trong libtglmt. `dlsym(handle libGL)`
   cũng bị interpose chặn (đã đo trực tiếp).

## Build

```bash
# 1) libtglmt.dylib macOS x86_64 (để build dir ở /tmp cho nhẹ đĩa /Volumes)
cmake -S . -B /tmp/build-mac-tglmt -DTGLMT_APPLE_METAL=ON \
      -DTGLMT_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build /tmp/build-mac-tglmt -j8 --target tglmt_shared

# 2) libglfw thay thế (link libtglmt qua @loader_path)
clang++ -arch x86_64 -std=c++17 -O2 -dynamiclib \
  -install_name @rpath/libglfw.3.dylib \
  -framework Cocoa -framework QuartzCore -framework Metal \
  -o natives-stage/libglfw.dylib tools/macos-minecraft/glfw_tglmt.mm \
  -L/tmp/build-mac-tglmt -ltglmt -Wl,-rpath,@loader_path
cp /tmp/build-mac-tglmt/libtglmt.0.1.0.dylib natives-stage/libtglmt.0.dylib
cp /tmp/build-mac-tglmt/libtglmt.0.1.0.dylib natives-stage/libtglmt.dylib
ln -sf libglfw.dylib natives-stage/libglfw.3.dylib
# natives còn lại (liblwjgl*, libjemalloc, libopenal) copy từ
# versions/<ver>/natives của Minecraft vào natives-stage (giữ nguyên,
# chỉ thay libglfw.dylib bằng bản trên).

# 3) interposer
python3 tools/macos-minecraft/gen_interpose.py natives-stage/libtglmt.dylib gen
clang -arch x86_64 -O2 -dynamiclib -undefined dynamic_lookup \
  -o natives-stage/libtglmt-interpose.dylib \
  gen/trampolines.s gen/interpose_gen.c gen/interpose_init.c
```

## Chạy

```bash
# cần JDK 17+ (1.20.1) / 21+ (mới hơn), assets đã tải ở
# ~/Library/Application Support/minecraft/assets (index theo phiên bản)
python3 tools/macos-minecraft/launch_mc.py 120 /tmp/run.log
# (script tự dựng classpath từ versions/Fabric 1.20.1.json, thêm
#  DYLD_INSERT_LIBRARIES=<stage>/libtglmt-interpose.dylib, TGLMT_DIAG=1)
```

Lưu ý:
- Chỉ chạy **một** instance; cửa sổ tạo ở (100,100)pt, kích thước theo
  `--width/--height`.
- Xoá sạch thư mục `mods/` của instance nếu mods của phiên bản khác lẫn vào
  (Fabric loader chặn cứng theo java/minecraft version).
- Nhãn môi trường: `OTHER_GPU` (Intel Mac) — không thay nhãn `A11_DEVICE`.
