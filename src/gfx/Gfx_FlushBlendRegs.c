struct BlendRegsBuffer {
    unsigned int bldcntAndAlpha;
    unsigned char bldy : 5;
};

extern struct BlendRegsBuffer g_blendRegsBuffer;

void Gfx_FlushBlendRegs(void)
{
    *(volatile unsigned int *)0x04000050 = g_blendRegsBuffer.bldcntAndAlpha;
    *(volatile unsigned short *)0x04000054 = g_blendRegsBuffer.bldy;
}
