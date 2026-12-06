int func(int a, int b, int c, int d)
{
    *(unsigned int *)a = (int)((unsigned int)(b) >> 2);
    return a;
}
