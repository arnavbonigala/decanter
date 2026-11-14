# Yakuza 0 (GOG) static-recompilation analysis

Target: `Yakuza0.exe`, x86-64 Windows PE, 19,586,048 bytes. GOG build, SEGA
"Dragon Engine"-era port (internal project name `cima`). Figures are produced
by `analyze.py` / `coverage.py` / `emit.py` into `out/` (gitignored). No game
bytes are reproduced here.

## 1. File identity

| Field | Value |
|---|---|
| Machine | x86-64 (0x8664) |
| Image base | 0x140000000 (maps at preferred base on arm64, verified) |
| Entry RVA | 0xba90dc |
| Subsystem | Windows GUI (2) |
| Linker/compiler | MSVC 2017-era (UCRT static) |
| Timestamp | 2023-05-31 |
| DllCharacteristics | 0x8120 = DYNAMIC_BASE (ASLR) + NX + HIGH_ENTROPY_VA |
| Version | 1.0.0.15, "Yakuza 0 for GOG", (C) SEGA 2023 |
| PDB | D:\project\gpod0\Cima\dev\PRG\tmp\w64_GOG_Retail\cima_64_w64_GOG_Retail.pdb |

No authenticode cert, no Denuvo/VMProtect/Themida/SteamStub markers, `.bind`
absent. Section entropy normal (.text 6.45). Clean, unpacked, DRM-free binary.

## 2. Sections

| Name | RVA | VirtSize | RawSize | Entropy | Flags |
|---|---|---|---|---|---|
| .text | 0x1000 | 13,333,304 | 13,333,504 | 6.45 | r-x |
| .rdata | 0xcb9000 | 3,366,272 | 3,366,400 | 5.73 | r-- |
| .data | 0xfef000 | 13,535,016 | 1,142,784 | 1.74 | rw- (large bss tail) |
| .pdata | 0x1cd8000 | 772,752 | 773,120 | 6.53 | r-- |
| .tls | 0x1d95000 | 185 | 512 | 0.24 | rw- |
| .rsrc | 0x1d96000 | 279,584 | 280,064 | 6.37 | r-- |
| .reloc | 0x1ddb000 | 688,274 | 688,640 | 2.81 | relocations |

## 3. Imports (244 functions, 18 DLLs)

- Graphics: d3d11.dll (D3D11CreateDevice), dxgi.dll (CreateDXGIFactory1),
  D3DCOMPILER_43.dll (D3DReflect). D3D11 only; no D3D12/Vulkan.
- Audio: no direct XAudio import; audio runs through statically-linked CRI Atom
  (which creates the XAudio2 device; see string evidence).
- Input: XINPUT1_3.dll, XINPUT9_1_0.dll, DINPUT8.dll.
- Win32 core: KERNEL32 (128), USER32 (71), GDI32 (2), SHELL32 (1), SHLWAPI (3),
  ole32 (6), OLEAUT32 (2), dbghelp (1).
- Net: WS2_32 (htonl/htons/ntohl/ntohs/WSAStartup/WSACleanup).
- Storefront: GalaxySteamWrapper64.dll (12 SteamAPI_* fns) - GOG Galaxy shims
  the Steamworks client (SteamClient017/SteamFriends015/... in strings).
- Arcade: LibTGSA.dll (ArcadeTestDLL_*) - in-game SEGA arcade minigames.

Most CRT lives inside the binary (static UCRT); only OS primitives imported.
Import call sites are dominated by sync: EnterCriticalSection 189 /
LeaveCriticalSection 198, WaitForSingleObject 24, QueryPerformanceCounter 22.

## 4. Exports / TLS / load config

- Exports (2): NvOptimusEnablement, AmdPowerXpressRequestHighPerformance (dGPU
  selection flags, not real exports).
- TLS: one directory, callback array present but **0 callbacks**. 185-byte TLS
  template. Game still uses `gs:`-relative TEB/TLS access (1,243 sites) - host
  sets gs_base/fs_base to a fake per-thread TEB.
- Load config: /GS security cookie at 0x1410f7270. No SafeSEH table (x64 uses
  .pdata), no CFG guard table.

## 5. Functions (from .pdata)

x64 requires unwind info per non-leaf function, giving a reliable function list.

