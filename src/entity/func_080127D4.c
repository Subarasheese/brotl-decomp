int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 116) = 0;
    return a;
}
