typedef struct {
    int x;
    int y;
    int width;
    int height;
} Bounds;

typedef struct {
    int x;
    int y;
} Point;

int func_08001958(const Bounds *bounds, const Point *point)
{
    int inside = 0;

    if (point->x >= bounds->x && point->x < bounds->x + bounds->width
        && point->y >= bounds->y && point->y < bounds->y + bounds->height)
        inside = 1;
    return inside;
}
