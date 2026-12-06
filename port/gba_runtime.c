#define _GNU_SOURCE
#include "gba_runtime.h"
#include "boss_player.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

uint8_t *g_ewram = NULL;
uint8_t *g_iwram = NULL;
uint8_t *g_mmio  = NULL;
uint8_t *g_pal   = NULL;
uint8_t *g_vram  = NULL;
uint8_t *g_oam   = NULL;
uint8_t *g_rom   = NULL;
uint32_t g_rom_size = 0;

uint32_t g_gba_frame_sp = GBA_FRAME_BASE + GBA_FRAME_SIZE;

static uint8_t *g_frame_arena = NULL;
static uint16_t g_keyinput = 0x03FFu; /* all released (active-low) */
static int      g_in_vblank_irq = 0;
static int      g_in_vcount_irq = 0;
static uint16_t g_tm0_reload = 0u;
static uint32_t g_last_dma1_sad = 0u;
static uint32_t g_last_dma2_sad = 0u;
static uint32_t g_dma1_cur = 0u;
static uint32_t g_dma2_cur = 0u;
static uint16_t g_dma1_ctl_prev = 0u;
static uint16_t g_dma2_ctl_prev = 0u;

/* GBA EEPROM save memory (up to 8 KB, persisted to bruce_lee.sav) */
#define GBA_EEPROM_SIZE 8192u
static uint8_t  g_eeprom[GBA_EEPROM_SIZE];
static uint32_t g_eeprom_read_addr = 0u;
static const char *g_eeprom_path = "bruce_lee.sav";

static void eeprom_load(void)
{
    memset(g_eeprom, 0xFF, sizeof(g_eeprom));
    FILE *f = fopen(g_eeprom_path, "rb");
    if (f) {
        size_t n = fread(g_eeprom, 1, sizeof(g_eeprom), f);
        (void)n;
        fclose(f);
    }
}

static void eeprom_save(void)
{
    FILE *f = fopen(g_eeprom_path, "wb");
    if (f) {
        fwrite(g_eeprom, 1, sizeof(g_eeprom), f);
        fclose(f);
    }
}

static void eeprom_dma_write(uint32_t src, uint32_t count)
{
    if (count < 9u) return;
    uint32_t b0 = gba_r16(src) & 1u;
    uint32_t b1 = gba_r16(src + 2u) & 1u;
    uint32_t op = (b0 << 1) | b1;
    if (op == 3u) {
        /* Read request: 2-bit op (11) + addr_bits (6 or 14) + 1 stop bit */
        uint32_t addr_bits = (count >= 17u) ? 14u : 6u;
        uint32_t blk = 0u;
        for (uint32_t i = 0; i < addr_bits; i++) {
            blk = (blk << 1) | (gba_r16(src + (2u + i) * 2u) & 1u);
        }
        g_eeprom_read_addr = blk & 0x3FFu;
    } else if (op == 2u && count >= 73u) {
        /* Write request: 2-bit op (10) + addr_bits (6 or 14) + 64 data bits + 1 stop bit */
        uint32_t addr_bits = (count >= 81u) ? 14u : 6u;
        uint32_t blk = 0u;
        for (uint32_t i = 0; i < addr_bits; i++) {
            blk = (blk << 1) | (gba_r16(src + (2u + i) * 2u) & 1u);
        }
        uint32_t off = (blk & 0x3FFu) * 8u;
        for (uint32_t byte_i = 0; byte_i < 8u; byte_i++) {
            uint8_t val = 0u;
            for (uint32_t bit = 0; bit < 8u; bit++) {
                uint32_t idx = 2u + addr_bits + byte_i * 8u + bit;
                val = (uint8_t)((val << 1) | (gba_r16(src + idx * 2u) & 1u));
            }
            g_eeprom[off + byte_i] = val;
        }
        eeprom_save();
    }
}

static void eeprom_dma_read(uint32_t dst, uint32_t count)
{
    uint32_t off = (g_eeprom_read_addr & 0x3FFu) * 8u;
    for (uint32_t i = 0; i < count; i++) {
        uint16_t bit = 0u;
        if (i >= 4u && i < 68u) {
            uint32_t bi = i - 4u;
            bit = (uint16_t)((g_eeprom[off + (bi >> 3)] >> (7u - (bi & 7u))) & 1u);
        }
        gba_w16(dst + i * 2u, bit);
    }
}

