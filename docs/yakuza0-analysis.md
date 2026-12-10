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
| Linker/compiler | MSVC linker 11.0 = Visual Studio 2012 toolset, CRT statically linked |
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

Most CRT lives inside the binary (the VS2012 CRT, statically linked); only OS primitives imported.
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

## 11. Recompiler (state at end of the overnight run)

Model: a `y0_ctx` register file (16 GPRs, rflags plus an undefined-flags mask,
16 x 128-bit XMM, MXCSR, gs/fs base, x87 area) and identity flat memory (guest
pointer equals host pointer, image mapped at 0x140000000). Each function lifts
to `void f_<rva>(y0_ctx*)` with the Windows x64 convention on the guest state.
Flags are computed eagerly with exact carry/overflow; flags the SDM leaves
undefined are recorded in `c->fundef`. FP helpers reproduce x86 SSE NaN
propagation (SNaN before QNaN, first operand before second, negative default
NaN) and the integer-indefinite result of out-of-range conversions. Locked
read-modify-write instructions run the ordinary lifted body on a local copy of
the memory operand and commit it with a compare-exchange loop on the real
address, so flags and register effects reuse the verified non-atomic
semantics. Functions with exception handlers get a setjmp resume point whose
switch covers every instruction address, for the host's SEH/C++ EH dispatcher.

Coverage over all 45,152 .pdata functions (`coverage.py`):

| | start of night | end of night |
|---|---|---|
| functions lifting with no unsupported instruction | 40,094 (88.8%) | 44,859 (99.35%) |
| instruction coverage | 70.4% | 96.5% |
| lifter exceptions / decode errors | 398 decode errors | 0 / 0 |

Of the 293 functions that still contain an unsupported instruction, only 36
have one that is reachable by direct control flow from the entry. Those are
`int3` and `int 0x29` after no-return calls (trapping matches the original,
which would terminate) and 8 `pcmpistri` (SSE4.2; the host reports no SSE4.2
in CPUID, so the game takes its SSE2 string paths). Everything else is
linear-sweep decoding of jump tables and literal pools inside function ranges
(`in`, `out`, `outsb`, `hlt`, `retf`, `iretd`, scattered x87 such as `fbld`,
`fbstp`, `ficom`). The binary contains no reachable x87 code. Blocks reachable only
through switch tables are not counted by this reachability analysis.

`emit.py` writes the whole program to `out/lifted/` as sharded C plus the
`y0_funcs[]` dispatch table. The latest corpus (host track) holds 65,834
functions: 45,152 from .pdata and 20,682 synthetic ones discovered by call
targets, relocated code pointers (11,332) and rip-relative `lea` targets.
Integration status reported by the host track: the native ARM64 binary links,
runs the MSVC CRT startup, executes all 10,558 C++ static initializers and
enters WinMain.

## 12. Differential verification

Reference executor: Unicorn 2.1.4 (QEMU TCG). Each test generates one input
state (all GPRs, flags, all XMM, a 16 KB scratch region), runs it through
Unicorn and through the clang-compiled ARM64 lifted C in a forked child with a
2 s watchdog, and compares all 16 GPRs, the modeled flags (minus flags the
instruction leaves undefined), all 16 XMM registers and the scratch memory
byte for byte. Inputs are pointer-rich (registers and memory slots point back
into scratch), with curated FP edge values (zeros, infinities, SNaN/QNaN,
denormals, integer-conversion boundaries) mixed with random bits. Each outcome
lands in one of five categories:

