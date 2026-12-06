extern unsigned int g32_020000AC[];

int func_08014BC4(const int *threshold)
{
    int value = *(const int *)g32_020000AC[0];
    int limit = *threshold;
    int result = 0;

    if (value < limit)
        result = 1;
    return result;
}
