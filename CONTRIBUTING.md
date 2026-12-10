# Contributing to decanter

Bug reports, new games and pull requests are all welcome. decanter is experimental, so a clear report of what broke is as useful as a fix.

## Report a bug

Open an issue with the game, the store build it came from, what you did and what happened. Attach the end of the log (the terminal output, or `~/Library/Logs/<game>.log` for an app) and the `port.py` report if you ported it with `port.py`. Never attach game files.

## Set up for development

```
git clone https://github.com/arnavbonigala/decanter.git
cd decanter
tools/setup.sh
brew install mingw-w64
```

## Layout

| Path | What lives there |
| --- | --- |
| `recomp/` | The recompiler: PE parsing, function discovery, the x86-64 lifter, the C emitter and the differential test harness |
| `host/` | The native macOS runtime the recompiled code links against: loader, Win32, Direct3D, Vulkan, OpenGL, audio, input, Steam. See [host/README.md](host/README.md) |
| `include/` | Headers shared by recompiled code and the host: guest CPU state, runtime helpers, exception tables |
| `tools/` | Setup, porting, app packaging, benchmarks, GPU traces and the code generators for the Vulkan, OpenGL, COM, Mono and Steam thunks |
| `tests/` | Conformance suites for Win32, D3D11, D3D12, Vulkan and OpenGL, with references recorded on Windows |
| `games/` | Per-game app settings and benchmark routes |
| `docs/` | Testing, the .NET path and the Yakuza 0 analysis |

## Before you open a pull request

- Run the suites your change touches, at least `tests/win32/run_mac.sh --build` for host changes and `recomp/isa_test.py` for lifter changes.
- A new Windows API needs a test in the matching suite, with the reference recorded on real Windows (`ref.sh`). Implement APIs fully on a macOS backend. An API that cannot be supported should fail loudly by name, never return fake success.
- Try the change in a real game when it affects one.
- Never commit game files, disassembly or recompiled game code. Everything derived from a game belongs in `out/`.

## License

By contributing you agree that your contribution is licensed under the [MIT License](LICENSE).
