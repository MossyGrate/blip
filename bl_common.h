#ifndef BLIP_COMMON_H
#define BLIP_COMMON_H

#include <stdint.h>
#include <stddef.h>


// ++++ colors ++++

typedef struct {
    uint8_t r, g, b, a;
} ColorRgba;

static inline ColorRgba rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return (ColorRgba){ r, g, b, a };
}

static inline ColorRgba rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return (ColorRgba){ r, g, b, 255 };
}

// ---- default colors
#define BL_WHITE   ((ColorRgba){255, 255, 255, 255})
#define BL_BLACK   ((ColorRgba){0, 0, 0, 255})
#define BL_RED     ((ColorRgba){255, 0, 0, 255})
#define BL_GREEN   ((ColorRgba){0, 255, 0, 255})
#define BL_BLUE    ((ColorRgba){0, 0, 255, 255})


// ++++ buffers ++++

typedef struct {
    int width, height;
    ColorRgba *pixels;
} BufferRgba;

typedef struct {
    int width, height;
    float *depth;
} BufferDepth;

typedef struct {
    BufferRgba *color;
    BufferDepth *depth;
} Framebuffer;

// ++++ vector ++++

typedef struct {
    int x, y;
} Vec2i;

typedef struct {
    float x, y;
} Vec2;

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    float x, y, z, w;
} Vec4;

static inline Vec2i vec2i(int x, int y)
{
    return (Vec2i){ x, y };
}

static inline Vec2 vec2(float x, float y)
{
    return (Vec2){ x, y };
}

static inline Vec3 vec3(float x, float y, float z)
{
    return (Vec3){ x, y, z };
}

static inline Vec4 vec4(float x, float y, float z, float w)
{
    return (Vec4){ x, y, z, w };
}


// ++++ matrix ++++

typedef struct {
    float m[16];
} Mat4;


// ++++ constant ++++

#define BL_PI       3.14159265358979323846f
#define BL_HALFPI   (BL_PI / 2)
#define BL_TAU      (2 * BL_PI)
#define BL_DEG2RAD  (BL_PI / 180.0f)
#define BL_RAD2DEG  (180.0f / BL_PI)

#endif // BLIP_COMMON_H
