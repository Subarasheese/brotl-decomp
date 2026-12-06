extern unsigned int g32_0200002C[];
extern int func_0800D004();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = func_0800D004(a, b, c, 0);
    *(unsigned int *)(a + 80) = 142352872;
    *(unsigned int *)(a + 96) = d;
    t1 = g32_0200002C[0];
    *(unsigned int *)(a + 100) = t1;
    return a;
}
