#ifndef BLIP_DRAW2_H
#define BLIP_DRAW2_H

// 2d draw

#include "bl_common.h"
#include "bl_geom.h"
#include "bl_raster.h"

// buffer binding
void bl_draw_bind_buffer(BufferRgba *buf);
BufferRgba *bl_draw_get_buffer(void);

void bl_draw_line(Segment s, ColorRgba color);
void bl_draw_rect(Rect r, ColorRgba color);
void bl_draw_tri(Triangle t, ColorRgba color);
void bl_draw_circle(Circle c, ColorRgba color);

#endif // BLIP_DRAW2_H
