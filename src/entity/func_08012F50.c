extern int func_08014228();
int func(int a)
{
    if (func_08014228(a) << 24) return *(int *)(a + 0xc0);
    return *(int *)(a + 0xc8);
}
