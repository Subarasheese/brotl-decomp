int func(int a, int b, int c, int d)
{
    *(unsigned short *)((a + (b << 5)) + 14) = c;
    return (a + (b << 5));
}
