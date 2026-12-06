#include "boss_player.h"
#include "gba_runtime.h"

#include <stdio.h>

/* The 7 unique boss archetype structs initialized in EWRAM by func_08014BF8
 * (and referenced by the boss table at 0x08028D08). */
static const uint32_t k_boss_archetypes[BOSS_PLAYER_COUNT] = {
    0x020010F0u, /* Boss 1 */
    0x02000D6Cu, /* Boss 2 */
    0x02000C04u, /* Boss 3 */
    0x02000A9Cu, /* Boss 4 */
    0x02000934u, /* Boss 5 */
    0x02000880u, /* Boss 6 (Final Boss Phase 1) */
    0x020007CCu, /* Boss 7 (Final Boss Phase 2) */
};

static const char *const k_boss_names[BOSS_PLAYER_COUNT + 1] = {
    "Bruce Lee",
    "Boss 1",
    "Boss 2",
    "Boss 3",
    "Boss 4",
    "Boss 5",
    "Boss 6 (Final I)",
    "Boss 7 (Final II)",
};

/* GBA button bits in g_keysHeld (0x0200015C) / g_keysPressed (0x02000160) */
#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_RIGHT  (1u << 4)
#define KEY_LEFT   (1u << 5)
#define KEY_UP     (1u << 6)
#define KEY_DOWN   (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)

/* Boss player state */
enum {
    BSTATE_IDLE = 0,
    BSTATE_WALK = 1,
    BSTATE_JUMP = 2,
    BSTATE_BLOCK = 3,
    BSTATE_ATTACK = 4,
    BSTATE_HURT = 5,
    BSTATE_DEAD = 6,
};

static int      g_selected_boss = 0; /* 0 = Bruce Lee, 1..7 = Boss */
static int      g_applied_boss  = 0;
static uint32_t g_applied_player = 0u;

static int      g_bstate = BSTATE_IDLE;
static uint32_t g_cur_anim = 0xFFFFFFFFu;
static uint32_t g_melee_idx = 0u;
static uint32_t g_special_idx = 0u;
static uint32_t g_hurt_until = 0u;

/* Direct native calls into game engine helpers (5-arg func_080252A0) */
extern void func_080252A0(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);

void boss_player_set(int boss_id)
{
    if (boss_id < 0 || boss_id > BOSS_PLAYER_COUNT) boss_id = 0;
    if (boss_id != g_selected_boss) {
        g_selected_boss = boss_id;
        fprintf(stdout, "[native-port] Playable character -> %s\n", k_boss_names[boss_id]);
    }
}

int boss_player_get(void)
{
    return g_selected_boss;
}

const char *boss_player_name(int boss_id)
{
    if (boss_id < 0 || boss_id > BOSS_PLAYER_COUNT) return k_boss_names[0];
    return k_boss_names[boss_id];
}

static uint32_t boss_anim_from_table(uint32_t arch, uint32_t slot, uint32_t fallback_slot)
{
    uint32_t tbl = gba_r32(arch + 12u);
    if (tbl < 0x08000000u) return 0u;
    uint32_t a = gba_r32(tbl + slot * 4u);
    if (a != 0xFFFFu && a < 0x100u) return a;
    a = gba_r32(tbl + fallback_slot * 4u);
    if (a != 0xFFFFu && a < 0x100u) return a;
    a = gba_r32(tbl + 4u * 4u); /* slot 4 = Idle (always valid) */
    return (a != 0xFFFFu && a < 0x100u) ? a : 0u;
}

static void boss_play_anim(uint32_t player, uint32_t anim_id, int force)
{
    uint32_t sprite = gba_r32(player + 92u);
    if (sprite < 0x02000000u) return;
    if (force || g_cur_anim != anim_id) {
        g_cur_anim = anim_id;
        gba_call(0x08006AE8u, sprite, anim_id, 0u, 0u);
    }
}

static void boss_play_sfx(uint32_t sfx_ptr)
{
    if (sfx_ptr < 0x08000000u) return;
    uint32_t snd = gba_r32(0x020000E8u);
    if (snd >= 0x02000000u) {
        gba_call(0x0800A514u, snd, sfx_ptr, 0x100u, 0u);
    }
}

static void boss_set_palette(uint32_t sprite, uint32_t pal_anim_id)
{
    uint32_t bank = gba_call(0x0802529Cu, sprite, 0u, 0u, 0u);
    if (bank < 0x02000000u) return;
    uint32_t entry = gba_r32(bank) + pal_anim_id * 28u;
    uint32_t pal_off = (uint32_t)gba_r8(entry + 20u) << 5;
    uint32_t pal_base = gba_r32(gba_r32(sprite + 44u) + 8u);
    gba_w32(sprite + 24u, pal_base + pal_off);
}

