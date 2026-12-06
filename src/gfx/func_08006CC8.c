int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = *(unsigned int *)b;
    t1 = *(unsigned int *)(b + 4);
    *(unsigned int *)(a + 48) = (t0 << 8);
    *(unsigned int *)(a + 52) = (t1 << 8);
    return a;
}
