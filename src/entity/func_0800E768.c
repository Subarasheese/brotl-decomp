int func(int a)
{
    int r;
    int x;
    x = *(int *)(a + 0x70);
    r = 0;
    if (x == 0x1b) r = 1;
    return r;
}
