int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = 0;
    return a;
}
