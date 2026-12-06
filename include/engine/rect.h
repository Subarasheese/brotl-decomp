#ifndef ENGINE_RECT_H
#define ENGINE_RECT_H

typedef struct Rect {
    int x;
    int y;
    int width;
    int height;
} Rect;

typedef struct Point {
    int x;
    int y;
} Point;

int Rect_StrictlyContainsRect(const Rect *a, const Rect *b);
int Rect_ContainsPoint(const Rect *bounds, const Point *point);
int Rect_OverlapsY(const Rect *a, const Rect *b);
int Rect_OverlapsX(const Rect *a, const Rect *b);
int Rect_Overlaps(const Rect *a, const Rect *b);
void Rect_Init(Rect *rect, int x, int y, int width, int height);

#endif
