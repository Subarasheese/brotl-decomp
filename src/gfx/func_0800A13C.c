int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 20) = b;
    return a;
}
