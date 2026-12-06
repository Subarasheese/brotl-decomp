extern int func_0800BC8C();
int func(int a)
{
    int x = *(int *)(a + 0x38);
    if (x) return func_0800BC8C(x, a + 0x30);
    return 1;
}
