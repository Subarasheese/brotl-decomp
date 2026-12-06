extern unsigned int g32_020000C4[];
extern int func_0800022E();
extern int func_0800AAB8();
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    unsigned int t2;
    unsigned int t3;
    unsigned int t4;
    t0 = *(unsigned int *)(b + 12);
    t1 = g32_020000C4[0];
    t2 = *(unsigned int *)(t1 + (136 << 1));
    t3 = func_0800022E(t0, t2, (136 << 1), d);
    t4 = func_0800AAB8(a, b, t3, c);
    return t4;
}