static void boss_apply_character(uint32_t player, int boss_id)
{
    uint32_t sprite = gba_r32(player + 92u);
    if (sprite < 0x02000000u) return;

    if (boss_id == 0) {
        /* Restore Bruce Lee sprite & outfit palette */
        uint32_t bruce_bank = gba_r32(0x0802D430u);
        uint32_t bruce_grp  = gba_r32(0x0802D434u);
        gba_call(0x0800CFA4u, player, bruce_bank, bruce_grp, 0u);
        uint32_t prof = gba_r32(0x020000A4u);
        uint32_t outfit = prof ? gba_r32(prof + 20u) : 0u;
        uint32_t pal_id = gba_call(0x0800E784u, outfit, 0u, 0u, 0u);
        boss_set_palette(sprite, pal_id);
        gba_w32(player + 112u, 0u); /* Bruce idle state */
        gba_call(0x08006AE8u, sprite, 0u, 0u, 0u);
        g_cur_anim = 0xFFFFFFFFu;
        g_applied_boss = 0;
        g_applied_player = player;
        return;
    }

    uint32_t arch = k_boss_archetypes[boss_id - 1];
    uint32_t spr_bank = gba_r32(arch + 0u);
    uint32_t spr_grp  = gba_r32(arch + 4u);
    uint32_t pal_anim = gba_r32(arch + 92u);
    if (spr_bank < 0x08000000u) return;

    gba_call(0x0800CFA4u, player, spr_bank, spr_grp, 0u);
    boss_set_palette(sprite, pal_anim);

    /* Ensure player faction bit (0x02) stays set and clear stale attack/hit flags */
    uint8_t flags = gba_r8(player + 16u);
    flags = (uint8_t)((flags | 0x02u) & ~0x0Cu);
    gba_w8(player + 16u, flags);

    g_bstate = BSTATE_IDLE;
    g_melee_idx = 0u;
    g_special_idx = 0u;
    g_cur_anim = 0xFFFFFFFFu;
    boss_play_anim(player, boss_anim_from_table(arch, 4u, 4u), 1);

    g_applied_boss = boss_id;
    g_applied_player = player;
}

static void boss_stop_horiz(uint32_t player)
{
    uint32_t motion = gba_r32(player + 72u);
    if (motion < 0x02000000u) return;
    /* Zero X velocity/accel (matches func_08012D94(player, 0)) */
    func_080252A0(motion, 0u, 0u, 0u, 0u);
}

static void boss_set_walk_motion(uint32_t player, uint32_t arch, int facing_left)
{
    uint32_t motion = gba_r32(player + 72u);
    if (motion < 0x02000000u) return;
    /* Boss walk/run velocity profile at arch + 28, +32, +36 (same as func_080189C0) */
    uint32_t v0 = gba_r32(arch + 28u);
    uint32_t v1 = gba_r32(arch + 32u);
    uint32_t v2 = gba_r32(arch + 36u);
    if (v0 == 0u) { v0 = 0x180u; v1 = 0x40u; v2 = 0x200u; }
    func_080252A0(motion, v0, v1, v2, (uint32_t)(facing_left ? 1u : 0u));
}

static void boss_start_jump(uint32_t player, uint32_t arch)
{
    uint32_t motion = gba_r32(player + 72u);
    if (motion < 0x02000000u) return;
    /* Boss vertical jump profile at arch + 52, +56, +60 (same as func_08018B00) */
    uint32_t vy0 = gba_r32(arch + 52u);
    uint32_t vy1 = gba_r32(arch + 56u);
    uint32_t vy2 = gba_r32(arch + 60u);
    if (vy0 == 0u) { vy0 = 0xFFFFFA80u; vy1 = 0x31u; vy2 = 0x700u; }
    func_080252A0(motion + 16u, vy0, vy1, vy2, 0u);
    g_bstate = BSTATE_JUMP;
    boss_play_anim(player, boss_anim_from_table(arch, 12u, 4u), 1);
}

