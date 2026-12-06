int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 32) = b;
    return a;
}
