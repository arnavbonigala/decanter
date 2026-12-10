<p align="center"><img src="docs/assets/logo.svg" alt="decanter logo: a glass decanter holding wine with a pixelated surface" width="160"></p>

<h1 align="center">decanter</h1>

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Apple Silicon](https://img.shields.io/badge/macOS-Apple%20Silicon-black.svg)
![Status: experimental](https://img.shields.io/badge/status-experimental-orange.svg)

Windows games running natively on Apple Silicon Macs. No Wine, no Rosetta, no emulator.

decanter statically recompiles a game's x86-64 Windows executable and DLLs into ARM64 C, then links them against a native macOS host that implements the Windows, Direct3D, Vulkan, OpenGL, audio, input and Steam APIs on Cocoa, Metal and CoreAudio. The result is an ordinary macOS app that runs the game's own code at native speed.

> [!WARNING]
> decanter is experimental. Every new game exercises Windows APIs and instructions the host has not seen yet, so expect crashes, missing features and rendering bugs.

## Highlights

- **Static recompilation**: every function in the executable is found from `.pdata`, jump tables and pointer scans, then lifted to C with promoted registers, per-flag liveness, NEON implementations of SSE through AVX2, and x86 memory ordering on loads and stores.
- **Verified against the real CPU**: a differential harness runs each lifted function and the original x86-64 code (in Unicorn) on the same random inputs and compares registers, flags, vector state and memory.
- **Direct3D 11 and 12 on Metal**, including geometry shaders, tessellation, ExecuteIndirect, bindless descriptor heaps and shader model 6.6. DXBC and DXIL shaders go through vkd3d-shader and SPIRV-Cross.
- **Vulkan and OpenGL** on MoltenVK and the macOS OpenGL framework, with Win64 thunks generated from the Khronos registries.
- **A Win32 layer written from the documentation**: kernel32, user32, the UCRT, GDI, Winsock, WinHTTP, Schannel, CNG, WASAPI, XAudio2, XInput, HID and Win64 structured and C++ exception handling.
- **Steam on the Mac client**: Windows `steam_api64` calls reach the Mac Steam client, with every interface, callback and struct repacked between the Windows and Mac layouts, so online play works.
- **Conformance tests against real Windows**: hundreds of API calls and pixel-exact rendering checks, recorded on a Windows machine and compared byte for byte on the Mac.
- **.NET games** (XNA, FNA, MonoGame, .NET Core) run their IL on a native ARM64 runtime with Mac builds of their native libraries.

## Games

Tested on an Apple M3.

| Game | Engine and API | State |
|---|---|---|
| Yakuza 0 | Dragon Engine, D3D11 | Playable: story, free roam, saves. Free roam 75 to 95 fps, cutscenes 105 to 240 fps |
| Meccha Chameleon | Unreal Engine 5, D3D12 | Online matches through Steam and Epic Online Services, 20 to 35 fps at Epic settings |
| Among Us | Unity IL2CPP, D3D11 | Practice mode playable |
| BOMBANANA | Unity 6 IL2CPP, D3D11 | Reaches the main menu |
| Lethal Company | Unity Mono, D3D11 | Reaches gameplay |
| vkQuake | Vulkan | Playable at around 110 fps |
| GZDoom | OpenGL | Playable with `+vm_jit 0` (its script JIT writes x86 code at runtime) |
| DwarfCorp, NesJamGame, AnodyneSharp | XNA, FNA, MonoGame | Run through the .NET path |

Out of scope: DRM and anti-tamper, kernel anti-cheat, and games that generate x86 code at runtime.

## Requirements

- An Apple Silicon Mac (developed and tested on macOS 26)
- Xcode command line tools and [Homebrew](https://brew.sh)
- Your own copy of the Windows game
- A few GB of free space for each build

This repository contains only tooling. No game files, disassembly or recompiled game code are included, and everything derived from your files stays in `out/`, which git ignores.

## Port a game

```
git clone https://github.com/arnavbonigala/decanter.git && cd decanter
tools/setup.sh
python3 tools/port.py /path/to/Game
```

`setup.sh` installs SPIRV-Cross, MoltenVK and the Python packages, builds vkd3d-shader into `deps/` with `tools/vkd3d.patch` applied, and downloads the Direct3D and DXGI interface definitions from Wine. `port.py` scans the game folder (engine, graphics API, DLLs, anti-cheat), recompiles the executable and its DLLs, links a native binary under `out/ports/<name>/`, and runs a short smoke test. The first build takes a while: most of it is compiling the recompiled code.

To fetch a game you own on Steam straight to the Mac, without a Windows PC:

```
tools/steam_fetch.sh <appid> <folder> <steam user>
```

### As an app

Games with a folder in `games/` can be packaged as a double-clickable app:

```
Y0_EXE=/path/to/Yakuza0/Yakuza0.exe tools/pipeline.sh
tools/make_app.sh games/yakuza0
```

The first launch asks for the game folder and remembers it. Saves and settings live in `~/Library/Application Support/<game>`.

### .NET games

XNA, FNA, MonoGame and other C# games ship IL instead of x86 code, so nothing needs recompiling:

```
python3 tools/dotnet_port.py detect /path/to/Game
python3 tools/dotnet_port.py setup /path/to/Game ~/Ports/Game
python3 tools/dotnet_port.py run ~/Ports/Game
```

See [docs/dotnet.md](docs/dotnet.md) for what gets substituted and what is refused.

## Options

| Variable | Effect |
|---|---|
| `Y0_WINDOWED=1` | Keep a window when the game asks for fullscreen |
| `Y0_ASSUME_ACTIVE=1` | Keep running while the window is in the background |
| `Y0_NO_DISCORD=1` | Do not report Discord activity |
| `Y0_CS=0` | Replay Direct3D 11 calls on the game thread instead of a separate thread |
| `Y0_TRACE=1` | Log every imported API call |
| `Y0_SHOT=<file.png>` | Save the presented frame every two seconds, also in headless runs |
| `Y0_HEADLESS=1` | Hide windows, never take focus, skip presenting |
| `Y0_PASSPROF=1` | Print per-pass GPU timings |
| `Y0_LABELS=1` | Name render passes for Metal System Trace (`tools/gputrace.sh` ranks them) |

## How it works

| Stage | Where | What it does |
|---|---|---|
| Analysis | `recomp/y0pe.py`, `recomp/analyze.py` | Parses the PE, the `.pdata` function table and unwind info, and finds every function, including ones reached only through pointers |
| Lifting | `recomp/lift.py`, `recomp/liftfn.py`, `recomp/emit.py` | Translates each function to C over a guest CPU state and writes the shards the host links against |
| Verification | `recomp/harness.py`, `recomp/isa_test.py` | Runs lifted code and the original instructions side by side and names the exact function or instruction that diverges |
| Host | `host/` | Maps the image at its preferred base and implements its imports natively. [host/README.md](host/README.md) lists every subsystem |
| Packaging | `tools/` | Ports, app bundles, benchmarks and GPU traces |

[docs/yakuza0-analysis.md](docs/yakuza0-analysis.md) walks through the analysis and verification results for the first game, Yakuza 0.

## Tests

```
.venv/bin/python recomp/isa_test.py <iterations> <seed>
.venv/bin/python recomp/harness.py <functions> <iterations> <seed>
tests/win32/run_mac.sh --build
tests/d3d12/run_mac.sh --build
```

Each suite under `tests/` is a small Windows program that logs the results of hundreds of API calls, or renders into small targets and reads them back. The references were recorded on Windows. `run_mac.sh` recompiles the same executable, runs it natively and compares the two. To record new references, point `ref.sh` at a Windows machine over ssh with `Y0_WIN_SSH` and `Y0_WIN_KEY`. See [docs/testing.md](docs/testing.md) for what each suite covers.

## Contributing

Bug reports with a game name, the log and what you saw are the most useful thing. See [CONTRIBUTING.md](CONTRIBUTING.md) for the repository layout and how to run the tests.

## License

decanter is released under the [MIT License](LICENSE). vkd3d and the Wine interface definitions that `setup.sh` downloads are under the LGPL 2.1 and stay separate downloads. All game names are trademarks of their owners. decanter is not affiliated with or endorsed by any of them, and it does not help you obtain games you do not own.
