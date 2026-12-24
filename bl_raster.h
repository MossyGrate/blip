#ifndef BLIP_RASTER_H
#define BLIP_RASTER_H

// rasterizer

#include "bl_common.h"
#include "bl_utils.h"
#include "bl_buffer.h"

void bl_rasterize_point(BufferRgba *buf, int x, int y, ColorRgba color);
void bl_rasterize_line(BufferRgba *buf, int x0, int y0, int x1, int y1, ColorRgba color);

void bl_rasterize_circle(BufferRgba *buf, float x, float y, float r, ColorRgba color);

void bl_rasterize_tri(BufferRgba *buf, Vec2 v0, Vec2 v1, Vec2 v2, ColorRgba color);

void bl_rasterize_tri_gouraud(BufferRgba *buf,
                              Vec2 v0, ColorRgba c0,
                              Vec2 v1, ColorRgba c1,
                              Vec2 v2, ColorRgba c2);

void bl_rasterize_tri_gouraud_z(BufferRgba *buf, BufferDepth *zb,
                                Vec3 v0, ColorRgba c0,
                                Vec3 v1, ColorRgba c1,
                                Vec3 v2, ColorRgba c2);

#endif // BLIP_RASTER_H