- RUNTIME_FUNCTION entries: 64,396 (19,244 are chained continuation chunks).
- Distinct root functions: **45,152**.
- ~2.87M instructions decoded; ~4,869 bytes in ranges are embedded data.
- Code bytes in functions: 11.7M of 13.3M .text.
- Size (bytes): min 1, p50 115, p90 549, p99 2,360, max 43,030. Buckets:
  <=64:13,318  <=256:21,111  <=1K:8,858  <=4K:1,681  <=16K:150  <=64K:7.
- **9,227 direct call targets have no .pdata entry** (MSVC leaf functions
  without unwind info). emit.py recovers these by call-graph scan.

## 6. Exception handling (drives non-local control flow)

Functions with a handler in unwind info:

| Personality routine | count | kind |
|---|---|---|
| 0xba5900 | 6,491 | __CxxFrameHandler C++ EH (FuncInfo magic 0x19930522 confirmed) |
| 0xba9408 | 570 | SEH-style |
| 0xbaf15c | 46 | SEH-style |
| 0xc0b818 | 29 | C++ EH (0x19930522) |

**~7,136 functions (15.8%) have exception handlers; 6,520 are C++ try/catch
frames** (verified via the 0x19930522 magic). Binary imports RaiseException,
RtlUnwindEx, RtlLookupFunctionEntry, RtlVirtualUnwind, RtlCaptureContext - full
MSVC C++ EH + SEH. This is the single biggest 1:1 correctness risk: throwing
across recompiled frames needs a table-driven unwinder over the original
xdata that preserves destructor order.

## 7. Threading / memory model

lock cmpxchg 133, lock xadd 207, other lock RMW ~19, xchg[mem] (implicit lock)
177, pause 253. Sync imports: CriticalSection, Semaphore, Event, Mutex,
WaitForSingleObject, CreateThread, Fls* TLS, SetThreadAffinityMask. x86 is TSO,
ARM64 is weakly ordered: a naive lift is NOT thread-safe. include/y0rt.h has a
`Y0_TSO` mode promoting guest loads/stores to acquire/release; lock ops must
lower to true atomic RMW. TSO should be the default multithreaded build.

## 8. Embedded middleware

- **CRI Middleware (extensive)**: CRI Atom/AtomEx (audio), ADX decoder, Mana /
  Sofdec2 (M2V/MPV video), File System / CPK (pak VFS), Heap/Base/Error. Jan
  2015 builds (e.g. CRI Atom PCx64 2.06.13, CRI File System 2.66.07). Audio,
  video, and the CPK filesystem are all CRI. (C) CRI Middleware.
- Steamworks/GOG Galaxy client interfaces.
- No Havok/Scaleform/Bink/Wwise/FMOD/PhysX/Lua/SpeedTree/Umbra. Physics,
  animation, and UI are SEGA's own Dragon Engine code.

CRI is proprietary statically-linked x86-64 with no Mac SDK. For 1:1 it must be
recompiled alongside the game (heavy SIMD + own threads), not reimplemented.

## 9. ISA usage (SIMD / x87 / segment)

- SSE1 347,766 instrs / 11,327 fns; SSE2 64,285 / 4,816; SSE3 54; SSSE3+SSE4.1
  7,924 / 2,009 fns; SSE4.2 8. Float-SIMD-heavy engine: movaps 152k, mulps 25k,
  addps 24k, shufps 13.5k, mulss 10k, comiss 5.5k, plus insertps, blendps,
  cmpps family, rsqrtps, cvtdq2ps. Classic 4-wide vector/matrix math.
- x87: only ~125 instrs / 56 fns (negligible, CRT corners).
- **No AVX anywhere** - only SSE semantics needed. Several SSE ops lack a 1:1
  NEON equivalent and need care: shufps, movmskps, rsqrtps (x86 approximation),
  cmpps NaN rules.
- gs: accesses 1,243; cpuid 9, rdtsc 2, ldmxcsr/stmxcsr ~10 each (MXCSR
  rounding/FTZ matters for FP parity), fldcw 6.
- The in/out/hlt/int/syscall counts the raw histogram shows (100/84/32/26/1)
  are **disassembly artifacts** from jump-table/data bytes inside .text, not
  real privileged instructions.

## 10. Indirect control flow

