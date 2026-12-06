int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = b;
    return a;
}
