extern int func_08000224();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    unsigned int t2;
    t0 = *(unsigned int *)(a + 44);
    t1 = *(unsigned int *)(t0 + 4);
    t2 = func_08000224(b, t1, b, d);
    return t2;
}
