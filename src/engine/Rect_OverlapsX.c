int func(int *a, int *b)
{
    int a0 = a[0];
    int a1 = a0 + a[2];
    int b0 = b[0];
    int b1 = b0 + b[2];
    return a0 < b1 && b0 < a1;
}
