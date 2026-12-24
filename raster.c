// raster.c

#include <stdlib.h>
#include <stdbool.h>

#include "bl_raster.h"
#include "bl_geom.h"

// ++++ point ++++

void bl_rasterize_point(BufferRgba *buf, int x, int y, ColorRgba color)
{
    if (x < 0 || x >= buf->width || y < 0 || y >= buf->height) return;

    set_pixel(buf, x, y, color);
}


// ++++ line ++++

static void d_line(BufferRgba *buf, int x0, int y0, int x1, int y1, ColorRgba color)
{
    int dx = abs(x1 - x0);
    int dy = -abs(y1 - y0);
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy, e2;

    for (;;) {
        bl_rasterize_point(buf, x0, y0, color);

        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;

        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void bl_rasterize_line(BufferRgba *buf, int x0, int y0, int x1, int y1, ColorRgba color)
{
    if (!buf || !buf->pixels) return;

    d_line(buf, (int)roundf(x0), (int)roundf(y0), (int)roundf(x1), (int)roundf(y1), color);
}


// ++++ circle ++++

static void d_circle(BufferRgba *buf, int xm, int ym, int r, ColorRgba color)
{
    // zingl's 4-quadrant

    int x = -r;
    int y = 0;
    int err = 2 - 2 * r; // bottom left to top right

    do {
        set_pixel(buf, xm - x, ym + y, color);
        set_pixel(buf, xm - y, ym - x, color);
        set_pixel(buf, xm + x, ym - y, color);
        set_pixel(buf, xm + y, ym + x, color);

        r = err;
        if (r <= y) err += ++y * 2 + 1;
        if (r > x || err > y) err += ++x * 2 + 1;
    } while (x < 0);
}

void bl_rasterize_circle(BufferRgba *buf, float x, float y, float r, ColorRgba color)
{
    if (!buf || !buf->pixels) return;

    d_circle(buf, (int)roundf(x), (int)roundf(y), r, color);
}

// ++++ triangle ++++

typedef struct {
    int minx, maxx;
    int miny, maxy;

    int a0, b0;
    int a1, b1;
    int a2, b2;

    int64_t row0, row1, row2;
    int bias0, bias1, bias2;

    float inv_area;
    bool swapped;
} TriSetup;

static int is_top_left(int ax, int ay, int bx, int by)
{
    int dx = bx - ax;
    int dy = by - ay;
    return (dy == 0 && dx > 0) || dy < 0;
}

static inline bool tri_setup(const BufferRgba *buf, int x0, int y0, int x1, int y1, int x2, int y2, TriSetup *out)
{
    int64_t area = edge(x0, y0, x1, y1, x2, y2);
    if (area == 0) return false;

    out->swapped = false;
    if (area < 0) {
        int tx = x1; x1 = x2; x2 = tx;
        int ty = y1; y1 = y2; y2 = ty;
        area = -area;
        out->swapped = true;
    }

    int minx = mini3(x0, x1, x2);
    int maxx = maxi3(x0, x1, x2);
    int miny = mini3(y0, y1, y2);
    int maxy = maxi3(y0, y1, y2);

    if (maxx < 0 || minx >= buf->width || maxy < 0 || miny >= buf->height) {
        return false;
    }

    out->minx = maxi(minx, 0);
    out->maxx = mini(maxx, buf->width - 1);
    out->miny = maxi(miny, 0);
    out->maxy = mini(maxy, buf->height - 1);

    out->bias0 = is_top_left(x1, y1, x2, y2) ? 0 : -1;
    out->bias1 = is_top_left(x2, y2, x0, y0) ? 0 : -1;
    out->bias2 = is_top_left(x0, y0, x1, y1) ? 0 : -1;

    out->a0 = y1 - y2; out->b0 = x2 - x1;
    out->a1 = y2 - y0; out->b1 = x0 - x2;
    out->a2 = y0 - y1; out->b2 = x1 - x0;

    out->row0 = edge(x1, y1, x2, y2, out->minx, out->miny) + out->bias0;
    out->row1 = edge(x2, y2, x0, y0, out->minx, out->miny) + out->bias1;
    out->row2 = edge(x0, y0, x1, y1, out->minx, out->miny) + out->bias2;

    out->inv_area = 1.0f / (float)area;
    return true;
}

static void d_tri_flat(BufferRgba *buf, int x0, int y0, int x1, int y1, int x2, int y2, ColorRgba color)
{
    TriSetup s;
    if (!tri_setup(buf, x0, y0, x1, y1, x2, y2, &s)) return;

    for (int y = s.miny; y <= s.maxy; y++) {
        int64_t w0 = s.row0, w1 = s.row1, w2 = s.row2;
        for (int x = s.minx; x <= s.maxx; x++) {
            if ((w0 | w1 | w2) >= 0) {
                set_pixel(buf, x, y, color);
            }
            w0 += s.a0; w1 += s.a1; w2 += s.a2;
        }
        s.row0 += s.b0; s.row1 += s.b1; s.row2 += s.b2;
    }
}

static void d_tri_gouraud(BufferRgba *buf, int x0, int y0, ColorRgba c0,
int x1, int y1, ColorRgba c1,
int x2, int y2, ColorRgba c2)
{
    TriSetup s;
    if (!tri_setup(buf, x0, y0, x1, y1, x2, y2, &s)) return;

    if (s.swapped) {
        ColorRgba tc = c1; c1 = c2; c2 = tc;
    }

    for (int y = s.miny; y <= s.maxy; y++) {
        int64_t w0 = s.row0, w1 = s.row1, w2 = s.row2;
        for (int x = s.minx; x <= s.maxx; x++) {
            if ((w0 | w1 | w2) >= 0) {
                float l0 = (float)(w0 - s.bias0) * s.inv_area;
                float l1 = (float)(w1 - s.bias1) * s.inv_area;
                float l2 = (float)(w2 - s.bias2) * s.inv_area;

                ColorRgba color = {
                    .r = (uint8_t)(l0 * c0.r + l1 * c1.r + l2 * c2.r + 0.5f),
                    .g = (uint8_t)(l0 * c0.g + l1 * c1.g + l2 * c2.g + 0.5f),
                    .b = (uint8_t)(l0 * c0.b + l1 * c1.b + l2 * c2.b + 0.5f),
                    .a = (uint8_t)(l0 * c0.a + l1 * c1.a + l2 * c2.a + 0.5f),
                };

                set_pixel(buf, x, y, color);
            }
            w0 += s.a0; w1 += s.a1; w2 += s.a2;
        }
        s.row0 += s.b0; s.row1 += s.b1; s.row2 += s.b2;
    }
}

static void d_tri_gouraud_z(BufferRgba *buf, BufferDepth *zb,
                            int x0, int y0, float z0, ColorRgba c0,
                            int x1, int y1, float z1, ColorRgba c1,
                            int x2, int y2, float z2, ColorRgba c2)
{
    TriSetup s;
    if (!tri_setup(buf, x0, y0, x1, y1, x2, y2, &s)) return;

    if (s.swapped){
        ColorRgba tc = c1; c1 = c2; c2 = tc;
        float tz = z1; z1 = z2; z2 = tz;
    }

    for (int y = s.miny; y <= s.maxy; y++) {
        int64_t w0 = s.row0, w1 = s.row1, w2 = s.row2;
        for (int x = s.minx; x <= s.maxx; x++) {
            if ((w0 | w1 | w2) >= 0) {
                float l0 = (float)(w0 - s.bias0) * s.inv_area;
                float l1 = (float)(w1 - s.bias1) * s.inv_area;
                float l2 = (float)(w2 - s.bias2) * s.inv_area;

                // depth use the same weight as the color
                float z = l0 * z0 + l1 * z1 + l2 * z2;

                if (depth_test_set(zb, x, y, z)) {
                    ColorRgba color = {
                        .r = (uint8_t)(l0 * c0.r + l1 * c1.r + l2 * c2.r + 0.5f),
                        .g = (uint8_t)(l0 * c0.g + l1 * c1.g + l2 * c2.g + 0.5f),
                        .b = (uint8_t)(l0 * c0.b + l1 * c1.b + l2 * c2.b + 0.5f),
                        .a = (uint8_t)(l0 * c0.a + l1 * c1.a + l2 * c2.a + 0.5f),
                    };

                    set_pixel(buf, x, y, color);
                }
            }
            w0 += s.a0; w1 += s.a1; w2 += s.a2;
        }
        s.row0 += s.b0; s.row1 += s.b1; s.row2 += s.b2;
    }
}

void bl_rasterize_tri(BufferRgba *buf, Vec2 v0, Vec2 v1, Vec2 v2, ColorRgba color)
{
    if (!buf || !buf->pixels) return;

    d_tri_flat(buf,
    (int)roundf(v0.x), (int)roundf(v0.y),
    (int)roundf(v1.x), (int)roundf(v1.y),
    (int)roundf(v2.x), (int)roundf(v2.y),
    color);
}

void bl_rasterize_tri_gouraud(BufferRgba *buf, Vec2 v0, ColorRgba c0, Vec2 v1, ColorRgba c1, Vec2 v2, ColorRgba c2)
{
    if (!buf || !buf->pixels) return;

    d_tri_gouraud(buf,
    (int)roundf(v0.x), (int)roundf(v0.y), c0,
    (int)roundf(v1.x), (int)roundf(v1.y), c1,
    (int)roundf(v2.x), (int)roundf(v2.y), c2);
}

void bl_rasterize_tri_gouraud_z(BufferRgba *buf, BufferDepth *zb,
                                Vec3 v0, ColorRgba c0,
                                Vec3 v1, ColorRgba c1,
                                Vec3 v2, ColorRgba c2)
{
    // like bl_rasterize_tri_gouraud, but each vertex also
    // has a depth (0 near .. 1 far) and pixel only written
    // if it is closer than what zb holds. zb must the same
    // size as buf.

    if (!buf || !buf->pixels || !zb || !zb->depth) return;
    if (zb->width != buf->width || zb->height != buf->height) return;

    d_tri_gouraud_z(buf, zb,
    (int)roundf(v0.x), (int)roundf(v0.y), v0.z, c0,
    (int)roundf(v1.x), (int)roundf(v1.y), v1.z, c1,
    (int)roundf(v2.x), (int)roundf(v2.y), v2.z, c2);
}