static void boss_start_attack(uint32_t player, uint32_t arch, uint32_t atk_ptr)
{
    if (atk_ptr < 0x02000000u) return;
    uint32_t sprite = gba_r32(player + 92u);
    uint32_t motion = gba_r32(player + 72u);
    uint32_t anim_id = gba_r32(atk_ptr + 4u);
    uint32_t dmg     = gba_r32(atk_ptr + 12u);
    uint32_t hit_flg = gba_r32(atk_ptr + 20u);
    uint32_t knock   = gba_r32(atk_ptr + 24u);
    uint32_t sfx     = gba_r32(atk_ptr + 32u);
    uint32_t m_mode  = gba_r32(atk_ptr + 36u);

    /* Ensure non-zero player-usable damage */
    if (dmg == 0u) dmg = 16u;
    gba_w16(player + 8u, (uint16_t)dmg);
    gba_w8(player + 10u, (uint8_t)(hit_flg ? hit_flg : 1u));
    gba_w8(player + 11u, (uint8_t)(knock & 0xFFu));
    gba_w8(player + 12u, (uint8_t)((knock >> 8) & 0xFFu));

    /* Clear "already hit this swing" (0x08) and ensure player faction (0x02) */
    uint8_t flags = gba_r8(player + 16u);
    flags = (uint8_t)((flags | 0x02u) & ~0x08u);
    gba_w8(player + 16u, flags);

    if (sfx >= 0x08000000u) boss_play_sfx(sfx);

    /* Apply the boss attack's real lunge / jump velocity profile */
    if (motion >= 0x02000000u && sprite >= 0x02000000u) {
        uint32_t flip = (gba_r8(sprite + 31u) >> 4) & 1u;
        if (m_mode == 0x100u) {
            func_080252A0(motion,
                          gba_r32(atk_ptr + 44u), gba_r32(atk_ptr + 48u), gba_r32(atk_ptr + 52u), flip);
            func_080252A0(motion + 16u,
                          gba_r32(atk_ptr + 56u), gba_r32(atk_ptr + 60u), gba_r32(atk_ptr + 64u), 0u);
        } else if (m_mode != 1u) {
            uint32_t vx = gba_r32(atk_ptr + 44u);
            if (vx != 0u) {
                func_080252A0(motion, vx, gba_r32(atk_ptr + 48u), gba_r32(atk_ptr + 52u), flip);
            } else {
                boss_stop_horiz(player);
            }
        } else {
            boss_stop_horiz(player);
        }
    }

    g_bstate = BSTATE_ATTACK;
    boss_play_anim(player, anim_id, 1);
}

static uint32_t boss_pick_attack(uint32_t arch, int special)
{
    uint32_t arr = 0u, cnt = 0u;
    if (special) {
        /* Try secondary/special array (+112/+116), then jump/third array (+128/+132), then melee (+96/+100) */
        arr = gba_r32(arch + 112u);
        cnt = gba_r32(arch + 116u);
        uint32_t arr3 = gba_r32(arch + 128u);
        uint32_t cnt3 = gba_r32(arch + 132u);
        uint32_t total = cnt + cnt3;
        if (total > 0u) {
            uint32_t idx = g_special_idx++ % total;
            if (idx < cnt && arr >= 0x02000000u) return arr + idx * 0x44u;
            if (arr3 >= 0x02000000u) return arr3 + (idx - cnt) * 0x44u;
        }
    }
    arr = gba_r32(arch + 96u);
    cnt = gba_r32(arch + 100u);
    if (cnt > 0u && arr >= 0x02000000u) {
        uint32_t idx = (special ? g_special_idx++ : g_melee_idx++) % cnt;
        return arr + idx * 0x44u;
    }
    return 0u;
}

int boss_player_on_frame_tick(uint32_t player)
{
    /* Handle live character switching (including back to Bruce Lee) */
    if (g_selected_boss != g_applied_boss || (g_selected_boss != 0 && g_applied_player != player)) {
        boss_apply_character(player, g_selected_boss);
    }
    if (g_selected_boss == 0) return 0; /* Let vanilla Bruce Lee run */

    uint32_t arch = k_boss_archetypes[g_selected_boss - 1];

    /* Handle death check (same as func_0800DD38 lines 82-99) */
    if ((gba_call(0x0800D5A8u, player, 0u, 0u, 0u) & 0xFFu) != 0u) {
        if (g_bstate != BSTATE_DEAD) {
            g_bstate = BSTATE_DEAD;
            boss_stop_horiz(player);
            boss_play_sfx(gba_r32(arch + 84u));
            boss_play_anim(player, boss_anim_from_table(arch, 9u, 8u), 1);
        }
        return 1;
    }

    uint32_t sprite = gba_r32(player + 92u);
    uint32_t frame  = gba_r32(0x0200002Cu);
    uint32_t col    = gba_r32(player + 60u); /* bit 3 (0x08) = on ground */
    int on_ground   = (col & 0x08u) != 0u;

    /* Clear hurt state when timer expires */
    if (g_bstate == BSTATE_HURT && frame >= g_hurt_until) {
        g_bstate = BSTATE_IDLE;
        boss_stop_horiz(player);
    }

    /* End attack when boss attack animation finishes */
    if (g_bstate == BSTATE_ATTACK && sprite >= 0x02000000u && gba_r8(sprite) != 0u) {
        g_bstate = on_ground ? BSTATE_IDLE : BSTATE_JUMP;
        boss_stop_horiz(player);
        /* Clear active attack damage so idle doesn't keep dealing contact damage */
        gba_w16(player + 8u, 0u);
    }

    /* Land from jump */
    if (g_bstate == BSTATE_JUMP && on_ground) {
        g_bstate = BSTATE_IDLE;
        boss_stop_horiz(player);
    }

    return 1;
}

