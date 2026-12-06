int func_0800B25C(const int *settings, const volatile unsigned char *text)
{
    const int *line_height = settings + 0x110 / 4;
    int height = *line_height;

    while (*text) {
        if (*text == '\n')
            height += *line_height;
        text++;
    }

    return height;
}
