extern void func_0800F25C();
void func(int a)
{
    int m = 8;
    int x = *(int *)(a + 0x3c);
    if (x & m) func_0800F25C(a);
}
