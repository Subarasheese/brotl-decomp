void func(int a, int v)
{
    int r;
    *(int *)(a + 0x24) = v;
    r = 0;
    if (*(int *)(a + 4) == 1) r = 1;
    if (r) *(unsigned short *)(a + 0x68) = v;
}