static uint8_t *map_fixed(uint32_t addr, size_t size, int prot)
{
    size_t aligned = (size + 0xFFFu) & ~(size_t)0xFFFu;
    void *p = mmap((void *)(uintptr_t)addr, aligned, prot,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED) {
        p = mmap((void *)(uintptr_t)addr, aligned, prot,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }
    if (p == MAP_FAILED || (uintptr_t)p != (uintptr_t)addr) {
        fprintf(stderr, "[native-port] mmap failed for 0x%08X (size 0x%zX)\n", addr, aligned);
        return NULL;
    }
    return (uint8_t *)p;
}

void gba_set_keyinput(uint16_t mask_active_low)
{
    g_keyinput = mask_active_low & 0x03FFu;
    if (g_mmio) {
        g_mmio[0x130] = (uint8_t)(g_keyinput & 0xFFu);
        g_mmio[0x131] = (uint8_t)((g_keyinput >> 8) & 0xFFu);
    }
}

static uint8_t *resolve_ptr(uint32_t addr, uint32_t *avail, int is_write)
{
    uint32_t region = addr >> 24;
    uint32_t off;
    switch (region) {
    case 0x02:
        off = addr & (GBA_EWRAM_SIZE - 1u);
        *avail = GBA_EWRAM_SIZE - off;
        return g_ewram + off;
    case 0x03:
        off = addr & (GBA_IWRAM_SIZE - 1u);
        *avail = GBA_IWRAM_SIZE - off;
        return g_iwram + off;
    case 0x04:
        off = addr & 0x00FFFFFFu;
        if (off < GBA_MMIO_SIZE) {
            *avail = GBA_MMIO_SIZE - off;
            return g_mmio + off;
        }
        return NULL;
    case 0x05:
        off = addr & (GBA_PAL_SIZE - 1u);
        *avail = GBA_PAL_SIZE - off;
        return g_pal + off;
    case 0x06:
        off = addr & 0x0001FFFFu;
        if (off >= GBA_VRAM_SIZE) off -= 0x8000u;
        *avail = GBA_VRAM_SIZE - off;
        return g_vram + off;
    case 0x07:
        off = addr & (GBA_OAM_SIZE - 1u);
        *avail = GBA_OAM_SIZE - off;
        return g_oam + off;
    case 0x08:
    case 0x09:
    case 0x0A:
    case 0x0B:
    case 0x0C:
    case 0x0D:
        if (is_write || !g_rom) return NULL;
        off = addr & 0x01FFFFFFu;
        if (off < g_rom_size) {
            *avail = g_rom_size - off;
            return g_rom + off;
        }
        return NULL;
    case 0x0F:
        off = addr - GBA_FRAME_BASE;
        if (off < GBA_FRAME_SIZE) {
            *avail = GBA_FRAME_SIZE - off;
            return g_frame_arena + off;
        }
        return NULL;
    default:
        return NULL;
    }
}

uint8_t gba_r8(uint32_t addr)
{
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 0);
    return (p && avail >= 1u) ? p[0] : 0u;
}

int8_t gba_rs8(uint32_t addr)
{
    return (int8_t)gba_r8(addr);
}

uint16_t gba_r16(uint32_t addr)
{
    if ((addr >> 24) == 0x0Du) return 1u; /* EEPROM ready */
    addr &= ~1u;
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 0);
    if (!p || avail < 2u) return 0u;
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

int16_t gba_rs16(uint32_t addr)
{
    return (int16_t)gba_r16(addr);
}

uint32_t gba_r32(uint32_t addr)
{
    uint32_t rot = (addr & 3u) * 8u;
    addr &= ~3u;
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 0);
    if (!p || avail < 4u) return 0u;
    uint32_t v = (uint32_t)p[0] | ((uint32_t)p[1] << 8)
               | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
    return rot ? ((v >> rot) | (v << (32u - rot))) : v;
}

static void gba_dma_trigger(int ch)
{
    uint32_t base = 0xB0u + (uint32_t)ch * 12u;
    uint32_t sad = (uint32_t)g_mmio[base] | ((uint32_t)g_mmio[base + 1] << 8)
                 | ((uint32_t)g_mmio[base + 2] << 16) | ((uint32_t)g_mmio[base + 3] << 24);
    uint32_t dad = (uint32_t)g_mmio[base + 4] | ((uint32_t)g_mmio[base + 5] << 8)
                 | ((uint32_t)g_mmio[base + 6] << 16) | ((uint32_t)g_mmio[base + 7] << 24);
    uint16_t cnt = (uint16_t)(g_mmio[base + 8] | (g_mmio[base + 9] << 8));
    uint16_t ctl = (uint16_t)(g_mmio[base + 10] | (g_mmio[base + 11] << 8));

    if (!(ctl & 0x8000u)) return;
    uint32_t timing = (ctl >> 12) & 3u;
    if (timing != 0u) return;

    uint32_t count = cnt ? cnt : (ch == 3 ? 0x10000u : 0x4000u);
    int word32 = (ctl & 0x0400u) != 0;
    int step = word32 ? 4 : 2;
    uint32_t dst_mode = (ctl >> 5) & 3u;
    uint32_t src_mode = (ctl >> 7) & 3u;
    int32_t dst_inc = (dst_mode == 0 || dst_mode == 3) ? step : (dst_mode == 1 ? -step : 0);
    int32_t src_inc = (src_mode == 0) ? step : (src_mode == 1 ? -step : 0);

    uint32_t s = sad & ~(uint32_t)(step - 1);
    uint32_t d = dad & ~(uint32_t)(step - 1);
    if (ch == 3 && !word32 && (d >> 24) == 0x0Du) {
        eeprom_dma_write(s, count);
    } else if (ch == 3 && !word32 && (s >> 24) == 0x0Du) {
        eeprom_dma_read(d, count);
    } else {
        for (uint32_t i = 0; i < count; i++) {
            if (word32) gba_w32(d, gba_r32(s));
            else        gba_w16(d, gba_r16(s));
            s = (uint32_t)((int32_t)s + src_inc);
            d = (uint32_t)((int32_t)d + dst_inc);
        }
    }

    ctl &= (uint16_t)~0x8000u;
    g_mmio[base + 10] = (uint8_t)(ctl & 0xFFu);
    g_mmio[base + 11] = (uint8_t)(ctl >> 8);
}

