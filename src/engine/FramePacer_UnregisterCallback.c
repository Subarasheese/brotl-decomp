struct FramePacer {
    unsigned int vblankCount;
    unsigned int nextTarget;
    unsigned int frameStep;
    unsigned char enabled;
    unsigned char pad[3];
    void (*callbacks[6])(void);
};

extern struct FramePacer g_framePacer;

void FramePacer_UnregisterCallback(unsigned int slot)
{
    g_framePacer.callbacks[slot] = 0;
}
