extern int func_080069C8();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = func_080069C8(a, b, c, d);
    *(unsigned int *)(a + 8) = 0;
    *(unsigned int *)(a + 16) = 0;
    *(unsigned int *)(a + 12) = 0;
    return a;
}
