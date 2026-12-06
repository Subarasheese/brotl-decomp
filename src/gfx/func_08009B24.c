int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 20) = b;
    *(unsigned int *)(a + 24) = c;
    return a;
}
