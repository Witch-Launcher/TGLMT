#!/usr/bin/env python3
"""Sinh interposer dylib cho macOS: dyld __interpose mọi symbol gl* của
libtglmt thay cho libGL của Apple, để LWJGL (dlsym trên handle libGL)
lấy hàm TGLMT. Máy đã chứng minh: dlsym(handle) bị interpose chặn.

Cách dùng:
  python3 gen_interpose.py <libtglmt.dylib> <outdir>
Sinh: trampolines.s, interpose_gen.c, interpose_init.c trong <outdir>.
Build interposer:
  clang -arch x86_64 -O2 -dynamiclib -undefined dynamic_lookup \
    -o libtglmt-interpose.dylib trampolines.s interpose_gen.c interpose_init.c

Cơ chế: mỗi gl* có trampoline asm `jmp *slot` + 1 cặp interpose
{trampoline, weak-undef gl*} (weak để symbol TGLMT-only không làm dyld
abort). Constructor dlopen libtglmt (env TGLMT_DYLIB hoặc mặc định
/tmp/mc-run/natives-stage/libtglmt.dylib) rồi dlsym từng tên vào slot.
"""
import subprocess
import sys
import os


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    lib, outdir = sys.argv[1], sys.argv[2]
    os.makedirs(outdir, exist_ok=True)
    text = subprocess.check_output(["nm", "-gU", lib], text=True)
    syms = sorted({
        parts[2][1:]
        for line in text.splitlines()
        for parts in [line.split()]
        if len(parts) == 3 and parts[1] == "T" and parts[2].startswith("_gl")
    })
    print(f"symbols: {len(syms)}")

    with open(os.path.join(outdir, "trampolines.s"), "w") as f:
        f.write("// generated: trampoline per gl* symbol -> slot var\n")
        f.write(".section __DATA,__data\n")
        for s in syms:
            f.write(f".globl _tglmt_slot_{s}\n_tglmt_slot_{s}: .quad 0\n")
        f.write(".text\n")
        for s in syms:
            f.write(f".globl _tramp_{s}\n.p2align 4\n_tramp_{s}:\n  jmp *_tglmt_slot_{s}(%rip)\n")

    with open(os.path.join(outdir, "interpose_gen.c"), "w") as f:
        f.write("// generated: dyld interpose pairs {trampoline, weak-undef}\n")
        f.write("#include <stddef.h>\n")
        for s in syms:
            f.write(f"extern void tramp_{s}(void);\n__attribute__((weak)) extern void {s}(void);\n")
        f.write("struct interpose_seg { const void* replacement; const void* replacee; };\n")
        f.write('__attribute__((used, section("__DATA,__interpose"))) const struct interpose_seg tglmt_interposes[] = {\n')
        for s in syms:
            f.write(f"  {{ (const void*)tramp_{s}, (const void*){s} }},\n")
        f.write("};\n")

    with open(os.path.join(outdir, "interpose_init.c"), "w") as f:
        f.write("// generated: slot init via dlopen libtglmt\n")
        f.write("#include <dlfcn.h>\n#include <stdlib.h>\n#include <stdio.h>\n")
        f.write("static void tglmt_safe_stub(void) {}\n")
        for s in syms:
            f.write(f"extern void* tglmt_slot_{s};\n")
        f.write("struct SlotEnt { const char* name; void** slot; };\n")
        f.write("static const struct SlotEnt kSlots[] = {\n")
        for s in syms:
            f.write(f'  {{ "{s}", &tglmt_slot_{s} }},\n')
        f.write("};\n")
        f.write(r'''
__attribute__((constructor)) static void tglmt_interpose_init(void) {
    const size_t n = sizeof(kSlots) / sizeof(kSlots[0]);
    for (size_t i = 0; i < n; ++i) *kSlots[i].slot = (void*)tglmt_safe_stub;
    const char* path = getenv("TGLMT_DYLIB");
    if (!path) path = "/tmp/mc-run/natives-stage/libtglmt.dylib";
    void* h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    if (!h) { fprintf(stderr, "[tglmt-interpose] dlopen %s failed: %s\n", path, dlerror()); return; }
    size_t found = 0;
    for (size_t i = 0; i < n; ++i) {
        void* p = dlsym(h, kSlots[i].name);
        if (p) { *kSlots[i].slot = p; ++found; }
    }
    fprintf(stderr, "[tglmt-interpose] slots filled %zu/%zu from %s\n", found, n, path);
}
''')
    print("wrote trampolines.s, interpose_gen.c, interpose_init.c to", outdir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
