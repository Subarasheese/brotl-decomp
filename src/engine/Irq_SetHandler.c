extern void Irq_DummyHandler(void);
extern void (*g_irqHandlers[14])(void);

void Irq_SetHandler(unsigned int irqIndex, void (*handler)(void))
{
    unsigned short savedIme = *(volatile unsigned short *)0x04000208;
    *(volatile unsigned short *)0x04000208 = 0;
    if (handler == 0)
        g_irqHandlers[irqIndex] = Irq_DummyHandler;
    else
        g_irqHandlers[irqIndex] = handler;
    *(volatile unsigned short *)0x04000208 = savedIme;
}
