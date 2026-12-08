/* Minimal C99 math helpers for pure C files (libbink) under MS XDK. */
#ifndef _OXDK_C99_MATH_H
#define _OXDK_C99_MATH_H
#include <math.h>
#include <stdint.h>

static inline float floorf(float x) { return (float)floor((double)x); }
static inline float ceilf(float x) { return (float)ceil((double)x); }
static inline float sinf(float x) { return (float)sin((double)x); }
static inline float cosf(float x) { return (float)cos((double)x); }
static inline float tanf(float x) { return (float)tan((double)x); }
static inline float expf(float x) { return (float)exp((double)x); }
static inline float logf(float x) { return (float)log((double)x); }
static inline float log10f(float x) { return (float)log10((double)x); }
static inline float ldexpf(float x, int e) { return (float)ldexp((double)x, e); }
static inline float frexpf(float x, int* e) { return (float)frexp((double)x, e); }
static inline long lrintf(float x) { return (long)rintf(x); }
static inline long lround(double x) { return (long)(x < 0.0 ? ceil(x - 0.5) : floor(x + 0.5)); }
static inline long lroundf(float x) { return lround((double)x); }

#endif
