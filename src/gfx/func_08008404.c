int func(int a, int b, int c, int d)
{
    unsigned int t0;
    unsigned int t1;
    *(unsigned int *)(a + 44) = b;
    t0 = *(unsigned int *)c;
    t1 = *(unsigned int *)(c + 4);
    *(unsigned int *)(a + 48) = t0;
    *(unsigned int *)(a + 52) = t1;
    *(unsigned char *)(a + 56) = d;
    return (a + 56);
}
