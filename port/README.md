# Bruce Lee: Return of the Legend — Native PC Port (SDL3 + OpenGL)

Native x86_64 PC port of the decompiled game code — **no CPU emulation**. Following the same philosophy as OpenRAC, the decompiled C functions compile natively via host GCC/Clang while a Platform Abstraction Layer (`port/`) replaces GBA hardware registers, BIOS services, and video/input I/O with SDL3 + OpenGL.

## Architecture
- **`port/tools/gen_port.py`**: Generates native C translation units (`port/gen/*.c`) and the indirect/virtual function dispatch table (`port/gen/port_dispatch.c`) from the decompiled/lifted game functions (1,369 native functions, 0 stubs).
- **`port/gba_runtime.c` / `gba_runtime.h` / `port_game.h`**: Maps GBA memory regions at their native 32-bit addresses (`EWRAM`, `IWRAM`, `MMIO`, `PAL`, `VRAM`, `OAM`, `ROM`, and a 32-bit local frame arena), handles DMA0–3, provides native C implementations of all GBA BIOS SWIs (`VBlankIntrWait`, `CpuSet`/`CpuFastSet`, `LZ77`, `RL`, `BgAffineSet`, `Div`, `Sqrt`, `SoundBias`), and loads user-supplied `baserom.gba` assets at startup.
- **`port/gba_ppu.c`**: Native GBA 240×160 RGBA8888 renderer (Modes 0–5, regular/affine BGs, OAM sprites, brightness fade).
- **`port/platform_sdl3_gl.c`**: SDL3 + OpenGL windowing, aspect-preserving `GL_NEAREST` textured quad presentation, 60 FPS frame pacing, keyboard input, and `--headless-frames` / `--screenshot` testing mode.

## Build & Run
```sh
# 1. Generate native C sources (requires baserom.gba + build/lift_equiv/)
python3 port/tools/gen_port.py

# 2. Build with CMake + Ninja (requires SDL3 and OpenGL)
cmake -S port -B build/native -G Ninja
ninja -C build/native

# 3. Run natively
./build/native/bruce_lee_native --rom baserom.gba

# Optional: headless smoke test + PPM screenshot
./build/native/bruce_lee_native --rom baserom.gba --headless-frames 120 --screenshot build/native/boot.ppm
```

## Controls
- **Keyboard**:
  - **D-Pad**: Arrow keys or `W`/`A`/`S`/`D`
  - **A / B**: `Z`/`J` and `X`/`K`
  - **L / R**: `Q`/`Left Shift` and `E`/`Right Shift`
  - **Start / Select**: `Enter` and `Backspace`/`Tab`
  - **Quit**: `Esc`
- **Gamepad / XInput (SDL3 Gamepad, hotplug supported)**:
  - **D-Pad**: D-Pad or Left Stick
  - **A / B**: `A` (South) and `B` (East) / `X` (West)
  - **L / R**: Left/Right Bumpers or Left/Right Triggers
  - **Start / Select**: Start and Back/Select