static void gba_mmio_post_write(uint32_t off, uint32_t size)
{
    /* Capture Timer 0 reload value for DirectSound sample rate */
    if (off <= 0x101u && off + size > 0x100u) {
        uint16_t v = (uint16_t)(g_mmio[0x100] | ((uint16_t)g_mmio[0x101] << 8));
        if (v != 0u) g_tm0_reload = v;
    }
    /* Capture DMA1/DMA2 FIFO source addresses and latch internal cursors on enable */
    if (off <= 0xBFu && off + size > 0xBCu) {
        g_last_dma1_sad = (uint32_t)g_mmio[0xBC] | ((uint32_t)g_mmio[0xBD] << 8)
                        | ((uint32_t)g_mmio[0xBE] << 16) | ((uint32_t)g_mmio[0xBF] << 24);
        g_dma1_cur = g_last_dma1_sad;
    }
    if (off <= 0xCBu && off + size > 0xC8u) {
        g_last_dma2_sad = (uint32_t)g_mmio[0xC8] | ((uint32_t)g_mmio[0xC9] << 8)
                        | ((uint32_t)g_mmio[0xCA] << 16) | ((uint32_t)g_mmio[0xCB] << 24);
        g_dma2_cur = g_last_dma2_sad;
    }
    if (off <= 0xC7u && off + size > 0xC6u) {
        uint16_t ctl = (uint16_t)(g_mmio[0xC6] | ((uint16_t)g_mmio[0xC7] << 8));
        if ((ctl & 0x8000u) && !(g_dma1_ctl_prev & 0x8000u)) {
            g_dma1_cur = g_last_dma1_sad;
        }
        g_dma1_ctl_prev = ctl;
    }
    if (off <= 0xD3u && off + size > 0xD2u) {
        uint16_t ctl = (uint16_t)(g_mmio[0xD2] | ((uint16_t)g_mmio[0xD3] << 8));
        if ((ctl & 0x8000u) && !(g_dma2_ctl_prev & 0x8000u)) {
            g_dma2_cur = g_last_dma2_sad;
        }
        g_dma2_ctl_prev = ctl;
    }
    for (int ch = 0; ch < 4; ch++) {
        uint32_t ctl_off = 0xBAu + (uint32_t)ch * 12u;
        if (off <= ctl_off + 1u && off + size > ctl_off) {
            gba_dma_trigger(ch);
        }
    }
}

void gba_w8(uint32_t addr, uint8_t val)
{
    uint32_t region = addr >> 24;
    if (region == 0x05 || region == 0x06) {
        gba_w16(addr & ~1u, (uint16_t)val | ((uint16_t)val << 8));
        return;
    }
    if (region == 0x07) return;
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 1);
    if (!p || avail < 1u) return;
    p[0] = val;
    if (region == 0x04) gba_mmio_post_write(addr & 0x00FFFFFFu, 1u);
}

void gba_w16(uint32_t addr, uint16_t val)
{
    addr &= ~1u;
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 1);
    if (!p || avail < 2u) return;
    p[0] = (uint8_t)(val & 0xFFu);
    p[1] = (uint8_t)(val >> 8);
    if ((addr >> 24) == 0x04) gba_mmio_post_write(addr & 0x00FFFFFFu, 2u);
}

void gba_w32(uint32_t addr, uint32_t val)
{
    addr &= ~3u;
    uint32_t avail = 0;
    uint8_t *p = resolve_ptr(addr, &avail, 1);
    if (!p || avail < 4u) return;
    p[0] = (uint8_t)(val & 0xFFu);
    p[1] = (uint8_t)((val >> 8) & 0xFFu);
    p[2] = (uint8_t)((val >> 16) & 0xFFu);
    p[3] = (uint8_t)((val >> 24) & 0xFFu);
    if ((addr >> 24) == 0x04) gba_mmio_post_write(addr & 0x00FFFFFFu, 4u);
}

/* --- Native C implementations of IWRAM-relocated GAX mixers & FX allocator --- */

