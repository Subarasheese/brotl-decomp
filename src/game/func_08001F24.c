void func_08001F24(int *state)
{
    switch (state[0x60 / 4]) {
    case 0:
        break;
    case 1:
        state[0] = state[0x84 / 4];
        state[1] = state[0x88 / 4];
        break;
    }
}
