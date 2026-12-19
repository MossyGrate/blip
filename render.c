// render.c

#include "bl_render.h"
#include "bl_raster.h"

int bl_render_tri(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist, Tri t)
{
    // draws one triangle into buf: model space -> view space -> cut at
    // the near plane -> projection and viewport -> back-face cull ->
    // gouraud fill. returns how many triangles were drawn: 0 (culled or
    // out of view), 1, or 2 (the near-plane cut split it).
    // modelview is the model matrix and the view matrix multiplied
    // (view * model). near_dist must be the same near distance that proj
    // was built with

    if (!fb || !fb->color || !fb->color->pixels || !fb->depth || !fb->depth->depth) return 0;

    BufferRgba *buf = fb->color;
    BufferDepth *zbuf = fb->depth;

    // model space -> view space
    Tri v = {
        vertex(mat4_mul_point(modelview, t.a.pos), t.a.color),
        vertex(mat4_mul_point(modelview, t.b.pos), t.b.color),
        vertex(mat4_mul_point(modelview, t.c.pos), t.c.color)
    };

    // near-plane clip
    // front of near plane is z < -near_dist
    Plane near_plane = plane_from_point_normal(vec3(0, 0, -near_dist), vec3(0, 0, -1));
    Tri clipped[2];
    int n = tri_clip_plane(v, near_plane, clipped);

    int drawn = 0;
    for (int i = 0; i < n; i++) {
        // project -> clip -> screen space
        Tri s;
        if (!tri_to_screen(clipped[i], proj, (float)buf->width, (float)buf->height, &s)) continue;

        // back-face cull
        if (!tri_is_front(s.a.pos, s.b.pos, s.c.pos)) continue;

        bl_rasterize_tri_gouraud_z(buf, zbuf, s.a.pos, s.a.color, s.b.pos, s.b.color, s.c.pos, s.c.color);

        drawn++;
    }

    return drawn;
}