static void native_gax_mix_4ch(uint32_t base)
{
    /* Matches 0x08024644 (gax_mix_4ch): add lr, pc, #0x8c at base+8 => params = base + 0x9C */
    uint32_t params = base + 0x9Cu;
    uint32_t r0 = gba_r32(params + 0u);
    uint32_t r1 = gba_r32(params + 4u);
    uint32_t r2 = gba_r32(params + 8u);
    uint32_t r3 = gba_r32(params + 12u);
    uint32_t r4 = gba_r32(params + 16u);
    uint32_t r5 = gba_r32(params + 20u);
    uint32_t r6 = gba_r32(params + 24u);
    uint32_t r7 = gba_r32(params + 28u);
    uint32_t r8 = gba_r32(params + 32u);
    uint32_t r9 = gba_r32(params + 36u);
    uint32_t r10 = gba_r32(params + 40u);

    uint32_t vol0 = gba_r32(base + 0x18u) & 0xFFu;
    uint32_t vol1 = gba_r32(base + 0x28u) & 0xFFu;
    uint32_t vol2 = gba_r32(base + 0x38u) & 0xFFu;
    uint32_t vol3 = gba_r32(base + 0x48u) & 0xFFu;

    while ((int32_t)r9 < (int32_t)r10) {
        int32_t acc = (int32_t)vol0 * (int32_t)gba_rs8(r0 + (uint32_t)((int32_t)r1 >> 11));
        int32_t i2 = (int32_t)r2 >> 11;
        if (i2 != 0) acc += (int32_t)vol1 * (int32_t)gba_rs8(r0 + (uint32_t)i2);
        int32_t i3 = (int32_t)r3 >> 11;
        if (i3 != 0) acc += (int32_t)vol2 * (int32_t)gba_rs8(r0 + (uint32_t)i3);
        int32_t i4 = (int32_t)r4 >> 11;
        if (i4 != 0) acc += (int32_t)vol3 * (int32_t)gba_rs8(r0 + (uint32_t)i4);
        acc >>= 8;
        if (acc < -127) acc = -128;
        if (acc > 127)  acc = 127;
        gba_w8(r9++, (uint8_t)(int8_t)acc);
        r1 += r5; r2 += r6; r3 += r7; r4 += r8;
    }
    gba_w32(params + 4u, r1);
    gba_w32(params + 8u, r2);
    gba_w32(params + 12u, r3);
    gba_w32(params + 16u, r4);
}

static void native_gax_mix_2ch(uint32_t base)
{
    /* Matches 0x08024750 (gax_mix_2ch): 2-channel mixer with clamp LUT */
    uint32_t params = base + 0x60u;
    uint32_t r0  = gba_r32(params + 0u);
    uint32_t r1  = gba_r32(params + 4u);
    uint32_t r2  = gba_r32(params + 8u);
    uint32_t r3  = gba_r32(params + 12u);
    uint32_t r4  = gba_r32(params + 16u);
    uint32_t r5  = gba_r32(params + 20u);
    uint32_t r6  = gba_r32(params + 24u);
    uint32_t r9  = gba_r32(params + 28u);
    uint32_t r10 = gba_r32(params + 32u);
    uint32_t lr  = gba_r32(params + 36u);

    while ((int32_t)r9 < (int32_t)r10) {
        int32_t acc = (int32_t)r3 * (int32_t)gba_rs8(r0 + (uint32_t)((int32_t)r1 >> 11));
        int32_t i2 = (int32_t)r2 >> 11;
        if (i2 != 0) acc += (int32_t)r4 * (int32_t)gba_rs8(r0 + (uint32_t)i2);
        gba_w8(r9++, gba_r8(lr + (uint32_t)(acc >> 8)));
        r1 += r5; r2 += r6;
    }
    gba_w32(params + 4u, r1);
    gba_w32(params + 8u, r2);
}

