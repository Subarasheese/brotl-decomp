#ifndef ENGINE_IRQ_H
#define ENGINE_IRQ_H

typedef void (*IrqHandler)(void);

typedef struct FramePacer {
    unsigned int vblankCount;
    unsigned int nextTarget;
    unsigned int frameStep;
    unsigned char enabled;
    unsigned char pad[3];
    IrqHandler callbacks[6];
} FramePacer;

extern IrqHandler g_irqHandlers[14];
extern FramePacer g_framePacer;

void Irq_SetHandler(unsigned int irqIndex, IrqHandler handler);
unsigned int Irq_DisableMaster(void);
void Irq_InitTable(void);
void Irq_DummyHandler(void);
void Irq_DisableVCountAndHBlank(void);
void Irq_EnableVCountAndHBlank(void);

void FramePacer_Init(void);
void FramePacer_Shutdown(void);
void FramePacer_UnregisterCallback(unsigned int slot);
int FramePacer_RegisterCallback(IrqHandler callback);
void Frame_WaitVBlankAndPace(void);
void FramePacer_VBlankIrq(void);

#endif
