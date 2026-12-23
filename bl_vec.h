#ifndef BLIP_VEC_H
#define BLIP_VEC_H

// vector

#include "bl_common.h"
#include "bl_utils.h"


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


// ++++ vec3 ++++

static inline Vec3 vec3_add(Vec3 a, Vec3 b)
{
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline Vec3 vec3_sub(Vec3 a, Vec3 b)
{
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 vec3_scale(Vec3 a, float s)
{
    return vec3(a.x * s, a.y * s, a.z * s);
}

static inline float vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    return vec3(
    a.y * b.z - a.z * b.y,
    a.z * b.x - a.x * b.z,
    a.x * b.y - a.y * b.x
    );
}

static inline float vec3_len_sq(Vec3 v)
{
    return vec3_dot(v, v);
}

static inline float vec3_len(Vec3 v)
{
    return sqrtf(vec3_len_sq(v));
}

static inline Vec3 vec3_normalize(Vec3 v)
{
    // returns v scaled to length 1.
    // a zero vector has no direction, so it returns (0,0,0)
    float len = vec3_len(v);
    return (len > 0.0f) ? vec3_scale(v, 1.0f / len) : vec3(0.0f, 0.0f, 0.0f);
}

static inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t)
{
    // a + t * (b - a): t = 0 gives a, t = 1 gives b,
    // anything in between is the point that far along.
    // t outside 0..1 extrapolates past either end.
    // same form as vec2_lerp.
    return vec3_add(a, vec3_scale(vec3_sub(b, a), t));
}


// ++++ vec4 ++++

static inline Vec4 vec4_lerp(Vec4 a, Vec4 b, float t)
{
    return (Vec4){
        .x = lerpf(a.x, b.x, t),
        .y = lerpf(a.y, b.y, t),
        .z = lerpf(a.z, b.z, t),
        .w = lerpf(a.w, b.w, t),
    };
}

#endif // BLIP_VEC_H
