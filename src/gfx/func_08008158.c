int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 16) = b;
    return a;
}
