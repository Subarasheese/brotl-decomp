int func(int a, int b, int c, int d)
{
    *(unsigned char *)a = b;
    return a;
}
