int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 8) = b;
    return a;
}
