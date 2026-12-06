int func(int a)
{
    unsigned char *p = *(unsigned char **)(a + 0x5c);
    return ((p[0x1f] << 27) < 0) ? 2 : 1;
}
