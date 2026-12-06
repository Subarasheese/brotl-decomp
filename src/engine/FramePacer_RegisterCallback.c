struct FramePacer {
    unsigned int vblankCount;
    unsigned int nextTarget;
    unsigned int frameStep;
    unsigned char enabled;
    unsigned char pad[3];
    void (*callbacks[6])(void);
};

extern struct FramePacer g_framePacer;

int FramePacer_RegisterCallback(void (*callback)(void))
{
    int i;
    for (i = 0; i < 6; i++) {
        if (g_framePacer.callbacks[i] == 0) {
            g_framePacer.callbacks[i] = callback;
            return i;
        }
    }
    return -1;
}
