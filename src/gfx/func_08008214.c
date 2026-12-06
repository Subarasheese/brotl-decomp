int func(int a, int b, int c, int d)
{
    return (1 & *(unsigned char *)(a + 64));
}
