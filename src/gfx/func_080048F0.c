int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + (128 << 6)) = 0;
    return (a + (128 << 6));
}
