extern int count;
extern int table[32];
extern void func_08024CEC(int);
extern void func_08025518(int) __attribute__((noreturn));
void func_0801EFD0(int x)
{
    while (count > 0) {
        func_08024CEC(table[count - 1]);
        count--;
    }
    func_08025518(x);
}
