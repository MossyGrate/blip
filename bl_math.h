#ifndef BLIP_MATH_H
#define BLIP_MATH_H

#include <math.h>
#include "bl_common.h"

// ++++ vec2 ++++

static inline Vec2 vec2_add(Vec2 a, Vec2 b)
{
    return vec2(a.x + b.x, a.y + b.y);
}

static inline Vec2 vec2_sub(Vec2 a, Vec2 b)
{
    return vec2(a.x - b.x, a.y - b.y);
}

static inline Vec2 vec2_mul(Vec2 a, Vec2 b)
{
    return vec2(a.x * b.x, a.y * b.y);
}

static inline Vec2 vec2_scale(Vec2 a, float s)
{
    return vec2(a.x * s, a.y * s);
}

static inline float vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

static inline float vec2_cross(Vec2 a, Vec2 b)
{
    return a.x * b.y - a.y * b.x;
}

static inline float vec2_len_sq(Vec2 v)
{
    return vec2_dot(v, v);
}

static inline float vec2_len(Vec2 v)
{
    return sqrtf(vec2_len_sq(v));
}

static inline Vec2 vec2_normalize(Vec2 v)
{
    float len = vec2_len(v);
    return (len > 0.0f) ? vec2_scale(v, 1.0f / len) : vec2(0.0f, 0.0f);
}

static inline float vec2_distance(Vec2 a, Vec2 b)
{
    return vec2_len(vec2_sub(b, a));
}

static inline Vec2 vec2_from_angle(float angle)
{
    return vec2(cosf(angle), sinf(angle));
}

static inline float vec2_to_angle(Vec2 v)
{
    return atan2f(v.y, v.x);
}

static inline float vec2_angle_between(Vec2 a, Vec2 b)
{
    return atan2f(vec2_cross(a, b), vec2_dot(a, b));
}

static inline Vec2 vec2_lerp(Vec2 a, Vec2 b, float t)
{
    return vec2_add(a, vec2_scale(vec2_sub(b, a), t));
}

static inline Vec2 vec2_rotate(Vec2 v, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);

    return vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

static inline Vec2 vec2_rotate_cs(Vec2 p, Vec2 pivot, float c_angle, float s_angle)
{
    float dx = p.x - pivot.x;
    float dy = p.y - pivot.y;

    return vec2(pivot.x + (dx * c_angle - dy * s_angle), pivot.y + (dx * s_angle + dy * c_angle));
}

static inline Vec2 vec2_rotate_around(Vec2 p, Vec2 pivot, float angle)
{
    return vec2_rotate_cs(p, pivot, cosf(angle), sinf(angle));
}


// ++++ utils ++++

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


// ++++ colors ++++

static inline uint8_t mix_channel(float v)
{
    return (uint8_t)(clampf(v, 0.0f, 255.0f) + 0.5f);
}

static inline ColorRgba color_mix3(ColorRgba c0, ColorRgba c1, ColorRgba c2, Vec3 w)
{
    return (ColorRgba){
        .r = mix_channel(w.x * c0.r + w.y * c1.r + w.z * c2.r),
        .g = mix_channel(w.x * c0.g + w.y * c1.g + w.z * c2.g),
        .b = mix_channel(w.x * c0.b + w.y * c1.b + w.z * c2.b),
        .a = mix_channel(w.x * c0.a + w.y * c1.a + w.z * c2.a),
    };
}

static inline ColorRgba color_lerp(ColorRgba a, ColorRgba b, float t)
{
    // blends from a (t = 0) to b (t = 1), per channel including alpha,
    // rounded to the nearest values.
    // t outside 0..1 extrapolates, and the result is clamped to 0..255,
    // so it is safe for any t.
    // use lerpf, so t = 0 and t = 1 give a and b exactly.

    return (ColorRgba){
        .r = mix_channel(lerpf(a.r, b.r, t)),
        .g = mix_channel(lerpf(a.g, b.g, t)),
        .b = mix_channel(lerpf(a.b, b.b, t)),
        .a = mix_channel(lerpf(a.a, b.a, t)),
    };
}

#endif // BLIP_MATH_H
