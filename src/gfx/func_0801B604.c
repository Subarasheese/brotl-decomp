extern unsigned int g32_02000120[];
int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 164) = g32_02000120[0];
    return (a + 164);
}
