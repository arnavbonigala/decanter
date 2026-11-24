# y0host: native macOS runtime

The host runs recompiled x86-64 Windows game code as a native ARM64 macOS process. It maps the original executable at its preferred base, gives the recompiled code a Windows-shaped world, and implements every imported API natively on macOS frameworks. Nothing here emulates a CPU or runs Wine.

## What it provides

| Area | Implementation |
|---|---|
| Loader | Maps the PE at its preferred base (0x140000000), applies relocations, fills the import table with host thunks, sets up TLS and a per-thread TEB/PEB |
| DLLs | Game DLLs are recompiled with the exe and mapped beside it; imports resolve by name, ordinal and forwarder, DllMain runs for process and thread attach and detach, and LoadLibrary, GetProcAddress and FreeLibrary work on them |
| Kernel | Heap, virtual memory, files, find, file mapping, threads, waits, events, semaphores, mutexes, critical sections, SRW locks, condition variables, fibers, FLS, vectored handlers, time zones, code pages, strings |
| C runtime | The Universal CRT (ucrtbase and api-ms-win-crt-*) with Windows semantics: startup and argv, text-mode stdio, a UCRT-exact printf and scanf, wide strings on 16-bit wchar_t, time, low-level I/O, setjmp/longjmp and the math library |
| Registry and security | advapi32: a persistent per-game registry seeded with the keys games read, CryptoAPI hashing, tokens and SIDs |
| Network and crypto | Winsock on BSD sockets with Windows error codes, select, WSAPoll and getaddrinfo; CNG hashing, HMAC, PBKDF2, AES and the system RNG; the Schannel SSPI package as a TLS 1.0 to 1.2 client on SecureTransport, with SNI, ALPN, system trust store verification, stream encryption and the remote certificate as a crypt32 context |
| COM and shell | Apartment rules, task memory, GUIDs, BSTRs and VARIANTs; known folders, SHCreateDirectoryEx and the shlwapi path and string helpers |
| Filesystem | Virtual `C:` drive: `C:\Yakuza0` is the game folder, `C:\Users\Player` and everything else is sandboxed under `~/Library/Application Support/Yakuza0` |
| Windowing and input | USER32 on Cocoa: window classes, a filtered message queue with timers, the full creation and destruction message sequence, Windows frame metrics, keyboard and mouse translation to WM_* messages, raw mouse input, monitors and display modes |
| Controllers | XInput for every xinput DLL on GameController.framework, so Xbox, PlayStation and other MFi pads work |
| Graphics | D3D11 and DXGI on Metal: device, swap chain on a CAMetalLayer, buffers with D3D discard semantics, textures, views, samplers, blend, depth, raster state, pipelines, indexed and instanced draws, copies, resolves, mip generation |
| Direct3D 12 | D3D12 on Metal: device, command queues on MTLCommandQueue, fences on MTLSharedEvent with Win32 event signaling, committed resources and placed resources sharing memory in Metal placement heaps (aliasing barriers order the aliased work), with GPU virtual addresses, descriptor heaps, root signatures (serialized, parsed and embedded RTS0) resolved to Metal slots per draw, unbounded descriptor tables and shader model 6.6 ResourceDescriptorHeap and SamplerDescriptorHeap indexing through tier 2 argument buffers that mirror every shader-visible heap, root constants and root descriptors, graphics, compute and stream pipeline states, geometry shaders run as a vertex capture pass and a compute pass with primitive assembly on the GPU, hull shaders as compute kernels feeding Metal's tessellator with domain shaders as post-tessellation vertex functions, command lists recorded and replayed into Metal encoders, bundles, render passes, clears with rects, UAV clears, all copy forms, resolves, queries, ExecuteIndirect with count buffers and command signatures that change root constants, root descriptors and vertex and index buffers per command, and a flip-model swap chain with frame latency waitable objects, resize to the client area and test presents |
| Vulkan | vulkan-1.dll on MoltenVK: all 777 entry points in the registry get Win64 thunks generated from vk.xml by `tools/gen_vk.py`, including float arguments passed in XMM registers, and every pointer from vkGetInstanceProcAddr and vkGetDeviceProcAddr is callable from guest code. VK_KHR_win32_surface creates a Metal surface on the window's CAMetalLayer, the extension lists match what the Windows loader reports, and debug utils and debug report callbacks run in guest code |
| OpenGL | opengl32.dll on macOS OpenGL (CGL): Win64 thunks for all 2985 GL 1.0 to 4.6 and extension entry points are generated from the Khronos gl.xml by `tools/gen_gl.py`, with float and double arguments taken from XMM registers. opengl32 exports the GL 1.1 functions, and wglGetProcAddress returns a guest-callable pointer for everything else the Mac driver provides (NULL for the rest). wglCreateContext gives a 2.1 legacy context; wglCreateContextAttribsARB gives a 4.1 core context for any request of version 3.0 or later in either profile (many games ask for compatibility but only use core features), and fails versions above 4.1 so games fall back. WGL_ARB_pixel_format, multisample, sRGB, create_context_profile, make_current_read and EXT_swap_control are implemented over 32 pixel formats (alpha, depth/stencil 24/8, 24, 16 or none, 0 to 8 samples). The default framebuffer is an FBO over an IOSurface (with a multisample or alpha-less renderbuffer resolved into it at swap), binding 0 and the GL_BACK/GL_FRONT draw and read buffers are remapped to it, framebuffer queries report the default framebuffer, it follows the client area, and SwapBuffers blits it flipped into the window's CAMetalLayer. `Y0_GL_SHOT=file.ppm` saves a frame every 60 swaps |
| Shaders | DXIL (shader model 6) and DXBC to SPIR-V with vkd3d-shader, SPIR-V to Metal Shading Language with SPIRV-Cross, compiled at creation time with D3D register slots mapped to Metal argument indices |
| HTTP | WinHTTP on Network.framework with its own HTTP/1.1 client: http and https, redirects, chunked bodies, streamed uploads, timeouts, Windows error codes, and async mode with status callbacks on a per-request worker |
| GDI | gdi32 object model with Windows' handle semantics, memory DCs over DIB sections and DDBs in every common bit depth, all ROP3 raster ops, stretching, DIB transfers, AlphaBlend and TransparentBlt, and fonts through CoreText with metrics taken from the font's own VDMX, hdmx, OS/2 and head tables so text measures like GDI; window DCs accept drawing without showing it |
| HID | setupapi, cfgmgr32 and hid.dll over IOKit HID: game controllers enumerate as HID interfaces with Windows-style paths, open as files with overlapped report reads and writes, and expose feature reports, strings and HidP caps, usages and values parsed from the real report descriptor (`Y0_SELFTEST=hid` checks the parser) |
| Audio | XAudio2 2.7, 2.8 and 2.9 on CoreAudio: source voices with resampling, volume, looping, and voice callbacks on a dedicated engine thread; winmm timers and waveOut on AudioQueue; WASAPI shared-mode render streams (event and timer driven, any PCM format with AUTOCONVERTPCM) with clock, volume and session interfaces |
| Exceptions | Win64 unwinder over the game's own .pdata and unwind info, two-phase SEH dispatch, vectored handlers, RtlUnwindEx, exceptions raised from inside unwind handlers, MSVC C++ exceptions (`__CxxFrameHandler3`), and non-local resume into recompiled frames |
| Storefront | steam_api64 on the Mac Steam client's libsteam_api: guest C++ interface objects get Win64 vtables generated from the Steamworks 1.57 headers by `tools/gen_steam.py` (MSVC slot order, sret returns, XMM floats) that call the native objects, CCallback and CCallResult objects are mirrored by native shadows whose Run calls back into guest code, and every callback, call result, manual dispatch message and struct argument is repacked between the 8-byte Windows layout and the 4-byte Mac layout. Without a client the entry points stay inert so offline play still works |

## Build

```
make            # out/build/y0host, the host with self-tests and no game code
make -j6 game   # out/build/y0game, the host linked with out/lifted/*.c
```

Requirements: Xcode command line tools, vkd3d 1.19 built as a static library (`VKD3D=` path), SPIRV-Cross and vulkan-headers from Homebrew, and molten-vk at run time for Vulkan games.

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
