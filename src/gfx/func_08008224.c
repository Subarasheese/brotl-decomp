int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 60) = b;
    return a;
}
