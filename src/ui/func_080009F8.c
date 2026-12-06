int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = 0;
    *(unsigned int *)(a + 4) = 0;
    *(unsigned int *)(a + 8) = 0;
    *(unsigned int *)(a + 12) = 0;
    *(unsigned int *)(a + 16) = 0;
    return a;
}
