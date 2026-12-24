// draw3.c

#include "bl_draw3.h"
#include "bl_vec.h"
#include "bl_mat.h"

int bl_draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist,
              const Triangle3 cube[12], const ColorRgba face_color[6])
{
    int drawn = 0;
    for (int i = 0; i < 12; i++) {
        ColorRgba c = face_color[i / 2];
        Tri t = {
            vertex(cube[i].a, c),
            vertex(cube[i].b, c),
            vertex(cube[i].c, c)
        };
        drawn += bl_render_tri(fb, modelview, proj, near_dist, t);
    }

    return drawn;
}