int boss_player_process_input(uint32_t player)
{
    if (g_selected_boss == 0) return 0; /* Vanilla Bruce Lee */
    if (g_applied_boss != g_selected_boss || g_applied_player != player) {
        boss_apply_character(player, g_selected_boss);
    }
    if (g_bstate == BSTATE_DEAD || g_bstate == BSTATE_HURT) return 1;

    uint32_t arch    = k_boss_archetypes[g_selected_boss - 1];
    uint32_t sprite  = gba_r32(player + 92u);
    uint32_t held    = gba_r32(0x0200015Cu);
    uint32_t pressed = gba_r32(0x02000160u);
    int on_ground    = (gba_r32(player + 60u) & 0x08u) != 0u;

    /* Don't interrupt an active boss attack until its animation finishes */
    if (g_bstate == BSTATE_ATTACK) return 1;

    /* Facing update */
    if (sprite >= 0x02000000u) {
        if (held & KEY_LEFT) {
            gba_w8(sprite + 31u, (uint8_t)(gba_r8(sprite + 31u) | 0x10u));
        } else if (held & KEY_RIGHT) {
            gba_w8(sprite + 31u, (uint8_t)(gba_r8(sprite + 31u) & ~0x10u));
        }
    }

    /* Attacks: B = boss melee combo, A = boss special / heavy / jump attack */
    if (pressed & KEY_B) {
        uint32_t atk = boss_pick_attack(arch, 0);
        if (atk) { boss_start_attack(player, arch, atk); return 1; }
    }
    if (pressed & KEY_A) {
        uint32_t atk = boss_pick_attack(arch, 1);
        if (atk) { boss_start_attack(player, arch, atk); return 1; }
    }

    /* Jump: Up or R while grounded */
    if (on_ground && (pressed & (KEY_UP | KEY_R))) {
        boss_start_jump(player, arch);
        return 1;
    }

    /* Block: Down or L while grounded */
    if (on_ground && (held & (KEY_DOWN | KEY_L))) {
        g_bstate = BSTATE_BLOCK;
        boss_stop_horiz(player);
        boss_play_anim(player, boss_anim_from_table(arch, 11u, 4u), 0);
        return 1;
    }

    /* Horizontal movement (works both grounded and in mid-air) */
    if (held & (KEY_LEFT | KEY_RIGHT)) {
        int facing_left = (held & KEY_LEFT) != 0u;
        boss_set_walk_motion(player, arch, facing_left);
        if (on_ground) {
            g_bstate = BSTATE_WALK;
            boss_play_anim(player, boss_anim_from_table(arch, 5u, 4u), 0);
        }
    } else {
        boss_stop_horiz(player);
        if (on_ground) {
            g_bstate = BSTATE_IDLE;
            boss_play_anim(player, boss_anim_from_table(arch, 4u, 4u), 0);
        }
    }
    return 1;
}

int boss_player_on_take_damage(uint32_t player, uint32_t hit_info, uint32_t *ret_out)
{
    if (g_selected_boss == 0) return 0; /* Vanilla Bruce Lee */
    if (ret_out) *ret_out = 1u;

    /* Respect invincibility (timer or cheat #11) */
    if ((gba_call(0x0800DA64u, player, 0u, 0u, 0u) & 0xFFu) != 0u) return 1;

    uint32_t arch = k_boss_archetypes[g_selected_boss - 1];
    uint32_t dmg  = gba_r16(hit_info);
    if (g_bstate == BSTATE_BLOCK) {
        dmg >>= 2; /* Blocking reduces incoming damage by 75% */
    }

    int32_t hp = (int32_t)gba_r32(player + 68u);
    hp -= (int32_t)dmg;
    if (hp < 0) hp = 0;
    gba_w32(player + 68u, (uint32_t)hp);

    /* Brief invincibility frames + boss hurt anim & SFX */
    uint32_t frame = gba_r32(0x0200002Cu);
    gba_w32(player + 104u, frame + 25u);
    boss_play_sfx(gba_r32(arch + 76u));

    if (g_bstate != BSTATE_BLOCK) {
        g_bstate = BSTATE_HURT;
        g_hurt_until = frame + 16u;
        boss_stop_horiz(player);
        boss_play_anim(player, boss_anim_from_table(arch, 8u, 4u), 1);
    }
    return 1;
}
