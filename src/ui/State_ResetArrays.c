typedef struct {
    int first[8];
    int second[2];
} WordArrays;

WordArrays *func_080008B0(WordArrays *words)
{
    int i;

    for (i = 0; i < 8; i++)
        words->first[i] = 0;
    for (i = 0; i < 2; i++)
        words->second[i] = 0;
    return words;
}
