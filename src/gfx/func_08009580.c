int func(int a, int b, int c, int d)
{
    unsigned int t0;
    *(unsigned int *)(a + 8) = b;
    t0 = *(unsigned int *)(a + 4);
    *(unsigned int *)a = ((t0 << 14) + (192 << 19));
    return a;
}
