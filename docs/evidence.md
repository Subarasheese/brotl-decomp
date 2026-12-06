# Evidence

ROM: `Bruce Lee - Return of the Legend (USA).gba` (8 MiB, `BRUCE LEE`, `ALEE`,
maker `7D`, version 0, entry `0x08000000` -> `0x080000C0`).

## Compiler: agbcc (GCC 2.9-arm-000512)

`tools/identify_compiler.py` extracts each compiler's `libc.a`/`libgcc.a` and
searches the ROM for exact member bodies. With `agbcc` installed:

```
memcpy.o        libc.a     96 B  0x080251C4
memset.o        libc.a     84 B  0x08025224
_call_via_rX.o  libgcc.a   60 B  0x08024CEC
```

`gcc2.96` (Camelot) scored zero on the same test. Compiling the game units with
`gcc2.96` also diverges from the ROM (different prologue/indexing for
`func_0801EFD0` and `queue_push`), while `agbcc` reproduces them byte for byte.

The decomp.me `gcc2.96` artifact is 32-bit Linux; the original Camelot release
is Windows-only. Neither applies here: `agbcc` is native Linux, so **wibo was
not used**.

## Flags

* libc units (`memcpy`, `memset`): `agbcc -O2`, no `-mthumb-interwork`
  (epilogue `pop {pc}`).
* game units: `agbcc -mthumb-interwork -O2` (epilogue `pop {r1}; bx r1`).

## Verified units

| unit | address | size | flags |
|------|---------|------|-------|
| `memcpy` | `0x080251C4` | 94 | `-O2` |
| `memset` | `0x08025224` | 82 | `-O2` |
| `func_08001514` | `0x08001514` | 48 | `-mthumb-interwork -O2` |
| `func_08001544` | `0x08001544` | 12 | `-ffixed-r0 -O2` |
| `func_08001568` | `0x08001568` | 50 | `-mthumb-interwork -O2` |
| `func_0801EFD0` | `0x0801EFD0` | 56 | `-mthumb-interwork -O2` |
| `queue_push` (`func_0801F008`) | `0x0801F008` | 46 | `-mthumb-interwork -O2` |
| `func_08001550` | `0x08001550` | 24 | `-O2` |
| `func_0800159C` | `0x0800159C` | 34 | `-mthumb-interwork -O2` |
| `func_080015C0` | `0x080015C0` | 12 | `-mthumb-interwork -O2` |
| `func_080015CC` | `0x080015CC` | 6 | `-O2` |
| `func_080015D4` | `0x080015D4` | 24 | `-mthumb-interwork -O2` |
| `func_080015EC` | `0x080015EC` | 22 | `-mthumb-interwork -O2` |
| `func_08001604` | `0x08001604` | 16 | `-O2` |

Sizes exclude inter-function alignment padding (`queue_push` ends at `0x0801F036`,
`func_0801F008` unit is 46 bytes; `0x0801F036-0x0801F037` is padding).
`func_08001514` scans `KEYINPUT` (`0x04000130`) and writes current/new keys to
`0x0200015C`/`0x02000160`; `func_08001544` clears the new-key word and only
matches with `-ffixed-r0` (zero in `r1`, pointer in `r2`); `func_08001568`
returns `max(|dx|,|dy|) + min(|dx|,|dy|)/2` with a branchless absolute value. The
`0x080015xx-0x080016xx` group is a Q8 fixed-point math library:
`func_08001550` computes `(dx² + dy²) << 8`, `func_0800159C` calls the square-root
helper at `0x08024838` and returns `(u16)result << 8`, and `func_08001604`
computes `(s16)((a*b) >> 8)`. The helpers at `0x08000236` and `0x08024838` are
veneer/thunk targets pinned in `config/functions.json`; they are not C units yet.

`func_080008B0` clears two word arrays and returns its input pointer. The caller
stores `r0` immediately after the call at `0x080014A6`. `func_080009C8` ends
with the return at `0x080009DC`, giving a 22-byte unit. The zero halfword at
`0x080009DE` is alignment padding.

`func_0800B25C` uses volatile byte access to reproduce the separate loop and
newline reads. `func_080094AC` writes the DMA3 registers at `0x040000D4`
through `0x040000DC` and reads the control register back.

## Library matches

`tools/map_libraries.py` matched 8 `libc.a`/`libgcc.a` members. The two C units
`memcpy` and `memset` supersede their archive matches, leaving 6 library units:

| member | address | size | score |
|--------|---------|------|-------|
| `mlock.o` | `0x08000DC4` | 8 | 8 |
| `errno.o` | `0x0800B3DC` | 12 | 8 |
| `fscanf.o` | `0x0801EE9C` | 20 | 16 |
| `_call_via_rX.o` | `0x08024CEC` | 60 | 60 |
| `_udivdi3.o` | `0x08024D28` | 984 | 904 |
| `_umodsi3.o` | `0x08025100` | 192 | 188 |

The short libc members have low scores and are kept only as labelled library
units; they are not treated as proven C. See `config/library.json`.

## Function census

`config/census.json` counts 1,771 function starts. The ARM and Thumb scans look
for returns within 2 KiB of candidate prologues and BL targets. The census also
includes verified C starts and excludes any starts inside registered C and
library units. `make progress` uses this function census to report 163/1,771
verified C functions (9.20%).

## Complete split

`make units` covers all 8,388,608 bytes with 21,133 units. The split includes
163 C units (2,978 B), 6 library members (1,276 B), 7,813 candidate code blobs,
and 13,151 data gaps. `make rom-units` links the split and `make rom-c` overlays
the compiled C units. Both produce a byte-identical copy of `baserom.gba`.

## Globals and callees

* `count` = `0x02000130`
* `table[32]` = `0x020056F0`
* `func_08024CEC` = `0x08024CEC` (`_call_via_rX`, Thumb)
* `func_08025518` = `0x08025518` (Thumb, `noreturn`)
* `func_08000236` = `0x08000236` (Thumb veneer: `ldr r2,[pc,#0x30]; bx r2`, jumps
  into IWRAM at `0x03000B0C`)
* `func_08024838` = `0x08024838` (Thumb, called by `func_0800159C`)

`func_0801EFD0` drains the queue (`while (count > 0) func_08024CEC(table[--count])`)
then tail-calls the noreturn `func_08025518`. `queue_push` rejects `count > 31`.

## ROM notes

* `GAX ENGINE V2.35 Jun 17 2002` is Shin'en's sound engine string, not the game
  compiler.
* The C runtime uses DMA3 to copy `0x1048` bytes from `0x087C2520` to `0x03000000`,
  followed by `0x154` bytes from `0x087C3568` to `0x02000000`. The first block
  contains ARM routines reached through Thumb veneers. The loader instructions are
  at `0x080000E4`–`0x08000134`.
* Code is mixed ARM/Thumb; `asm/rom.s` keeps the whole image intact while units
  are decompiled.
