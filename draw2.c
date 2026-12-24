// draw2.c


#include "bl_draw2.h"


static BufferRgba *active_buf = NULL;

void bl_draw_bind_buffer(BufferRgba *buf)
{
    active_buf = buf;
}

BufferRgba *bl_draw_get_buffer(void)
{
    return active_buf;
}

void bl_draw_line(Segment s, ColorRgba color)
{
    if (!active_buf) return;

    bl_rasterize_line(active_buf, s.a.x, s.a.y, s.b.x, s.b.y, color);
}

void bl_draw_rect(Rect r, ColorRgba color)
{
    if (!active_buf) return;

    Segment out[4];
    rect_edges(r, out);

    for (int i = 0; i < 4; i++) {
        bl_rasterize_line(active_buf,
        out[i].a.x, out[i].a.y,
        out[i].b.x, out[i].b.y,
        color);
    }
}

void bl_draw_tri(Triangle t, ColorRgba color)
{
    if (!active_buf) return;

    bl_rasterize_line(active_buf, t.a.x, t.a.y, t.b.x, t.b.y, color);
    bl_rasterize_line(active_buf, t.b.x, t.b.y, t.c.x, t.c.y, color);
    bl_rasterize_line(active_buf, t.c.x, t.c.y, t.a.x, t.a.y, color);
}

void bl_draw_circle(Circle c, ColorRgba color)
{
    if (!active_buf) return;

    bl_rasterize_circle(active_buf, c.center.x, c.center.y, c.radius, color);
}
