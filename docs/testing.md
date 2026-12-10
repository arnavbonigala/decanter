# Tests

```
.venv/bin/python recomp/harness.py <functions> <iterations> <seed>
Y0_CLOSURE=1 .venv/bin/python recomp/harness.py <roots> <iterations> <seed>
.venv/bin/python recomp/isa_test.py <iterations> <seed>
tools/bench.sh games/yakuza0/walk.route
```

The harness and ISA suite compare the recompiled code against the original instructions, so a failure names the exact function or instruction that diverges. `bench.sh` drives the game through a scripted route and reports frame rate and GPU time.

The Win32 layer has its own conformance suite in `tests/win32`. Each test is a small C program that logs the result of hundreds of API calls. `ref.sh` builds it with MSVC on a Windows machine (set `Y0_WIN_SSH` and `Y0_WIN_KEY`) to record the reference log, and `run_mac.sh` recompiles the same executable, runs it natively and diffs the two:

```
tests/win32/run_mac.sh --build          # all tests
tests/win32/run_mac.sh --build c32 m32  # just the C runtime and DLL tests
```

| Test | Covers |
|---|---|
| k32 | kernel32: memory, files, threads and synchronization, time, NLS, exceptions |
| u32 | user32 and advapi32: classes, messages, frames, metrics, input, registry, tokens |
| a32 | winmm, XInput, DXGI and XAudio2 |
| n32 | Winsock, CNG, COM and shell folders |
| m32 | game DLLs: imports, data exports, DllMain, LoadLibrary, ordinals |
| c32 | the Universal C Runtime |
| x32 | C++ exceptions, the standard library and threads through the libgcc SEH personality |
| e32 | MSVC C++ exceptions (`__CxxFrameHandler3`): catch matching, destructors, rethrow, nested throws |
| s32 | structured exceptions raised by hardware faults inside callees of `__try` blocks, filters and `__finally` |
| c32m | the C runtime test linked against msvcrt.dll instead of the UCRT |
| g32 | GDI: stock objects, brushes, pens, memory DCs, DIB sections, raster ops, stretching, DIB transfers, font metrics, text drawing, device caps, pixel formats |
| h32 | setupapi, cfgmgr32 and hid.dll device enumeration, paths, properties, preparsed data and error codes |
| t32 | WinHTTP against an in-process server: URLs, headers, redirects, POST and streamed uploads, chunked and large bodies, timeouts, errors, async callbacks |
| w32 | WASAPI: device enumeration, properties, shared-mode event and timer streams, format conversion, clock, volume, sessions |
| tests/gl | OpenGL and WGL: pixel formats, legacy and 3.3 core contexts, extension strings, swap interval, immediate mode, GLSL 330 shaders and uniforms, depth testing, texture upload and sampling, FBOs, blits and copies to and from the default framebuffer, compared pixel for pixel with a Windows driver |

`tests/win32/build_mingw.sh` builds every test except k32 on the Mac with mingw-w64 and clang (`brew install mingw-w64`); k32 uses `__try` and needs MSVC.

The graphics layers are checked the same way, pixel for pixel. `tests/d3d11`, `tests/d3d12`, `tests/vulkan` and `tests/gl` render and compute into small targets, read the results back and compare them byte for byte with outputs recorded on a Windows GPU. The D3D12 shaders are compiled to DXIL with dxc on the Windows machine, and the references run on the D3D12 Agility SDK runtime (`ref.sh` downloads it from NuGet) so shader model 6.6 works on Windows 10. `Y0_WIN_DIR` picks the folder used on the Windows machine:

```
tests/d3d12/ref.sh            # build with mingw-w64, compile shaders with dxc, record references
tests/d3d12/run_mac.sh --build
```

OpenGL contexts work over ssh with the reference machine's driver, so `tests/gl/ref.sh` records its references directly.

The Mac runs are headless (`Y0_HEADLESS=1`): windows stay hidden, the app never takes focus and Present skips the drawable. The swap chain test needs an interactive desktop on Windows, since DXGI refuses flip-model swap chains in an ssh session. Run `d12t.exe` once from the console in `Y0_WIN_DIR` and copy the `swap_*.bin` files into `tests/d3d12/ref` to record them.
