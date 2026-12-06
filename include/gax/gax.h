#ifndef GAX_GAX_H
#define GAX_GAX_H

typedef struct GaxCtx GaxCtx;
extern GaxCtx *g_gaxCtx;

void gax2_new(void *params);
void gax2_init(void *params);
void gax2_jingle(void *jingle);
void gax_irq(void);
void gax_fx(void *fx);
void gax2_fx(void *fx);
void gax2_new_fx(void *fxParams);
void gax_error(unsigned int msg, unsigned int file) __attribute__((noreturn));

void gax_hw_sound_init(void);
void gax_hw_sound_stop(void);
unsigned int gax_alloc_fx_channel(unsigned int fxId);
void gax_mix_block(void);
void gax_mix_add_sample(short *dst, const signed char *src, int count, unsigned int step);
void gax_gsm_lpc_synth(void *state, short *a, int count, short *b, signed char *out);
void gax_mix_channel_arm(void *channelState);
unsigned int gax_umull_hi(unsigned int a, unsigned int b);
void gax_mix_4ch(void);
void gax_mix_2ch(void);

#endif
