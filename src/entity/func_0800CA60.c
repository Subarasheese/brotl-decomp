int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = b;
    *(unsigned int *)(a + 4) = c;
    return a;
}
