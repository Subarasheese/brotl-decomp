extern int func_08000E4C();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = func_08000E4C(a, b, c, d);
    *(unsigned int *)(a + 28) = 142349648;
    *(unsigned int *)(a + 32) = c;
    *(unsigned int *)(a + 8) = b;
    return a;
}
