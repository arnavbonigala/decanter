# y0host: native macOS runtime

The host runs recompiled x86-64 Windows game code as a native ARM64 macOS process. It maps the original executable at its preferred base, gives the recompiled code a Windows-shaped world, and implements every imported API natively on macOS frameworks. Nothing here emulates a CPU or runs Wine.

## What it provides

| Area | Implementation |
|---|---|
| Loader | Maps the PE at its preferred base (0x140000000), applies relocations, fills the import table with host thunks, sets up TLS and a per-thread TEB/PEB |
| Kernel | Heap, virtual memory, files, find, file mapping, threads, events, semaphores, mutexes, critical sections, FLS, time, code pages, strings |
| Filesystem | Virtual `C:` drive: `C:\Yakuza0` is the game folder, `C:\Users\Player` and everything else is sandboxed under `~/Library/Application Support/Yakuza0` |
| Windowing and input | USER32 on Cocoa: windows, message queue, keyboard and mouse translation to WM_* messages, raw mouse input, monitors and display modes |
| Graphics | D3D11 and DXGI on Metal: device, swap chain on a CAMetalLayer, buffers with D3D discard semantics, textures, views, samplers, blend, depth, raster state, pipelines, indexed and instanced draws, copies, resolves, mip generation |
| Shaders | DXBC to SPIR-V with vkd3d-shader, SPIR-V to Metal Shading Language with SPIRV-Cross, compiled at creation time with D3D register slots mapped to Metal argument indices |
| Audio | XAudio2 2.7 on CoreAudio: source voices with resampling, volume, looping, and voice callbacks on a dedicated engine thread |
| Exceptions | Win64 unwinder over the game's own .pdata and unwind info, two-phase SEH dispatch, RtlUnwindEx, and non-local resume into recompiled frames |
| Storefront | Steam API entry points with inert interfaces so offline play does not depend on a client |

## Build

```
make            # out/build/y0host, the host with self-tests and no game code
make -j6 game   # out/build/y0game, the host linked with out/lifted/*.c
```

Requirements: Xcode command line tools, vkd3d 1.19 built as a static library (`VKD3D=` path), and SPIRV-Cross from Homebrew.

## Self-tests

```
Y0_SELFTEST=1 out/build/y0host <game dir>                          # window, D3D11 device, swap chain, clear and present
Y0_SELFTEST=1 Y0_SHADER_DIR=<dxbc dir> out/build/y0host <game dir> # draws a textured quad with the game's own shaders
Y0_SELFTEST=unwind out/build/y0host <game dir>                     # function lookup and virtual unwind over every .pdata entry
```

## Running

```
tools/run.sh    # runs out/build/y0game with a timeout and prints the log tail
```

`Y0_TRACE=1` logs every imported call. Traps and crashes print the guest call stack, where each `f_<rva>` frame is a function of the original game.
