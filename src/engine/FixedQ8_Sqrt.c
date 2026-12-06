extern int func_08024838(int);
int func_0800159C(int a, int b, int c, int d) { int r; r = (a - b) >> 8; r = r * r; r = r + (((c - d) >> 8) * ((c - d) >> 8)); return (unsigned short)func_08024838(r) << 8; }
