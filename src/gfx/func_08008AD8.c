extern int func_08008A44();
int func(int a)
{
    int p = func_08008A44(*(int *)(a + 8));
    return p ? *(int *)(p + 8) : 0;
}
