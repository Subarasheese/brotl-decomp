extern int func_0800D004();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = func_0800D004(a, b, c, 0);
    *(unsigned int *)(a + 80) = 142352704;
    *(unsigned int *)(a + 96) = b;
    return a;
}
