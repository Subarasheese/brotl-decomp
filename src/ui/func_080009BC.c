int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = 0;
    *(unsigned int *)(a + 4) = -1;
    return a;
}
