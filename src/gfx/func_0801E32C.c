extern unsigned int g32_020056B4[];
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = g32_020056B4[1];
    t1 = g32_020056B4[0];
    *(unsigned int *)a = t1;
    *(unsigned int *)(a + 4) = t0;
    return a;
}