static void native_gax_mix_channel_arm(uint32_t base, uint32_t ch)
{
    /* Matches 0x080244F8 (gax_mix_channel_arm), honoring self-modified add/sub (0xE082/0xE042) */
    uint32_t src      = gba_r32(ch + 0x00u);
    uint32_t dst_base = gba_r32(ch + 0x04u);
    int32_t  pos      = (int32_t)gba_r32(ch + 0x08u);
    int32_t  end_pos  = (int32_t)gba_r32(ch + 0x0Cu);
    uint32_t dst_end  = dst_base + (gba_r32(ch + 0x10u) << 1);
    uint32_t dst      = dst_base + (gba_r32(ch + 0x14u) << 1);
    int32_t  vol      = (int32_t)gba_r32(ch + 0x18u);
    int32_t  step     = (int32_t)gba_r32(ch + 0x1Cu);
    uint32_t mode     = gba_r32(ch + 0x20u);
    int32_t  loop_len = (int32_t)gba_r32(ch + 0x24u);

    if (mode == 0u) {
        int rev = (gba_r16(base + 0x5Eu) == 0xE042u);
        if ((int32_t)dst < (int32_t)dst_end) {
            for (;;) {
                if (rev ? (pos <= end_pos) : (pos >= end_pos)) {
                    if (loop_len == 0) break;
                    pos -= loop_len;
                }
                int32_t s = ((int32_t)gba_rs8(src + (uint32_t)(pos >> 11)) * vol) >> 8;
                gba_w16(dst, (uint16_t)(int16_t)s);
                dst += 2u;
                pos = rev ? (pos - step) : (pos + step);
                if ((int32_t)dst >= (int32_t)dst_end) break;
            }
        }
    } else if (mode == 1u) {
        int rev = (gba_r16(base + 0x9Eu) == 0xE042u);
        if ((int32_t)dst < (int32_t)dst_end) {
            for (;;) {
                if (rev ? (pos <= end_pos) : (pos >= end_pos)) {
                    if (loop_len == 0) break;
                    pos -= loop_len;
                }
                int32_t s = (((int32_t)gba_rs8(src + (uint32_t)(pos >> 11)) * vol) >> 8)
                          + (int32_t)gba_rs16(dst);
                gba_w16(dst, (uint16_t)(int16_t)s);
                dst += 2u;
                pos = rev ? (pos - step) : (pos + step);
                if ((int32_t)dst >= (int32_t)dst_end) break;
            }
        }
    } else {
        /* Mode 2: 2-sample stereo-pair accumulate loop */
        while (pos < end_pos && (int32_t)dst < (int32_t)dst_end) {
            int32_t s = ((int32_t)gba_rs8(src + (uint32_t)(pos >> 11)) * vol) >> 8;
            uint32_t pair = ((uint32_t)(uint16_t)s << 16) | (uint16_t)s;
            gba_w32(dst, gba_r32(dst) + pair);
            dst += 4u;
            pos += step * 2;
        }
        if (pos > end_pos || (int32_t)dst > (int32_t)dst_end) {
            dst -= 2u;
            pos -= step;
        }
    }

    gba_w32(ch + 0x08u, (uint32_t)pos);
    gba_w32(ch + 0x14u, (dst - dst_base) >> 1);
}

static uint32_t native_gax_alloc_fx_channel(uint32_t fx_id)
{
    uint32_t ctx = gba_r32(0x02005784u);
    uint32_t best = 0u;
    if (fx_id <= 0xFFu) {
        int32_t best_prio = 0x7FFFFFFF;
        uint32_t player = gba_r32(ctx + 8u + gba_r32(ctx + 0x10u) * 4u);
        uint32_t mix = gba_r32(player);
        uint32_t fx_count = gba_r32(mix + 0x14u);
        uint32_t base_ch = gba_r32(gba_r32(mix) + 0x0Cu);
        uint32_t channels = gba_r32(mix + 8u);
        for (uint32_t i = 0; i < fx_count; i++) {
            uint32_t ch = gba_r32(channels + (base_ch + i) * 4u);
            int32_t prio = (int32_t)gba_r32(ch + 0x4Cu);
            if (prio <= best_prio) { best = i; best_prio = prio; }
        }
        uint32_t ch = gba_r32(channels + (base_ch + best) * 4u);
        gba_w8(ch + 0x24u, 8u);
        gba_w8(ch + 0x55u, 0u);
        gba_w8(ch + 0x19u, 0u);
        gba_w8(ch + 0x25u, (uint8_t)fx_id);
        gba_w32(ch + 0x4Cu, 0u);
        gba_w8(ch + 0x54u, 0xFFu);
        gba_w8(ctx + 0x7Cu + best, (uint8_t)fx_id);
    } else {
        uint32_t song = gba_r32(ctx + 4u);
        if (gba_r16(song + 0x0Eu) & 0x40u) {
            uint32_t player = gba_r32(ctx + 8u + gba_r32(ctx + 0x10u) * 4u);
            uint32_t mix = gba_r32(player);
            best = gba_r32(mix + 0x14u) - 1u;
            uint32_t base_ch = gba_r32(gba_r32(mix) + 0x0Cu);
            uint32_t ch = gba_r32(gba_r32(mix + 8u) + (base_ch + best) * 4u);
            gba_w32(ch + 0x7A4u, fx_id - 0x100u);
            gba_w32(ch + 0x7A8u, 0u);
            gba_w32(ch + 0x7ACu, 0u);
        }
    }
    return best;
}

int gba_audio_sample_rate(void)
{
    if (g_tm0_reload == 0u) return 15768;
    int period = 65536 - (int)g_tm0_reload;
    if (period <= 0) return 15768;
    int rate = 16777216 / period;
    if (rate < 4000 || rate > 65536) return 15768;
    return rate;
}

