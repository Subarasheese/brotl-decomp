int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 24) = 1;
    *(unsigned int *)(a + 28) = 2;
    *(unsigned int *)(a + 32) = 256;
    *(unsigned int *)(a + 36) = (128 << 2);
    return a;
}
