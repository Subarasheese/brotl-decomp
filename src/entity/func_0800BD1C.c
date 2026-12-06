int func(int a)
{
    int r = a;
    if (a & 0xc) r ^= 0xc;
    if (a & 3) r ^= 3;
    return r;
}
