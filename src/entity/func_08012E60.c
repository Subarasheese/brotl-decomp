extern unsigned int g32_0200002C[];
int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 140) = (g32_0200002C[0] + b);
    return (a + 140);
}
