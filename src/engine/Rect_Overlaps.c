struct Rect {
    int x;
    int y;
    int width;
    int height;
};

int Rect_Overlaps(const struct Rect *a, const struct Rect *b)
{
    int overlaps = 0;
    int aLeft = a->x;
    int aRight = aLeft + a->width;
    int bLeft = b->x;
    int bRight = bLeft + b->width;
    if (aLeft < bRight && bLeft < aRight) {
        int aTop = a->y;
        int aBottom = aTop + a->height;
        int bTop = b->y;
        int bBottom = bTop + b->height;
        int overlapsY = 0;
        if (aTop < bBottom && bTop < aBottom)
            overlapsY = 1;
        overlaps = overlapsY;
    }
    return overlaps;
}
