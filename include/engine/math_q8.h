#ifndef ENGINE_MATH_Q8_H
#define ENGINE_MATH_Q8_H

int FixedQ8_DistSq(int dx, int dy);
int Math_ApproxOctagonalDist(int dx, int dy);
int FixedQ8_Sqrt(int value);
int FixedQ8_Div32(int a, int b);
int FixedQ8_Mul32(int a, int b);
short FixedQ8_Reciprocal16(short a);
short FixedQ8_Div16(short a, short b);
short FixedQ8_Mul(short a, short b);

#endif
