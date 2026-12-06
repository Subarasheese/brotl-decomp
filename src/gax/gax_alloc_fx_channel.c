extern void gax_error(unsigned int msg, unsigned int file);

struct GaxChannel {
    unsigned char pad0[0x19];
    unsigned char field_19;
    unsigned char pad1[0x0A];
    unsigned char field_24;
    unsigned char field_25;
    unsigned char pad2[0x26];
    int field_4c;
    unsigned char pad3[4];
    unsigned char field_54;
    unsigned char field_55;
    unsigned char pad4[0x74E];
    unsigned int field_7a4;
    unsigned int field_7a8;
    unsigned int field_7ac;
};

struct GaxMixBase {
    unsigned int pad[3];
    unsigned int base_channel;
};

struct GaxMix {
    struct GaxMixBase *base;
    unsigned int pad4;
    struct GaxChannel **channels;
    unsigned int padC[2];
    unsigned int fx_count;
};

struct GaxPlayer {
    struct GaxMix *mix;
};

struct GaxSong {
    unsigned char pad0[0x0E];
    unsigned short flags;
    unsigned char pad1[0x28];
    unsigned char err_enabled;
};

struct GaxCtx {
    unsigned int pad0;
    struct GaxSong *song;
    struct GaxPlayer *players[2];
    unsigned int active_player;
    unsigned char pad14[0x68];
    unsigned char fx_ids[1];
};

extern struct GaxCtx *gax_ctx;

unsigned int gax_alloc_fx_channel(unsigned int fx_id)
{
    int best_prio = 0x7FFFFFFF;
    unsigned int best;

    if (fx_id <= 0xFF) {
        unsigned int i;
        for (i = 0; i < gax_ctx->players[gax_ctx->active_player]->mix->fx_count; i++) {
            int prio = gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + i]->field_4c;
            if (prio <= best_prio) {
                best = i;
                best_prio = prio;
            }
        }
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_24 = 8;
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_55 = 0;
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_19 = 0;
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_25 = fx_id;
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_4c = 0;
        gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_54 = 0xFF;
        gax_ctx->fx_ids[best] = fx_id;
    } else {
        if (gax_ctx->song->flags & 0x40) {
            best = gax_ctx->players[gax_ctx->active_player]->mix->fx_count - 1;
            gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_7a4 = fx_id - 0x100;
            gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_7a8 = 0;
            gax_ctx->players[gax_ctx->active_player]->mix->channels[gax_ctx->players[gax_ctx->active_player]->mix->base->base_channel + best]->field_7ac = 0;
        } else if (gax_ctx->song->err_enabled != 0) {
            gax_error(0x08421BDC, 0x08421BE4);
        }
    }
    return best;
}
