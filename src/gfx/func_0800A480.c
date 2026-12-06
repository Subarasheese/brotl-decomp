int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 28) = b;
    *(unsigned char *)(a + 86) = 0;
    *(unsigned char *)(a + 87) = 1;
    return (a + 87);
}
