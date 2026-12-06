int func(int a, int b)
{
    int t = 0x02000114;
    if (b < t) b = t;
    t = 0x1000;
    if (b > t) b = t;
    return b;
}
