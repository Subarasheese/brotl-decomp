extern unsigned int g32_020000A4[];
int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    t0 = g32_020000A4[0];
    t1 = *(unsigned int *)(t0 + 16);
    return t1;
}
