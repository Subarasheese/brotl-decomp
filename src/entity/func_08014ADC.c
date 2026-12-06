extern unsigned int g32_0200002C[];

int func_08014ADC(const unsigned int *state)
{
    int result = 0;

    if (state[0x9C / 4] > g32_0200002C[0])
        result = 1;
    return result;
}
