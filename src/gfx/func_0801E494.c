int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = 142353552;
    *(unsigned int *)(a + 4) = b;
    *(unsigned int *)(a + 8) = (b + 4);
    *(unsigned int *)(a + 12) = 0;
    *(unsigned int *)(a + 16) = 0;
    return a;
}
