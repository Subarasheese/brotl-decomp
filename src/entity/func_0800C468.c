int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = *(unsigned int *)(b + 4);
    t1 = *(unsigned int *)b;
    *(unsigned int *)(a + 40) = t1;
    *(unsigned int *)(a + 44) = t0;
    return a;
}
