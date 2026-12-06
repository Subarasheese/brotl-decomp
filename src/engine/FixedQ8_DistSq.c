int func_08001550(int a, int b, int c, int d) { int r; r = (a - b) >> 8; r = r * r; r = r + (((c - d) >> 8) * ((c - d) >> 8)); return r << 8; }