int gba_audio_get_frame(int16_t *stereo_s16_out, int max_frames)
{
    uint16_t soundcnt_x = gba_r16(0x04000084u);
    uint16_t soundcnt_h = gba_r16(0x04000082u);
    int rate = gba_audio_sample_rate();
    int frames = (int)((double)rate / 59.7275 + 0.5);
    if (frames > max_frames) frames = max_frames;
    if (frames <= 0) return 0;

    if (!(soundcnt_x & 0x0080u) || g_dma1_cur < 0x02000000u) {
        memset(stereo_s16_out, 0, (size_t)frames * 2u * sizeof(int16_t));
        return frames;
    }

    int stereo = (g_dma2_cur >= 0x02000000u) && ((soundcnt_h & 0x3000u) != 0u);
    uint32_t src_l = g_dma1_cur;
    uint32_t src_r = stereo ? g_dma2_cur : g_dma1_cur;
    int shift_a = (soundcnt_h & 0x0004u) ? 7 : 6; /* 100% vs 50% volume */
    int shift_b = (soundcnt_h & 0x0008u) ? 7 : 6;

    for (int i = 0; i < frames; i++) {
        int32_t l = (int32_t)gba_rs8(src_l + (uint32_t)i) << shift_a;
        int32_t r = (int32_t)gba_rs8(src_r + (uint32_t)i) << shift_b;
        stereo_s16_out[i * 2 + 0] = (int16_t)l;
        stereo_s16_out[i * 2 + 1] = (int16_t)r;
    }
    g_dma1_cur += (uint32_t)frames;
    if (stereo) g_dma2_cur += (uint32_t)frames;
    return frames;
}

/* --- Indirect / virtual / callback native function dispatch --- */

typedef uint32_t (*GbaFn4)(uint32_t, uint32_t, uint32_t, uint32_t);

uint32_t gba_call(uint32_t addr, uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3)
{
    uint32_t key = addr & ~1u;
    if (key == 0x0801E6B0u) return r0; /* Irq_DummyHandler */
    if (key == 0x08020834u) return native_gax_alloc_fx_channel(r0);
    if (key == 0x0800DD38u && boss_player_on_frame_tick(r0)) return 0u;
    if (key == 0x0800E064u && boss_player_process_input(r0)) return 0u;
    if (key == 0x08011308u) {
        uint32_t ret = 0u;
        if (boss_player_on_take_damage(r0, r1, &ret)) return ret;
    }
    if (key == 0u) return 0u;

    /* Intercept IWRAM-relocated GAX ARM mixers natively by their unique first ARM word */
    if ((key >> 24) == 0x03u && (key & 3u) == 0u) {
        uint32_t w0 = gba_r32(key);
        if (w0 == 0xE28F00C4u) { native_gax_mix_4ch(key); return 0u; }
        if (w0 == 0xE28F0080u) { native_gax_mix_2ch(key); return 0u; }
        if (w0 == 0xE92D0060u) return gba_call(0x08024310u, r0, r1, r2, r3);
        if (w0 == 0xE92D0FF0u) return gba_call(0x08024354u, r0, r1, r2, r3);
        if (w0 == 0xE92D01F0u) return gba_call(0x0802441Cu, r0, r1, r2, r3);
        if (w0 == 0xE92D0FF1u) { native_gax_mix_channel_arm(key, r0); return 0u; }
        if (w0 == 0xE92D0018u) return gba_call(0x08024630u, r0, r1, r2, r3);
    }

    uint32_t lo = 0u, hi = g_dispatch_count;
    while (lo < hi) {
        uint32_t mid = lo + ((hi - lo) >> 1);
        uint32_t cur = g_dispatch_table[mid].addr;
        if (cur == key) {
            GbaFn4 fn = (GbaFn4)g_dispatch_table[mid].fn;
            return fn(r0, r1, r2, r3);
        }
        if (cur < key) lo = mid + 1u;
        else           hi = mid;
    }
    return gba_missing(key, r0, r1, r2, r3);
}

uint32_t gba_missing(uint32_t addr, uint32_t r0, uint32_t r1, uint32_t r2, uint32_t r3)
{
    (void)r0; (void)r1; (void)r2; (void)r3;
    static uint32_t logged[64];
    static int logged_count = 0;
    for (int i = 0; i < logged_count; i++) {
        if (logged[i] == addr) return 0u;
    }
    if (logged_count < 64) logged[logged_count++] = addr;
    fprintf(stderr, "[native-port] stubbed unlifted call 0x%08X (r0=0x%08X r1=0x%08X)\n", addr, r0, r1);
    return 0u;
}

/* --- Native GBA BIOS SWIs --- */

void bios_soft_reset(void)
{
    fprintf(stderr, "[native-port] bios_soft_reset() called; exiting.\n");
    exit(0);
}

void bios_stop(void)
{
    platform_on_vblank();
}

void bios_vblank_wait(void)
{
    uint16_t ime = gba_r16(0x04000208u);
    uint16_t ie  = gba_r16(0x04000200u);
    /* Fire VCount IRQ 2 (GAX audio mixer) if enabled */
    if (!g_in_vcount_irq && (ime & 1u) && (ie & 0x0004u)) {
        uint32_t vcount_fn = gba_r32(0x03001018u);
        if (vcount_fn >= 0x08000000u || (vcount_fn >= 0x03000000u && vcount_fn < 0x03001010u)) {
            g_in_vcount_irq = 1;
            gba_call(vcount_fn, 0, 0, 0, 0);
            g_in_vcount_irq = 0;
        }
    }
    /* Fire VBlank IRQ 0 (FramePacer + GAX buffer swap) if enabled */
    if (!g_in_vblank_irq && (ime & 1u) && (ie & 1u)) {
        uint32_t handler = gba_r32(0x03001010u);
        if (handler >= 0x08000000u || (handler >= 0x03000000u && handler < 0x03001010u)) {
            g_in_vblank_irq = 1;
            gba_call(handler, 0, 0, 0, 0);
            g_in_vblank_irq = 0;
        }
    }
    platform_on_vblank();
    if (platform_should_quit()) {
        exit(0);
    }
}

