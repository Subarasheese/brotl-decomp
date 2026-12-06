extern int func_0801901C();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = func_0801901C(a, b, c, d);
    *(unsigned int *)(a + 80) = 142352200;
    *(unsigned int *)(a + 104) = b;
    return a;
}
