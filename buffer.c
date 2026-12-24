// buffer.c

#include <stdlib.h>

#include "bl_buffer.h"

extern void bl_draw_bind_buffer(BufferRgba *buf);
extern BufferRgba *bl_draw_get_buffer(void);

BufferRgba *bl_create_buffer(int width, int height)
{
    if (width <= 0 || height <= 0) return NULL;

    BufferRgba *buf = calloc(1, sizeof(BufferRgba));
    if (!buf) return NULL;

    buf->width = width;
    buf->height = height;
    size_t n = (size_t)width * (size_t)height;
    buf->pixels = calloc(n, sizeof(ColorRgba));
    if (!buf->pixels) {
        free(buf);
        return NULL;
    }

    // bind buffer
    if (bl_draw_get_buffer() == NULL) {
        bl_draw_bind_buffer(buf);
    }

    return buf;
}

void bl_destroy_buffer(BufferRgba *buf)
{
    if (!buf) return;

    // unbind buffer
    if (bl_draw_get_buffer() == buf) {
        bl_draw_bind_buffer(NULL);
    }

    free(buf->pixels);
    free(buf);
}

void bl_clear_buffer(BufferRgba *buf, ColorRgba color)
{
    size_t n = (size_t)buf->width * (size_t)buf->height;

    for (size_t i = 0; i < n; i++) {
        buf->pixels[i] = color;
    }
}

BufferDepth *bl_create_depth(int width, int height)
{
    if (width <= 0 || height <= 0) return NULL;

    BufferDepth *zbuf = calloc(1, sizeof(BufferDepth));
    if (!zbuf) return NULL;

    zbuf->width = width;
    zbuf->height = height;
    size_t n = (size_t)width * (size_t)height;
    zbuf->depth = calloc(n, sizeof(float));

    if (!zbuf->depth) {
        free(zbuf);
        return NULL;
    }

    return zbuf;
}

void bl_destroy_depth(BufferDepth *zbuf)
{
    if (!zbuf) return;

    free(zbuf->depth);
    free(zbuf);
}

void bl_clear_depth(BufferDepth *zbuf, float v)
{
    size_t n = (size_t)zbuf->width * (size_t)zbuf->height;

    for (size_t i = 0; i < n; i++) {
        zbuf->depth[i] = v;
    }
}


Framebuffer *bl_create_framebuffer(int width, int height)
{
    Framebuffer *fb = calloc(1, sizeof(Framebuffer));
    if (!fb) return NULL;

    fb->color = bl_create_buffer(width, height);
    fb->depth = bl_create_depth(width, height);
    if (!fb->color || !fb->depth) {
        bl_destroy_framebuffer(fb);
        return NULL;
    }

    return fb;
}

void bl_destroy_framebuffer(Framebuffer *fb)
{
    if (!fb) return;
    bl_destroy_buffer(fb->color);
    bl_destroy_depth(fb->depth);
    free(fb);
}

void bl_clear_framebuffer(Framebuffer *fb, ColorRgba color)
{
    bl_clear_buffer(fb->color, color);
    bl_clear_depth(fb->depth, 1.0f);
}
