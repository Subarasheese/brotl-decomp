extern unsigned int g32_0200002C[];

void func_08014B00(unsigned int *state, unsigned int delay)
{
    state[0x9C / 4] = g32_0200002C[0] + delay;
}
