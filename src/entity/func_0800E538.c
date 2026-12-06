extern unsigned char *g;
int func(void)
{
    unsigned char *p = g;
    int r;
    int x;
    x = p[4] & 0x10;
    r = 0;
    if (x) r = *(int *)(p + 8);
    return r;
}
