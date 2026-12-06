int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    unsigned int t2;
    unsigned int t3;
    t0 = *(unsigned int *)(a + 4);
    t1 = *(unsigned int *)(t0 + 8);
    t2 = *(unsigned int *)a;
    t3 = *(unsigned int *)(t2 + 8);
    return (t1 + t3);
}
