extern unsigned int g32_0200002C[];

int func_08014B10(const unsigned int *state)
{
    int result = 0;

    if (g32_0200002C[0] > state[0x74 / 4])
        result = 1;
    return result;
}
