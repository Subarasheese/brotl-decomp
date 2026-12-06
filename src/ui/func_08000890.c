extern void func_08000850();
extern void func_0801EF68();
void func(int a, int b)
{
    func_08000850();
    if (b & 1) func_0801EF68(a);
}
