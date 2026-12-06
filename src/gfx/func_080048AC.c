int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = *(unsigned int *)a;
    *(unsigned int *)(a + 4) = t0;
    return t0;
}