unsigned int bios_div(int num, int den)
{
    if (den == 0) return 0u;
    if (num == INT32_MIN && den == -1) return (unsigned int)INT32_MIN;
    return (unsigned int)(num / den);
}

unsigned int bios_sqrt(unsigned int val)
{
    uint32_t res = 0u;
    uint32_t bit = 1u << 30;
    while (bit > val) bit >>= 2;
    while (bit != 0u) {
        if (val >= res + bit) {
            val -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

unsigned int bios_cpu_set(unsigned int src, unsigned int dst, unsigned int control, unsigned int fast)
{
    uint32_t count = control & 0x1FFFFFu;
    int fill = (control & 0x01000000u) != 0;
    int word32 = fast || ((control & 0x04000000u) != 0);
    if (fast) count = (count + 7u) & ~7u;
    if (word32) {
        uint32_t s = src & ~3u, d = dst & ~3u;
        uint32_t v = fill ? gba_r32(s) : 0u;
        for (uint32_t i = 0; i < count; i++) {
            gba_w32(d + i * 4u, fill ? v : gba_r32(s + i * 4u));
        }
    } else {
        uint32_t s = src & ~1u, d = dst & ~1u;
        uint16_t v = fill ? gba_r16(s) : 0u;
        for (uint32_t i = 0; i < count; i++) {
            gba_w16(d + i * 2u, fill ? v : gba_r16(s + i * 2u));
        }
    }
    return src;
}

void bios_bg_affine_set(unsigned int src, unsigned int dst, unsigned int count)
{
    for (uint32_t i = 0; i < count; i++) {
        int32_t orig_x = (int32_t)gba_r32(src + i * 20u + 0u);
        int32_t orig_y = (int32_t)gba_r32(src + i * 20u + 4u);
        int16_t disp_x = (int16_t)gba_r16(src + i * 20u + 8u);
        int16_t disp_y = (int16_t)gba_r16(src + i * 20u + 10u);
        int16_t sx     = (int16_t)gba_r16(src + i * 20u + 12u);
        int16_t sy     = (int16_t)gba_r16(src + i * 20u + 14u);
        uint16_t alpha = gba_r16(src + i * 20u + 16u);
        double rad = (double)(alpha >> 8) * (2.0 * 3.14159265358979323846 / 256.0);
        double c = cos(rad), s = sin(rad);
        int16_t pa = (int16_t)(c * sx);
        int16_t pb = (int16_t)(-s * sx);
        int16_t pc = (int16_t)(s * sy);
        int16_t pd = (int16_t)(c * sy);
        int32_t start_x = orig_x - (pa * disp_x + pb * disp_y);
        int32_t start_y = orig_y - (pc * disp_x + pd * disp_y);
        uint32_t d = dst + i * 16u;
        gba_w16(d + 0u, (uint16_t)pa);
        gba_w16(d + 2u, (uint16_t)pb);
        gba_w16(d + 4u, (uint16_t)pc);
        gba_w16(d + 6u, (uint16_t)pd);
        gba_w32(d + 8u, (uint32_t)start_x);
        gba_w32(d + 12u, (uint32_t)start_y);
    }
}

static void lz77_uncomp(uint32_t src, uint32_t dst, int vram16)
{
    uint32_t header = gba_r32(src);
    uint32_t out_len = header >> 8;
    uint32_t s = src + 4u;
    uint32_t written = 0u;
    uint8_t *tmp = (uint8_t *)malloc(out_len + 4u);
    if (!tmp) return;
    while (written < out_len) {
        uint8_t flags = gba_r8(s++);
        for (int b = 7; b >= 0 && written < out_len; b--) {
            if (flags & (1u << b)) {
                uint8_t b0 = gba_r8(s++);
                uint8_t b1 = gba_r8(s++);
                uint32_t len = ((uint32_t)(b0 >> 4)) + 3u;
                uint32_t disp = (((uint32_t)(b0 & 0x0Fu) << 8) | b1) + 1u;
                for (uint32_t k = 0; k < len && written < out_len; k++) {
                    tmp[written] = (disp <= written) ? tmp[written - disp] : 0u;
                    written++;
                }
            } else {
                tmp[written++] = gba_r8(s++);
            }
        }
    }
    if (vram16) {
        for (uint32_t i = 0; i + 1u < out_len; i += 2u) {
            gba_w16(dst + i, (uint16_t)(tmp[i] | ((uint16_t)tmp[i + 1u] << 8)));
        }
    } else {
        for (uint32_t i = 0; i < out_len; i++) gba_w8(dst + i, tmp[i]);
    }
    free(tmp);
}

void bios_lz77_wram(unsigned int src, unsigned int dst) { lz77_uncomp(src, dst, 0); }
void bios_lz77_vram(unsigned int src, unsigned int dst) { lz77_uncomp(src, dst, 1); }

static void rl_uncomp(uint32_t src, uint32_t dst, int vram16)
{
    uint32_t header = gba_r32(src);
    uint32_t out_len = header >> 8;
    uint32_t s = src + 4u;
    uint32_t written = 0u;
    uint8_t *tmp = (uint8_t *)malloc(out_len + 4u);
    if (!tmp) return;
    while (written < out_len) {
        uint8_t flag = gba_r8(s++);
        if (flag & 0x80u) {
            uint32_t len = (flag & 0x7Fu) + 3u;
            uint8_t v = gba_r8(s++);
            for (uint32_t k = 0; k < len && written < out_len; k++) tmp[written++] = v;
        } else {
            uint32_t len = (flag & 0x7Fu) + 1u;
            for (uint32_t k = 0; k < len && written < out_len; k++) tmp[written++] = gba_r8(s++);
        }
    }
    if (vram16) {
        for (uint32_t i = 0; i + 1u < out_len; i += 2u) {
            gba_w16(dst + i, (uint16_t)(tmp[i] | ((uint16_t)tmp[i + 1u] << 8)));
        }
    } else {
        for (uint32_t i = 0; i < out_len; i++) gba_w8(dst + i, tmp[i]);
    }
    free(tmp);
}

void bios_rl_wram(unsigned int src, unsigned int dst) { rl_uncomp(src, dst, 0); }
void bios_rl_vram(unsigned int src, unsigned int dst) { rl_uncomp(src, dst, 1); }
void bios_huff_uncomp(unsigned int src, unsigned int dst) { (void)src; (void)dst; }

void bios_sound_bias(unsigned int level)
{
    gba_w16(0x04000088u, level ? 0x0200u : 0x0000u);
}

int gba_runtime_init(const char *rom_path)
{
    g_ewram       = map_fixed(GBA_EWRAM_BASE, GBA_EWRAM_SIZE, PROT_READ | PROT_WRITE);
    g_iwram       = map_fixed(GBA_IWRAM_BASE, GBA_IWRAM_SIZE, PROT_READ | PROT_WRITE);
    g_mmio        = map_fixed(GBA_MMIO_BASE,  GBA_MMIO_SIZE,  PROT_READ | PROT_WRITE);
    g_pal         = map_fixed(GBA_PAL_BASE,   GBA_PAL_SIZE,   PROT_READ | PROT_WRITE);
    g_vram        = map_fixed(GBA_VRAM_BASE,  GBA_VRAM_SIZE,  PROT_READ | PROT_WRITE);
    g_oam         = map_fixed(GBA_OAM_BASE,   GBA_OAM_SIZE,   PROT_READ | PROT_WRITE);
    g_frame_arena = map_fixed(GBA_FRAME_BASE, GBA_FRAME_SIZE, PROT_READ | PROT_WRITE);
    if (!g_ewram || !g_iwram || !g_mmio || !g_pal || !g_vram || !g_oam || !g_frame_arena) {
        return -1;
    }

    g_gba_frame_sp = GBA_FRAME_BASE + GBA_FRAME_SIZE;
    gba_set_keyinput(0x03FFu);
    g_mmio[0x006] = 160; /* VCOUNT */

    FILE *f = fopen(rom_path, "rb");
    if (!f) {
        fprintf(stderr, "[native-port] Could not open ROM: %s\n", rom_path);
        return -1;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || (uint64_t)sz > GBA_ROM_MAX) {
        fprintf(stderr, "[native-port] Invalid ROM size: %ld\n", sz);
        fclose(f);
        return -1;
    }
    g_rom = map_fixed(GBA_ROM_BASE, (size_t)sz, PROT_READ | PROT_WRITE);
    if (!g_rom) { fclose(f); return -1; }
    if (fread(g_rom, 1, (size_t)sz, f) != (size_t)sz) {
        fclose(f);
        return -1;
    }
    fclose(f);
    g_rom_size = (uint32_t)sz;
    mprotect(g_rom, ((size_t)sz + 0xFFFu) & ~(size_t)0xFFFu, PROT_READ);

    /* GBA CRT0 startup ROM->RAM data copies (from config/compiler.json) */
    if (g_rom_size >= 0x7C36BCu) {
        memcpy(g_iwram + 0x0000u, g_rom + 0x7C2520u, 0x1010u);
        memcpy(g_iwram + 0x1010u, g_rom + 0x7C3530u, 0x0038u);
        memcpy(g_ewram + 0x0000u, g_rom + 0x7C3568u, 0x0154u);
    }
    eeprom_load();
    return 0;
}

void gba_runtime_shutdown(void)
{
    /* Process exit reclaims all mappings cleanly */
}
