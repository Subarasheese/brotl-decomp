void func_080009C8(int *state, int next)
{
    int current = state[1];

    if (next != current) {
        state[0] = current;
        state[1] = next;
        state[2] = 2;
    }
}
