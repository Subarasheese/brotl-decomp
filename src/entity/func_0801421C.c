int func(int a, int b, int c, int d)
{
    *(unsigned char *)(a + 177) = b;
    return (a + 177);
}
