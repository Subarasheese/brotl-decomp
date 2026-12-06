extern int func_08000224();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = *(unsigned int *)(a + 80);
    t1 = func_08000224(b, t0, b, d);
    return t1;
}
