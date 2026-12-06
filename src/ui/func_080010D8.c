extern int func_08000E4C();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    t0 = func_08000E4C(a, b, c, d);
    *(unsigned int *)(a + 28) = 142347344;
    *(unsigned int *)(a + 32) = c;
    *(unsigned char *)(a + 12) = 0;
    *(unsigned char *)(a + 24) = 1;
    *(unsigned char *)(a + 13) = 0;
    *(unsigned int *)(a + 8) = b;
    return a;
}
