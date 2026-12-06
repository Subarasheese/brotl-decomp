int func(int a, int b, int c, int d)
{
    *(unsigned char *)(a + (b >> 3)) = ((128 >> (7 & b)) | *(unsigned char *)(a + (b >> 3)));
    return (a + (b >> 3));
}
