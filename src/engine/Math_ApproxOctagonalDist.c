int func_08001568(int a, int b, int c, int d)
{
    int x;
    int y;
    x = a - b;
    y = c - d;
    x = (x ^ (x >> 31)) - (x >> 31);
    y = (y ^ (y >> 31)) - (y >> 31);
    if (x < y)
        return y + x / 2;
    return x + y / 2;
}
