#ifndef BLIP_COLOR_H
#define BLIP_COLOR_H

// color

#include "bl_common.h"
#include "bl_utils.h"


// ---- some default colors

#define BL_WHITE   ((ColorRgba){255, 255, 255, 255})
#define BL_BLACK   ((ColorRgba){0, 0, 0, 255})
#define BL_RED     ((ColorRgba){255, 0, 0, 255})
#define BL_GREEN   ((ColorRgba){0, 255, 0, 255})
#define BL_BLUE    ((ColorRgba){0, 0, 255, 255})


static inline uint8_t mix_channel(float v)
{
    return (uint8_t)(clampf(v, 0.0f, 255.0f) + 0.5f);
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

static inline ColorRgba color_mix3(ColorRgba c0, ColorRgba c1, ColorRgba c2, Vec3 w)
{
    return (ColorRgba){
        .r = mix_channel(w.x * c0.r + w.y * c1.r + w.z * c2.r),
        .g = mix_channel(w.x * c0.g + w.y * c1.g + w.z * c2.g),
        .b = mix_channel(w.x * c0.b + w.y * c1.b + w.z * c2.b),
        .a = mix_channel(w.x * c0.a + w.y * c1.a + w.z * c2.a),
    };
}

#endif // BLIP_COLOR_H