- `bit_exact`: both completed, every compared byte equal.
- `hard_fail`: a real mismatch, or the lifted code faulted where Unicorn did not.
- `nan_payload_only`: every difference is between two NaNs.
- `both_faulted`: both sides faulted (random pointers). These carry no signal and are not counted as passes.
- `ref_fault_lifted_ok`: Unicorn faulted, lifted completed (a wild read that lands in host memory, or Unicorn's 200k-instruction cap on a long loop). Inconclusive.

A determinism guard re-runs 20 inputs per function on a fresh Unicorn
instance; it reported 0 nondeterminism in every final run.

### 12a. Instruction-level suite (`isa_test.py`)

About 1,180 single-instruction snippets, assembled with clang
(`-target x86_64-apple-macos11`), lifted, and tested with 100 to 400 inputs
each: every ALU, shift, rotate (including through-carry), multiply and divide
form at 8/16/32/64 bits, flag consumers, string operations with every rep
prefix and DF, bit-string `bt*` with signed register offsets, all lock RMW
forms, `xadd`, `cmpxchg` success and failure paths, `lahf`/`sahf`/`pushfq`/
`popfq`, and the SSE/SSE2/SSSE3/SSE4.1 operations the game uses, including all
`cmpps` predicates, shuffles, packs, saturating arithmetic, rounding and
conversions. Indirect `jmp`/`call` through registers and memory, and synthetic
functions whose entry is not their lowest address, are covered too.

Final result: **0 instructions with hard failures.** The suite lists known reference issues
in their own category:

| case | finding |
|---|---|
| `lock neg` (all widths) | Unicorn bug: different flags for LOCK NEG than for NEG on the same value (NEG 0x01 = 0xFF must set SF; locked NEG clears it) |
| `popfq` | Unicorn runs at CPL0 and lets POPF change IOPL; user mode cannot. The lifter implements CPL3 |
| 32-bit `cmpxchg [mem]` success | Unicorn writes EAX anyway (zero-extending RAX); the SDM pseudocode writes the accumulator only on failure. The lifter follows the SDM. Unverified on silicon |
| 4 packed FP snippets | NaN-payload-only differences on NaN-NaN inputs |

### 12b. Function-level campaigns (`harness.py`)

| campaign | functions | tests | bit_exact | hard_fail | both_faulted | nan only |
|---|---|---|---|---|---|---|
| leaf functions (400 random, 37,586 instructions) | 400 | 80,000 | 53,698 | **0** | 25,851 | 117 |
| call closures (`Y0_CLOSURE=1`: 200 random non-leaf roots plus their transitive callees, 67,402 instructions) | 200 | 40,000 | 15,784 | **0** | 23,982 | 28 |
| rerun with the global-memory (`.data`/`.tls`) check, leaf | 150 | 22,500 | 14,183 | **0** | 8,137 | 3 |
| rerun with the global-memory check, call closures | 60 | 9,000 | 3,241 | **0** | 5,643 | 1 |

377 of the 400 leaf functions and 163 of the 200 closure roots produced at
least one bit-exact comparison; the rest only ever faulted on random inputs,
so the campaign tells you nothing about them.

### 12b2. How strong are these tests? (mutation testing, `mutation_test.py`)

A zero-failure result means little unless the tests catch bugs. To measure
that, `mutation_test.py` injects one semantic bug into each of 80 random
lifted leaf functions (add/sub swap, branch negation, immediate +1, 32-bit mask
narrowed to 16 bits, ZF read as SF), restricted to statements that can affect
observable state, and runs each mutant through the normal campaign with 200
random inputs. A probe run puts a trap at each mutation site instead, which
shows whether the site executes at all.

| | count |
|---|---|
| mutants | 80 |
| killed (caught by the harness) | 39 (48.8%) |
| mutation site never executed by any of the 200 inputs | 25 (31%) |
| killed among sites that did execute | 39 of 55 (70.9%) |
| executed but not caught | 16 |

The harness caught ZF/SF swaps and immediate changes most often and
32-to-16-bit mask narrowing least often (1 of 15). The executed survivors I
sampled were a narrowed value overwritten before use, a store into the callee's own
stack shadow space that is reloaded and dropped (callee scratch under the
ABI, not compared), and a ZF/SF swap on inputs where the two flags agree.
Those are close to equivalent mutants. I did not classify all 16.

The main conclusion: **random inputs leave about a third of the code
unexecuted**, so a clean campaign does not show that the unexecuted paths
are correct. Closing that gap needs coverage-guided input generation (for
example, driving branch conditions from the lifted C, or seeding inputs from
memory states captured in the running game), and a per-function report of
which basic blocks were reached. Until then, read the zero-failure results above
as "no divergence found in the code paths that random inputs
reach", which is weaker than proof.

### 12c. Bugs the method found tonight

Each of these produced wrong results with no error. Each now has a fix and a
regression case.

| bug | found by |
|---|---|
| SSE `movsd xmm, [mem]` routed to the string `movsd` lifter (wild writes) | function harness |
| NaN propagation priority (SNaN must win over QNaN) | function harness |
| tail jumps pushed a fake return address, shifting the callee frame by 8 | code review during emit |
| `imul`/`mul` never set CF/OF; shift OF; rotate CF/OF; 8/16-bit rotate count masking | function harness |
| `idiv r16/r32` dividend not sign-extended; quotient overflow was C undefined behavior instead of #DE | review while fixing the above |
| every `rep movs/stos/lods` emitted an empty loop (3,008 sites, memset/memcpy doing nothing) | review of the string routing change |
| `adc`/`sbb` used the carry after the flags update (off by one, all widths) | ISA suite |
| flag-helper temporaries shadowed caller names (`uint64_t _a=(_a)`), garbage `cmpxchg` flags | ISA suite |
| 32-bit shift/rotate with zero count and `bsf`/`bsr` with zero source must zero-extend the register | ISA suite |
| `cmpxchg r32` failure must write the destination back | ISA suite |
| `popfq` let user code set VM/VIF/VIP | ISA suite |
| bit-string addressing for `bt*` with a memory base and register offset | function harness |
| functions fell off the end with no trap when decoding stopped before a terminator | review of synthetic discovery |
| a callee overwriting its own return address was ignored by the lifted `ret` | function harness (`FETCH_UNMAPPED` category); every call site now checks the slot and traps |

The native integration runs found three more that the harness could not see
because it had no case for them: `jmp [mem]` dispatching to the operand
address instead of the loaded pointer, string operations with explicit
operands trapping, and synthetic functions whose entry was not their lowest
address. The harness also had its own bugs, fixed along the way: state leaked
between functions through a shared Unicorn instance, both-faulted cases were
counted as passes, the scratch tail was not reset between tests, a callee
filter excluded nearly every function, and a function with an
input-dependent infinite loop hung the harness.

### 12d. What this does not prove

- The reference is QEMU, not silicon. Where QEMU and the SDM disagree, the
  lifter follows the SDM and the case is listed above as unverified.
- Coverage is by random input. Mutation probing shows about 31% of statement
  sites never execute, and about a third of all tests faulted on both sides and
  carry no signal.
- The harness has compared writes to game globals (`.data` and `.tls`) through a
  hash since the end of the night, checked with a corrupted-store positive
  control. The large campaigns in 12b ran before that check existed; 12b also
  lists a smaller rerun with it.
  Stack memory below the entry stack pointer is not compared.
- Single-threaded only. My first `Y0_TSO` macros did not compile for 128-bit
  accesses (the host track found and fixed this). With that fix, the ISA suite
  built with `-DY0_TSO` shows 0 failing instructions, so the TSO path keeps
  single-threaded semantics. Nobody has tested the locked-RMW code or TSO
  ordering under real concurrency yet.
- MXCSR stays at the default in every test. The game sets FTZ (bit 15) with and
  without DAZ (bit 6) independently (`f_26bb0` sets FTZ only); ARM FPCR.FZ
  flushes inputs and outputs together, so FTZ-without-DAZ is not reproducible
  with FPCR alone. Exact behavior needs software FTZ/DAZ in the `y0rt.h`
  helpers, and a campaign under MXCSR variants.
- `rsqrtps`/`rcpps` compute exact results, as Unicorn does. Real x86 hardware
  returns implementation-specific approximations (and Intel and AMD differ), so
  these pass the suite while still differing from a real CPU.
- Misaligned locked operations that cross a 16-byte boundary fault on ARM64
  (FEAT_LSE2 covers misalignment only within 16 bytes); x86 allows them.
- Functions with exception handlers are excluded from the closure campaign;
  C++ EH and SEH paths are not differentially tested yet.

## 13. Effort estimate for a full 1:1 native port

The recompiler core is much further along than this report's first draft
estimated. The lifter covers every reachable instruction except `pcmpistri`, the
differential method is automated at instruction and function level, and the
host track runs the game's startup natively up to WinMain. The work
that remains, in order of risk to the "no new bugs" requirement:

1. Exception handling fidelity across about 7,100 handler frames. The host
   implements two-phase dispatch over the original xdata; it needs its own
   differential campaign (throw sites, destructor order, `_JumpToContinuation`).
2. Floating point at scale: software FTZ/DAZ matching MXCSR, MXCSR-variant test
   campaigns, and x86-exact `rsqrtps`/`rcpps` tables for whichever CPU is the
   reference.
3. Concurrency: x86 TSO semantics (`Y0_TSO`, acquire/release on every guest
   access) and stress tests of the locked operations under real threads.
4. Path coverage of the differential tests. Random inputs leave about 31% of
   statement sites unexecuted (12b2). The fix is input synthesis guided by the
   pointers a function dereferences and the branch conditions it tests, plus a
   per-function report of reached basic blocks.
5. CRI middleware and the remaining OS/D3D11/XAudio2/input surface (host track).
6. Performance: eager flags, memcpy-based memory access and per-call return
   checks are correct but slow; optimization must happen under the same
   differential gate.

Estimate: several more months of focused work before the native build
could be shown free of new bugs across normal gameplay. Items 1 to 3
are where a "zero new bugs" guarantee is most at risk.
