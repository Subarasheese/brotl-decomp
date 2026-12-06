extern unsigned int g32_0200002C[];
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = g32_0200002C[0];
    *(unsigned int *)(a + 104) = (t0 + b);
    return a;
}