- call [reg+disp] (virtual / fn-ptr): 23,118
- call [IAT] (imports): 1,478 sites
- call reg 410, jmp reg 555, jmp [reg+disp] 1,331, jmp [mem*scale] (tables) 45
- tail jmp direct to another function: 6,010
- 501 functions contain an indirect jmp (switch tables / tail dispatch).

~26k indirect sites. The design routes every indirect transfer through
y0_dispatch(c, target_va) - a VA->fn-ptr table built from the full function
list; an unknown target is a hard abort, never a silent wrong jump. The
45k+9k table must be exhaustive.

## 11. Recompiler prototype

Model: y0_ctx register file (16 GPRs, rflags, 16x128-bit XMM, MXCSR, gs/fs base,
x87 area) + identity flat memory (guest ptr == host ptr, image at 0x140000000).
Each function -> `void f_<rva>(y0_ctx*)`. Flags computed eagerly
(CF/PF/AF/ZF/SF/OF/DF) with exact carry/overflow. FP helpers reproduce x86 SSE
NaN propagation (SNaN>QNaN, dest>src) and integer-indefinite cvt results.
Loads/stores are memcpy-based (alignment-safe), optional TSO atomic mode.

Coverage over all 45,152 .pdata functions:
- **40,094 / 45,152 (88.8%) lift with zero unsupported instructions.**
- Instruction-level coverage: **70.4%** (a large fn that hits one unsupported op
  counts as not-fully-lifted though most of its body lifts).
- 398 functions fail full decode (embedded data in range).
- Leaf fns (no calls/imports): 2,286; 865 lift fully = differential seed set.

Top unsupported classes (work queue to raise coverage): insertps, cmpps/cmpss
compare family, blendps/blendvps, extractps, packed shifts pslld/psrld/psllq,
roundps, pinsrd, integer-SIMD (pcmpgtd/pcmpeqd/paddd/psubd/pmaddwd/pavgb/pack*/
punpck*), bsf/bsr, cvtpd2ps/cvtps2pd, pcmpistri. Almost all are small mechanical
additions to lift.py.

emit.py writes the full corpus (all .pdata functions + discovered non-.pdata
call targets) to out/lifted/ as ~500-function C shards. Functions with an
unsupported instruction are still emitted, with that instruction replaced by
y0_trap(c, va, mnemonic) so the program links and only traps if that path runs.
Dispatch table: out/lifted/funcs_table.c (y0_funcs[] sorted by rva, y0_nfuncs).

## 12. Differential verification (harness.py)

For a chosen function, generate random register + XMM + pointer-memory inputs,
run the SAME inputs in (a) Unicorn as reference x86-64 and (b) the
clang-compiled ARM64 lifted C (in a forked child for crash isolation), then
compare all 16 GPRs, modeled flags, all 16 XMM, and touched scratch memory
byte-for-byte. Results in out/harness_results.json. See the agent summary /
RESULTS section for the large-run numbers.

## 13. Honest effort estimate for a full 1:1 native port

The prototype proves the core idea: leaf math/SIMD/string functions lift and
pass thousands of random differential tests bit-for-bit. A complete 1:1 port is
a large multi-engineer-month (realistically year-plus) effort. Hard parts by
risk:

1. C++ EH / SEH (~7.1k handler frames) - table-driven unwinder preserving
   destructor order. Highest risk.
2. CRI middleware (audio/video/CPK VFS) - proprietary x86-64, own threads, heavy
   SIMD; must be recompiled too. Doubles the surface to get right.
3. Indirect dispatch completeness (~26k sites, 45k+ fns) + jump-table recovery,
   or the game aborts at runtime.
4. Threading memory model: TSO-preserving loads/stores + true atomic RMW.
5. FP exactness at scale: MXCSR (rounding + FTZ/DAZ), denormals, SSE ops with no
   clean NEON mapping (rsqrtps/rcpps approximation is x86-implementation-defined;
   a true 1:1 port emulates the x86 tables, not NEON).
6. Remaining ISA coverage (~11% of fns) - easiest, mostly packed-SSE integer.
7. OS/Win32 + D3D11 + Steam/Galaxy + XInput/DInput shims (the host track).

Bottom line: the recompile-and-differential-verify approach is sound and scales;
EH fidelity and CRI are the two items most likely to threaten the "zero new
bugs" guarantee.
