extern unsigned int g_keys[2];
int func_08001514(void)
{
    unsigned int keys;
    unsigned int old;
    keys = ~(unsigned int)*(volatile unsigned short *)0x04000130;
    old = g_keys[0];
    g_keys[1] = keys & ~old;
    g_keys[0] = keys;
    return (keys & 15) == 15;
}
