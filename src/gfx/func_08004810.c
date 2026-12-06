int func(int a, int b, int c, int d)
{
    *(unsigned short *)((a + (((b << 2) + 2) << 3)) + 14) = c;
    return (a + (((b << 2) + 2) << 3));
}
