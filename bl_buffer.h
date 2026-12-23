#ifndef BLIP_BUFFER_H
#define BLIP_BUFFER_H

// buffers

#include "bl_utils.h"
#include "bl_color.h"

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


BufferRgba *bl_create_buffer(int width, int height);
void bl_destroy_buffer(BufferRgba *buf);
void bl_clear_buffer(BufferRgba *buf, ColorRgba color);

BufferDepth *bl_create_depth(int width, int height);
void bl_destroy_depth(BufferDepth *zbuf);
void bl_clear_depth(BufferDepth *zbuf, float v);

Framebuffer *bl_create_framebuffer(int width, int height);
void bl_destroy_framebuffer(Framebuffer *fb);
void bl_clear_framebuffer(Framebuffer *fb, ColorRgba color);


static inline void set_pixel(BufferRgba *buf, int x, int y, ColorRgba color)
{
    buf->pixels[y * buf->width + x] = color;
}

static inline void set_pixel_checked(BufferRgba *buf, int x, int y, ColorRgba color)
{
    if (x < 0 || x >= buf->width || y < 0 || y >= buf->height) return;

    buf->pixels[y * buf->width + x] = color;
}

static inline ColorRgba get_pixel(BufferRgba *buf, int x, int y)
{
    if (x < 0 || x >= buf->width || y < 0 || y >= buf->height) return (ColorRgba){0, 0, 0, 255};

    return buf->pixels[y * buf->width + x];
}

static inline int depth_test_set(BufferDepth *zbuf, int x, int y, float z)
{
    // if z is closer thatn what is stored, store it and return 1.
    // otherwise leave the buffer alone and return 0. depth is 0 at
    // the near plane and 1 at the far plane (clip_to_screen).
    // assume caller has already clamped x and y to the buffer.
    float *d = &zbuf->depth[y * zbuf->width + x];
    if (z < *d) {
        *d = z;
        return 1;
    }
    return 0;
}

#endif // BLIP_BUFFER_H
