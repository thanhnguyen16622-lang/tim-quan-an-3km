// Các hàm toán dùng trong phần lõi: sin, cos, asin, sqrt, fabs, floor.
#pragma once
#ifdef __wasm__
// Khi biên dịch cho trang web, ba hàm lượng giác do trình duyệt cung cấp
extern "C" {
double sin(double);
double cos(double);
double asin(double);
inline double sqrt(double x) { return __builtin_sqrt(x); }
inline double fabs(double x) { return __builtin_fabs(x); }
inline double floor(double x) { return __builtin_floor(x); }
}
#else
#include <math.h>
#endif

inline double smaller(double a, double b) { return a < b ? a : b; }
inline double larger(double a, double b) { return a > b ? a : b; }
