int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = *(unsigned short *)(a + 96);
    *(unsigned int *)(a + 68) = t0;
    return a;
}
