#ifndef PORT_GBA_RUNTIME_H
#define PORT_GBA_RUNTIME_H

/* Platform layer for the native PC port: memory map, hardware registers,
 * BIOS services, and PPU. The game code itself is native C (port/gen). */

#include <stdint.h>
#include <stddef.h>
#include "port_game.h"

#define GBA_EWRAM_BASE  0x02000000u
#define GBA_EWRAM_SIZE  0x00040000u
#define GBA_IWRAM_BASE  0x03000000u
#define GBA_IWRAM_SIZE  0x00008000u
#define GBA_MMIO_BASE   0x04000000u
#define GBA_MMIO_SIZE   0x00000400u
#define GBA_PAL_BASE    0x05000000u
#define GBA_PAL_SIZE    0x00000400u
#define GBA_VRAM_BASE   0x06000000u
#define GBA_VRAM_SIZE   0x00018000u
#define GBA_OAM_BASE    0x07000000u
#define GBA_OAM_SIZE    0x00000400u
#define GBA_ROM_BASE    0x08000000u
#define GBA_ROM_MAX     0x02000000u
#define GBA_FRAME_BASE  0x0F000000u
#define GBA_FRAME_SIZE  0x00100000u

#define GBA_SCREEN_W    240
#define GBA_SCREEN_H    160

/* Host views of the GBA regions, mapped at their native GBA addresses. */
extern uint8_t *g_ewram;
extern uint8_t *g_iwram;
extern uint8_t *g_mmio;
extern uint8_t *g_pal;
extern uint8_t *g_vram;
extern uint8_t *g_oam;
extern uint8_t *g_rom;
extern uint32_t g_rom_size;

uint8_t  gba_r8(uint32_t addr);
uint16_t gba_r16(uint32_t addr);
uint32_t gba_r32(uint32_t addr);

int  gba_runtime_init(const char *rom_path);
void gba_runtime_shutdown(void);
void gba_set_keyinput(uint16_t mask_active_low);

/* Implemented by the SDL3 + OpenGL platform frontend. */
void platform_on_vblank(void);
int  platform_should_quit(void);

/* GBA PPU -> 240x160 RGBA8888 framebuffer. */
void gba_ppu_render(uint32_t *rgba_out);

/* Native GAX/DirectSound audio extraction (returns stereo S16 samples for current VBlank). */
int gba_audio_sample_rate(void);
int gba_audio_get_frame(int16_t *stereo_s16_out, int max_frames);

/* Native game entry point (decompiled AgbMain, 0x0801E6B4). */
unsigned int func_0801E6B4(unsigned int r0, unsigned int r1, unsigned int r2, unsigned int r3);

#endif
