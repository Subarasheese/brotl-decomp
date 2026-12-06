int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = *(unsigned int *)(a + 36);
    t1 = *(unsigned char *)(t0 + 52);
    return (int)((unsigned int)((t1 << 30)) >> 30);
}
