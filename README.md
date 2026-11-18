# y0recomp

Yakuza 0 running natively on Apple Silicon Macs. No Wine, no Rosetta, no emulator.

y0recomp statically recompiles the x86-64 Windows executable into ARM64 C, then links it against a native macOS host that implements the Windows, Direct3D 11, Direct3D 12, Vulkan and XAudio2 APIs the game calls on Cocoa, Metal and CoreAudio. The result is one ordinary macOS app that runs the game's own code at native speed.

This repository contains only tooling. You need your own copy of the game (the GOG release). No game files, disassembly or recompiled game code are included, and everything derived from your executable stays in `out/`, which git ignores.

## Status

- Boots to the title screen, starts a new game, plays cutscenes with audio, runs free roam, and saves and loads at phone booths.
- Native macOS fullscreen, keyboard, mouse (including side buttons), and the same Discord "Playing" status the Windows build gets.
- Performance on an Apple M3 in fullscreen: cutscenes 105 to 240 fps, dialogue scenes around 100 fps, free roam in Kamurocho 80 to 95 fps, limited by the GPU.
- Combat and the full story have not yet been played through end to end.

## How it works

| Stage | What it does |
|---|---|
| Analysis | Parses the PE, the `.pdata` function table and unwind info, and finds every function including ones reached only through pointers |
| Lifting | Translates all 54,784 functions to C over a guest CPU state, with promoted registers, per-flag liveness, NEON implementations of SSE, and x86 memory ordering (TSO) on loads and stores |
| Verification | A differential harness runs each lifted function and the original x86-64 code (in Unicorn) on the same random inputs and compares registers, flags, vector state and memory |
| Host | Maps the executable at its preferred base and implements its 244 imports natively: kernel, files, threads, windows and input on Cocoa, D3D11, D3D12 and DXGI on Metal, OpenGL on the macOS OpenGL framework, DXBC and DXIL shaders through vkd3d-shader and SPIRV-Cross, XAudio2 on CoreAudio, and Win64 structured exception handling over the game's own unwind data |
| App | Packages the build as a double-clickable `.app` with the icon taken from your executable |

More detail on the analysis and verification results is in [REPORT.md](REPORT.md), and on the runtime in [host/README.md](host/README.md).

## Requirements

- An Apple Silicon Mac (developed and tested on macOS 26)
- Xcode command line tools and [Homebrew](https://brew.sh)
- Yakuza 0 for Windows from GOG, installed or copied to a folder on the Mac
- About 4 GB of free space for the build, plus the game itself

## Build

```
git clone <this repository> y0recomp && cd y0recomp
tools/setup.sh
Y0_EXE=/path/to/Yakuza0/Yakuza0.exe tools/pipeline.sh
```

`setup.sh` installs SPIRV-Cross and the Python packages, builds vkd3d-shader into `deps/` with `tools/vkd3d.patch` applied (shader model 6.6 resource handles and descriptor heap indexing), and downloads the D3D11, D3D12 and DXGI interface definitions from Wine. `pipeline.sh` recompiles the executable, runs the instruction-semantics tests and a sample of the differential harness, and links `out/build/y0game`. The first run takes a while: most of it is compiling the recompiled code.

## Play

Build the app, then drag `out/Yakuza 0.app` into Applications:

```
tools/make_app.sh games/yakuza0
```

The first launch asks for your game folder and remembers it. Saves and settings live in `~/Library/Application Support/Yakuza0`, and the log goes to `~/Library/Logs/Yakuza 0.log`.

To run from the terminal instead:

```
out/build/y0game /path/to/Yakuza0
```

## Options

| Variable | Effect |
|---|---|
| `Y0_WINDOWED=1` | Keep a window when the game asks for fullscreen |
| `Y0_NO_DISCORD=1` | Do not report Discord activity |
| `Y0_ASSUME_ACTIVE=1` | Keep running while the window is in the background |
| `Y0_CS=0` | Replay Direct3D calls on the game thread instead of a separate thread |
| `Y0_TRACE=1` | Log every imported API call |
| `Y0_SHOT=<file.png>` | Save the presented frame every two seconds, also in headless runs |
| `Y0_PASSPROF=1` | Print per-pass GPU timings |
| `Y0_LABELS=1` | Name render passes for Metal System Trace (`tools/gputrace.sh` ranks them) |

## Tests

```
.venv/bin/python harness.py <functions> <iterations> <seed>
Y0_CLOSURE=1 .venv/bin/python harness.py <roots> <iterations> <seed>
.venv/bin/python isa_test.py <iterations> <seed>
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

## Other games

Game-specific settings live in `games/<name>/`: an `app.conf` with the app name, executable and Discord id, and benchmark routes. The lifter and host are not tied to Yakuza 0, though each new game will exercise Windows APIs and instructions the host does not cover yet.

## .NET games

XNA, FNA and MonoGame games, and other games written in C#, ship IL instead of x86 code, so nothing needs recompiling. `tools/dotnet_port.py` runs that IL on a native arm64 runtime and swaps each Windows native library for a Mac build:

```
python3 tools/dotnet_port.py detect /path/to/Game            # JSON: runtime, framework, P/Invoked libraries, blockers
python3 tools/dotnet_port.py setup /path/to/Game ~/Ports/Game
python3 tools/dotnet_port.py run ~/Ports/Game
```

| Game type | Runtime | What gets substituted |
|---|---|---|
| .NET Framework with FNA | Mono 6.14 (arm64) | FNA.dll is replaced with a current FNA build on SDL3, FNA3D (Metal), FAudio and Theorafile |
| XNA 4.0 | Mono 6.14 (arm64) | Microsoft.Xna.Framework*.dll come from FNA's XNA4 ABI shims, which forward every type to FNA |
| MonoGame DesktopGL | Mono, or .NET for .NET Core builds | SDL2 (sdl2-compat over SDL3) and OpenAL Soft |
| .NET Core and .NET 5+ | Official .NET runtime for osx-arm64, same major version (6 or later) | Self-contained builds drop the bundled Windows runtime and run on the shared framework through a rewritten runtimeconfig.json |
| Steamworks.NET | | steam_api and steam_api64 map to the Steam client's own libsteam_api.dylib |

`setup` never writes into the game folder. It mirrors the game into the output folder, copying assemblies and small files and symlinking large assets, so saves and settings the game writes land in the copy. Runtimes and libraries are downloaded once into `~/.local/share/y0/dotnet-port`: Mono and OpenAL Soft from Homebrew's arm64 bottles, the FNA native libraries from FNA's daily builds, .NET through `dotnet-install.sh`, and FNA itself is built from source with Mono's compiler. Nothing is installed system-wide.

`detect` reports Windows-only P/Invokes (user32, kernel32, Direct3D and so on) and which assembly makes them. Many are guarded by an OS check, as in MonoGame and FNA; the ones in game code are what to look at when a port crashes. It refuses MonoGame WindowsDX builds (Direct3D through SharpDX), XNA 3.x, mixed-mode C++/CLI assemblies, WinForms and WPF on .NET Core, and native libraries with no Mac build.

Tested with the Windows releases of DwarfCorp (XNA 4.0), NesJamGame (FNA on .NET Framework) and AnodyneSharp (MonoGame DesktopGL on self-contained .NET 5).

## Legal

y0recomp is released under the [MIT License](LICENSE). vkd3d and the Wine interface definitions fetched by `setup.sh` are under the LGPL 2.1 and remain separate downloads. Yakuza 0 is a trademark of SEGA; this project is not affiliated with or endorsed by SEGA or GOG.
