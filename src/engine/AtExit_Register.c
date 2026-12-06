extern int count;
extern int table[32];
int queue_push(int value)
{
    if (count > 31)
        return -1;
    table[count++] = value;
    return 0;
}
