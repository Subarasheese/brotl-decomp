extern void func_08004BBC();
extern void func_0801EF68();
void func(int a, int b)
{
    func_08004BBC();
    if (b & 1) func_0801EF68(a);
}
