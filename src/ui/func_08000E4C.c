int func(int a, int b, int c, int d)
{
    *(unsigned int *)(a + 28) = 142347080;
    *(unsigned int *)a = 0;
    *(unsigned char *)(a + 12) = 0;
    *(unsigned char *)(a + 24) = 1;
    *(unsigned char *)(a + 13) = 0;
    return a;
}
