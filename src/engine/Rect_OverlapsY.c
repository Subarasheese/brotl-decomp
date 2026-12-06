int func(int *a, int *b)
{
    int a0 = a[1];
    int a1 = a0 + a[3];
    int b0 = b[1];
    int b1 = b0 + b[3];
    return a0 < b1 && b0 < a1;
}
