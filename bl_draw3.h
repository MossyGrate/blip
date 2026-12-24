#ifndef BLIP_DRAW3_H
#define BLIP_DRAW3_H


// 3d draw


#include "bl_common.h"
#include "bl_raster.h"
#include "bl_render.h"


int bl_draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist,
              const Triangle3 cube[12], const ColorRgba face_color[6]);


#endif // BLIP_DRAW3_H
