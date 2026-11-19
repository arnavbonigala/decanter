#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build gen
for f in *.c *.cpp; do python3 order_args.py "$f" > "gen/$f"; done
cp *.def gen/
cc=(x86_64-w64-mingw32-gcc -O2 -s -fno-builtin -ffreestanding -nostdlib -nostartfiles -e mainCRTStartup)
"${cc[@]}" -o build/u32.exe gen/u32.c -lkernel32 -luser32 -ladvapi32 -lcomctl32
"${cc[@]}" -o build/a32.exe gen/a32.c -lkernel32 -luser32 -lwinmm -lxinput -lxaudio2_9 -ldxgi -lole32 -ldxguid
"${cc[@]}" -o build/n32.exe gen/n32.c -lkernel32 -luser32 -lws2_32 -lbcrypt -lole32 -loleaut32 -lshell32 -lshlwapi -luuid
dll=(x86_64-w64-mingw32-gcc -O2 -s -shared -fno-builtin -ffreestanding -nostdlib -e DllMainCRTStartup)
"${dll[@]}" -o build/m32dll.dll gen/m32dll.c gen/m32dll.def -Wl,--out-implib,build/libm32dll.a -lkernel32
"${dll[@]}" -o build/m32dyn.dll gen/m32dyn.c -lkernel32
"${cc[@]}" -o build/m32.exe gen/m32.c build/libm32dll.a -lkernel32 -luser32
x86_64-w64-mingw32-gcc -O2 -s -o build/c32.exe gen/c32.c
x86_64-w64-mingw32-gcc -O2 -s -mcrtdll=msvcrt-os -DC32_LOG='"c32m.log"' -o build/c32m.exe gen/c32.c
x86_64-w64-mingw32-g++ -O2 -s -static -o build/x32.exe gen/x32.cpp
x86_64-w64-mingw32-dlltool -d vcruntime140.def -l build/libvcruntime140.a
clang --target=x86_64-pc-windows-msvc -O1 -fexceptions -fcxx-exceptions -fno-builtin -c gen/e32.cpp -o build/e32.obj
clang --target=x86_64-pc-windows-msvc -O2 -c e32rt.c -o build/e32rt.obj
x86_64-w64-mingw32-gcc -nostdlib -s -e mainCRTStartup -o build/e32.exe build/e32.obj build/e32rt.obj build/libvcruntime140.a -lkernel32 -luser32
"${cc[@]}" -o build/h32.exe gen/h32.c -lkernel32 -luser32 -lsetupapi -lhid -lcfgmgr32
"${cc[@]}" -o build/t32.exe gen/t32.c -lkernel32 -luser32 -lws2_32 -lwinhttp
"${cc[@]}" -o build/g32.exe gen/g32.c -lkernel32 -luser32 -lgdi32
"${cc[@]}" -o build/z32.exe gen/z32.c -lkernel32 -luser32 -lxaudio2_9 -lole32 -lxinput -lws2_32 -lmswsock -lshell32 -lgdi32 -ldinput8 -ldxguid -limm32 -lbcrypt
x86_64-w64-mingw32-gcc -O2 -s -o build/y32.exe gen/y32.c
"${cc[@]}" -o build/w32.exe gen/w32.c -lkernel32 -luser32 -lole32 -luuid
mi="$(x86_64-w64-mingw32-gcc -print-sysroot)/x86_64-w64-mingw32"
clang --target=x86_64-w64-windows-gnu -fms-extensions -O2 -isystem "$mi/include" -c gen/s32.c -o build/s32.o
x86_64-w64-mingw32-gcc -s -o build/s32.exe build/s32.o -luser32
"${cc[@]}" -o build/d32.exe gen/d32.c -lkernel32 -luser32 -ld3d11 -ldxgi -ld3dcompiler_47 -ldxguid -luuid
ls build/*.exe
