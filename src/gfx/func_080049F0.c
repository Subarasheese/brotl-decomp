int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = *(unsigned int *)(a + 12);
    *(unsigned int *)(a + 4) = t0;
    *(unsigned int *)(a + 8) = t0;
    return a;
}
