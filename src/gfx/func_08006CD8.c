int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 48) = (b << 8);
    *(unsigned int *)(a + 52) = (c << 8);
    return a;
}
