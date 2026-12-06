extern int func_08008B28();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    unsigned int t2;
    t0 = *(unsigned int *)(a + 4);
    t1 = *(unsigned int *)a;
    t2 = func_08008B28(t0, t1, t0, d);
    return (t2 ^ 1);
}
