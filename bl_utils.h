#ifndef BLIP_UTILS_H
#define BLIP_UTILS_H

#include <stdint.h>
#include <math.h>

#define BL_PI       3.14159265358979323846f
#define BL_HALFPI   (BL_PI / 2)
#define BL_TAU      (2 * BL_PI)
#define BL_DEG2RAD  (BL_PI / 180.0f)
#define BL_RAD2DEG  (180.0f / BL_PI)

static inline int mini(int a, int b)
{
    return a < b ? a : b;
}

static inline int mini3(int a, int b, int c)
{
    return mini(mini(a, b), c);
}

static inline float minf(float a, float b)
{
    return a < b ? a : b;
}

static inline float minf3(float a, float b, float c)
{
    return minf(minf(a, b), c);
}

static inline int maxi(int a, int b)
{
    return a > b ? a : b;
}

static inline int maxi3(int a, int b, int c)
{
    return maxi(maxi(a, b), c);
}

static inline float maxf(float a, float b)
{
    return a > b ? a : b;
}

static inline float maxf3(float a, float b, float c)
{
    return maxf(maxf(a, b), c);
}

static inline int clampi(int v, int lo, int hi)
{
    return maxi(lo, mini(v, hi));
}

static inline float clampf(float v, float lo, float hi)
{
    return maxf(lo, minf(v, hi));
}

static inline float lerpf(float a, float b, float t)
{
    if (t == 0.0f) return a;
    if (t == 1.0f) return b;
    return (1.0f - t) * a + t * b;
}

static inline int64_t edge(int ax, int ay, int bx, int by, int px, int py)
{
    return (int64_t)(bx - ax) * (py - ay) - (int64_t)(by - ay) * (px - ax);
}


#endif // BLIP_UTILS_H
