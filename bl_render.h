#ifndef BLIP_RENDER_H
#define BLIP_RENDER_H

#include "bl_utils.h"
#include "bl_vec.h"
#include "bl_mat.h"
#include "bl_geom.h"
#include "bl_geom3d.h"
#include "bl_buffer.h"
#include "bl_camera.h"


// a vertex as the renderer carries it,
// a position plus the attributes that go with it
typedef struct {
    Vec3 pos;
    ColorRgba color;
} Vertex;

// a triangle whose corners are Vertex, so each
// corner has a position and a color
typedef struct {
    Vertex a, b, c;
} Tri;


// fb must come from bl_create_framebuffer, which guarantees the color
// and depth buffers are the same size
int bl_render_tri(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist, Tri t);


// ++++ clip ++++

static inline int clip_in_front(Vec4 c)
{
    // 1 if a clip-space point is in front of the near plane, so clip_to_screen
    // can divide by w.
    // the near plane is where z = -w (opengl-style depth), a point exactly on it
    // counts as in front.
    // w must also be positive: at w = 0 the divide blows up, and at w < 0 the point
    // is behind the camera and would come out mirrored. x and y are ignored
    // this does not test the far plane or the sides.

    return c.w > 0.0f && c.z >= -c.w;
}

// which of six view-volume planes a clip-space point is outside, as
// bits (0 = inside).
// the volume is -w <= x <= w, -w <= y <= w, -w <z <= w. boundaries count as inside
// these are plain linear test, so they are valid for any w, including w <= 0.
// the degenerate point (0,0,0,0) gives 0. use clip_in_front too before clip_to_screen.
enum {
    CLIP_LEFT   = 1 << 0,   // x < -w
    CLIP_RIGHT  = 1 << 1,   // x >  w
    CLIP_BOTTOM = 1 << 2,   // y < -w
    CLIP_TOP    = 1 << 3,   // y >  w
    CLIP_NEAR   = 1 << 4,   // z < -w
    CLIP_FAR    = 1 << 5    // z >  w
};

static inline int clip_outcode(Vec4 c)
{
    int code = 0;
    if (c.x < -c.w) code |= CLIP_LEFT;
    if (c.x >  c.w) code |= CLIP_RIGHT;
    if (c.y < -c.w) code |= CLIP_BOTTOM;
    if (c.y >  c.w) code |= CLIP_TOP;
    if (c.z < -c.w) code |= CLIP_NEAR;
    if (c.z >  c.w) code |= CLIP_FAR;
    return code;
}

static inline int tri_clip_reject(Vec4 a, Vec4 b, Vec4 c)
{
    // 1 if the whole triangle is outside the view volume and can
    // be skipped, 0 if it might be visible.
    // a, b, c are clip-space vertices (before the divide by w).
    // only a yes is certain. a 0 means this test cannot tell, because
    // a triangle can be outside the volume without all three vertices
    // being outside the same single plane.

    return (clip_outcode(a) & clip_outcode(b) & clip_outcode(c)) != 0;
}

static inline Vec3 clip_to_screen(Vec4 clip, float width, float height)
{
    // clip space -> screen space.
    // divides by w, then maps NDC x and y from -1..+1 to 0..width and 0..height
    // y is flipped, because screen y points down while NDC y points up
    // z is the depth, 0 at the near plane and 1 at the far plane
    // the caller must reject w <= 0 (at or behind camera) before calling this

    float inv_w = 1.0f / clip.w;
    float nx = clip.x * inv_w;
    float ny = clip.y * inv_w;
    float nz = clip.z * inv_w;

    return vec3(
        (nx * 0.5f + 0.5f) * width,
        (1.0f - (ny * 0.5f + 0.5f)) * height,
        nz * 0.5f + 0.5f
    );
}

static inline int tri_is_front(Vec3 a, Vec3 b, Vec3 c)
{
    // 1 if the triangle faces the camera, 0 if it
    // faces away or has no area.
    // a, b, c are screen-space vertices (y down).
    // front = ccw as seen on the display, which is
    // negative tri_area2 in y-down coordinates.
    // z is ignored.

    Triangle t = {vec2(a.x, a.y), vec2(b.x, b.y), vec2(c.x, c.y)};
    return tri_area2(t) < 0.0f;
}


// ++++ vertex ++++

static inline Vertex vertex(Vec3 pos, ColorRgba color)
{
    return (Vertex){pos, color};
}

static inline Vertex vertex_lerp(Vertex a, Vertex b, float t)
{
    // blend position and color with the same t, so a cut point
    // gets the color of its place on edge.
    // the position extrapolates for t outside 0..1, the color
    // clamps (see color_lerp)

    return (Vertex){
        vec3_lerp(a.pos, b.pos, t),
        color_lerp(a.color, b.color, t)
    };
}


// ++++ tri ++++

static inline int tri_clip_plane(Tri t, Plane pl, Tri out[2])
{
    // tri3_clip_plane (geom) for vertices that carry a color: keeps the
    // part in front of the plane (distance >= 0), writes it to out
    // and returns 0, 1, or 2 triangles. a cut point gets the position
    // and the color blended at the crossing, using the same t.
    // the winding is kept, and so is the rule that a vertex exactly
    // on the plane is in front, so touching from behind gives 0.

    Vertex v[3] = {t.a, t.b, t.c};
    float d[3] = {plane_dist(pl, t.a.pos), plane_dist(pl, t.b.pos), plane_dist(pl, t.c.pos)};

    Vertex poly[4];
    int n = 0;

    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;

        if (d[i] >= 0.0f) poly[n++] = v[i];

        if ((d[i] < 0.0f && d[j] > 0.0f) || (d[i] > 0.0f && d[j] < 0.0f)) {
            poly[n++] = vertex_lerp(v[i], v[j], plane_edge_t(pl, v[i].pos, v[j].pos));
        }
    }

    if (n < 3) return 0;

    out[0] = (Tri){poly[0], poly[1], poly[2]};
    if (n == 3) return 1;

    out[1] = (Tri){poly[0], poly[2], poly[3]};
    return 2;
}


static inline int tri_to_screen(Tri t, Mat4 proj, float width, float height, Tri *out)
{
    // projects a view-space triangle to screen space: each vertex
    // goes through proj, the divide by w, and clip_to_screen. the color
    // is carried along unchanged. returns 1 on success, and 0 if any
    // vertex has w <= 0 (at or behind camera).
    // it does not cull back faces and does not clip. cut againts the near
    // plane first (tri_clip_plane), which guarantees w > 0 for
    // everything that is left.
    // only w > 0 is tested, not clip_in_front: a cut point can land
    // rounding error in front of the near plane, and testing z >= -w
    // would then throw away a triangle that was just clipped correctly.

    Vertex v[3] = {t.a, t.b, t.c};
    Vertex s[3];

    for (int i = 0; i < 3; i++) {
        Vec4 clip = mat4_mul_vec4(proj, vec4(v[i].pos.x, v[i].pos.y, v[i].pos.z, 1.0f));
        if (clip.w <= 0.0f) return 0;
        s[i] = vertex(clip_to_screen(clip, width, height), v[i].color);
    }

    *out = (Tri){s[0], s[1], s[2]};
    return 1;
}

#endif // BLIP_RENDER_H
