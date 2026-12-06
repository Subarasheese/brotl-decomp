int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = (b << 8);
    *(unsigned int *)(a + 4) = (c << 8);
    return a;
}
