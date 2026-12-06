# Bruce Lee — Return of the Legend decomp

![C-Equivalent](https://img.shields.io/badge/C--equivalent-100%25-brightgreen?style=flat-square)
![Byte-Matched](https://img.shields.io/badge/byte--matched-9.88%25%20(175%2F1771)-blue?style=flat-square)
![Named Symbols](https://img.shields.io/badge/named%20symbols-187-purple?style=flat-square)
![ROM Rebuild](https://img.shields.io/badge/ROM%20rebuild-byte--identical-brightgreen?style=flat-square)
[![Native PC Port](https://img.shields.io/badge/native%20PC%20port-SDL3%20%2B%20OpenGL-informational?style=flat-square)](https://github.com/Subarasheese/brotl-decomp/tree/native-port)

Matching decompilation of `Bruce Lee - Return of the Legend (USA).gba`
(8 MiB, title `BRUCE LEE`, game code `ALEE`).

The cartridge builds **byte for byte** from this tree. The original compiler is
**`agbcc` (GCC 2.9-arm-000512)**, identified by exact library matches; `wibo` is
not needed for this game.

## Status

![Decompilation Progress](docs/progress.svg)

- **100% C-equivalent executable coverage** (`0x08000180`–`0x08025520` + 100% of startup IWRAM ARM `0x03000000`–`0x03001010`; runs natively on x86_64 with 0 stubs on the [`native-port`](https://github.com/Subarasheese/brotl-decomp/tree/native-port) branch).
- **175 byte-matched C functions (4,208 bytes) out of 1,771 validated function starts (9.88%)**. `make check` compiles every function registered in `config/functions.json`. `make progress` takes its denominator from the ARMv4T census in `config/census.json`.
- **187 named functions, 19 globals, and 6 C++ classes** documented in [`docs/symbols.md`](docs/symbols.md) and [`config/symbols.json`](config/symbols.json).

Selected matches include the following functions.

| function | address | size | source |
|----------|---------|------|--------|
| `gax_alloc_fx_channel` | `0x08020834` | 456 B | `src/gax/gax_alloc_fx_channel.c` |
| `gax_mix_4ch` | `0x08024644` | 268 B | `src/gax/gax_mix_4ch.c` |
| `gax_mix_2ch` | `0x08024750` | 184 B | `src/gax/gax_mix_2ch.c` |
| `memcpy` | `0x080251C4` | 94 B | `src/libc/memcpy.c` |
| `memset` | `0x08025224` | 82 B | `src/libc/memset.c` |
| `Irq_SetHandler` | `0x0801E624` | 72 B | `src/engine/Irq_SetHandler.c` |
| `Rect_Overlaps` | `0x080019D4` | 62 B | `src/engine/Rect_Overlaps.c` |
| `AtExit_RunHandlers` | `0x0801EFD0` | 56 B | `src/engine/AtExit_RunHandlers.c` |
| `Dma3_TransferStrided` | `0x080094AC` | 52 B | `src/gfx/Dma3_TransferStrided.c` |
| `Math_ApproxOctagonalDist` | `0x08001568` | 50 B | `src/engine/Math_ApproxOctagonalDist.c` |
| `Input_PollKeys` | `0x08001514` | 48 B | `src/engine/Input_PollKeys.c` |
| `AtExit_Register` | `0x0801F008` | 46 B | `src/engine/AtExit_Register.c` |
| `FramePacer_RegisterCallback` | `0x0801EA50` | 44 B | `src/engine/FramePacer_RegisterCallback.c` |
| `Font_MeasureTextHeight` | `0x0800B25C` | 36 B | `src/ui/Font_MeasureTextHeight.c` |

`make units` splits the whole 8,388,608-byte ROM into 21,133 units. `make rom-units` links the split and `make rom-c` overlays every compiled C unit. Both produce a byte-identical ROM.

See `docs/evidence.md` for how the compiler was chosen and the addresses of the
globals.

## Commands

```sh
make setup      # identify, survey, match libraries, build the unit map
make units      # rebuild config/units.json from the current sources
make rom-units  # link the complete split, require byte-identity
make rom-c      # link the split + compiled C units, require byte-identity
make rom        # plain `.incbin` baseline
make check      # recompile every unit in config/functions.json, require bytes
make progress
make census     # count validated Thumb/ARM function starts (needs capstone)
make lift       # generate C and compare behavior with the ROM
make lift-match # run the original byte-matching lifter
```

### Automatic lifting

`make lift` follows reachable Thumb instructions to generate C for branches,
loops, returns, direct calls, and guarded switch tables. It also handles
fixed-size stack locals whose addresses are used by the function or passed to
ROM callees. It compiles the C with agbcc and executes it alongside the original
functions using Unicorn. The comparison checks return values, ordered RAM
accesses, direct calls, and preservation of the stack pointer and callee-saved
registers. For address-taken locals, the verifier instruments the compiled
function to locate its frame and compares accesses and call arguments by offset
within that frame.
The verifier places the stack in a separate mapping to distinguish stack
overruns from valid accesses to GBA work RAM.

```sh
python3 -m venv toolchain/venv
toolchain/venv/bin/pip install 'capstone>=5,<6' 'unicorn>=2.1,<3'
make lift PYTHON=toolchain/venv/bin/python
```

Read `build/lift_equiv/report.json` for the C filename, test status, and branch
coverage at each candidate address. `verified` requires at least four distinct
successful comparisons and coverage of every conditional and switch edge in
the lifted function. `partial` indicates some successful comparisons,
`unexercised` indicates that none finished, and `inconclusive` means the
compiled C exceeded the instruction budget even after a retry. These results
apply to sampled inputs. The memory model includes work RAM and the canonical
palette RAM, VRAM, and OAM ranges. It models display RAM reads and aligned
halfword and word writes. MMIO, mirrored memory, display RAM byte writes,
calls into runtime code outside ROM, and reads outside the live stack can
prevent a comparison from finishing. Candidate discovery uses
Thumb prologue and BL patterns, which can also occur in ROM data. Entries
marked `recognized-caller` are referenced by a registered C unit or by a
behavior-verified lift.

Use `LIFT_ARGS='--only 0x080001C0 --byte-match'` for a focused run with an optional
byte comparison, or `LIFT_ARGS=--emit-only` to generate drafts without Unicorn.
`--cases-json PATH` adds explicit test cases. The file maps function addresses
to lists of cases, each with four `args`, an optional `fill` of `0`, `1`, `255`,
`"pointers"`, `"halfword-1"`, `"word-1"`, or `"word-2"`, and an optional
`memory` map from modeled RAM addresses to hex bytes. A case for a function
accepting a pointer in `r0` can use
`{"args":["0x02001000",0,0,0],"memory":{"0x02001000":"01000000"}}`.

Use the report and its C files when reviewing behavioral lifts. The matching
pipeline still uses the manifest in `config/functions.json`. `make lift-match`
runs the original `tools/batch_lift.py`, which writes byte-identical units to
`src/generated/` and registers them for `make rom-c`.

## Layout

```
baserom.gba            the user-supplied ROM (never committed)
config/compiler.json   agbcc + binutils paths
config/functions.json  verified C units
config/library.json    relocation-aware libc/libgcc matches
config/census.json     validated function-start count (denominator)
config/units.json      generated byte-covering unit map
config/discovered.json survey output (candidates, not truth)
asm/rom.s              `.incbin "baserom.gba"` baseline
src/libc, src/game     decompiled C
src/generated          byte-verified lifts
include/               gba.h, globals.h
tools/                 kickoff scripts
toolchain/             agbcc + arm-none-eabi binutils
```

The ROM overlay follows the [gba-decomp-kickoff](../gba-decomp-kickoff)
matching procedure. The behavioral lifter uses reachable-block discovery and
differential verification inspired by the [PES 6 lifter](https://github.com/Subarasheese/pes6decomp/blob/main/tools/lift.py)
and the [Dreamcast Kickoff equivalence pipeline](https://github.com/consolesplayingconsoles/dc-decomp-kickoff/blob/main/docs/equivalent-pipeline.md).
