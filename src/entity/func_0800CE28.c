extern void func_0800CDB0();
extern void func_0800C6B8();
void func(int a)
{
    if (*(unsigned char *)(a + 0x10) & 4) func_0800CDB0(a);
    else func_0800C6B8(a);
}
