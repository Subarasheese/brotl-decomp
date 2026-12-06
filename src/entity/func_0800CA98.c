int func(int a, int b)
{
    int x = *(int *)(a + 0x44) - b;
    if (x < 0) x = 0;
    *(int *)(a + 0x44) = x;
    return b;
}
