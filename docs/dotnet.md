# .NET games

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
