#ifndef BLIP_GEOM3D_H
#define BLIP_GEOM3D_H

#include "bl_common.h"
#include "bl_math3d.h"


// a plane: the points p where dot(n, p) + d == 0, n must be unit length.
// the side the normal points to is the front (positive distance)
typedef struct {
    Vec3 n;
    float d;
} Plane;

typedef struct {
    Vec3 a, b, c;
} Triangle3;


// ++++ plane ++++

static inline float plane_dist(Plane pl, Vec3 p)
{
    // signed distance from p to the plane: positive in front, negative behind,
    // 0 on the plane. it is a true distance only if the plane's normal is
    // unit length. a longer normal scales the result
    return vec3_dot(pl.n, p) + pl.d;
}

static inline Plane plane_from_point_normal(Vec3 point, Vec3 normal)
{
    // the plane through point whose font faces along normal.
    // normal does not have to be unit length, it is normalized.
    // a zero normal has no direction, so it gives n = (0,0,0)
    // and d = 0, and plane_dist is 0 everywhere
    Vec3 n = vec3_normalize(normal);
    return (Plane){ n, -vec3_dot(n, point) };
}

static inline float plane_edge_t(Plane pl, Vec3 a, Vec3 b)
{
    // where the segment a-b meets the plane, as a fraction t
    // along it: the point is a + t * (b - a)
    // when a and b are on opposite sides (or one is on the plane), t is in 0..1.
    // when both ends are at the same distance (parallel to the plane, or
    // lying in it) there is no single crossing, and it returns 0.
    // when both ends are on the same side, t falls outside 0..1 (the line
    // would meet the plane beyond the segment), so only call it for edges
    // the mask says are cut.
    // the same t interpolates any other per-vertex value to the cut point
    float da = plane_dist(pl, a);
    float db = plane_dist(pl, b);
    float denom = da - db;
    return (denom != 0.0f) ? da / denom : 0.0f;
}


// +++ tris +++

static inline Vec3 tri3_normal(Triangle3 t)
{
    // unit normal of the triangle. right-handed, ccw front: the normal
    // points toward the side from which a, b, c look ccw (front face).
    // a degenerate triangle has no normal and returns (0,0,0)
    return vec3_normalize(vec3_cross(vec3_sub(t.b, t.a), vec3_sub(t.c, t.a)));
}

static inline void quad3_tris(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Triangle3 out[2])
{
    // splits a quad into two triangles that share the diagonal a-c.
    // a, b, c, d go around the quad in order, ccw as seen from the front,
    // so both triangles keep that winding and both normals point the same way.
    // assumes the quad is planar and convex. writes exactly 2 triangles to out.
    out[0] = (Triangle3){a, b, c};
    out[1] = (Triangle3){a, c, d};
}

static inline void cube3_tris(float size, Triangle3 out[12])
{
    // writes the 12 triangles of an axis-aligned cube with the given
    // centered on the origin.
    // move, turn or resize it afterwards with mat4_trs. every triangle
    // is wound counter-clockwise as seen from the outside, so every
    // normal points away from the center.
    // order: two triangles each for +x, -x, +y, -y, +z, -z.
    float h = size * 0.5f;

    // each face: four corners going counter-clockwise
    // +x
    quad3_tris(vec3( h,-h, h), vec3( h,-h,-h), vec3( h, h,-h), vec3( h, h, h), out + 0);
    // -x
    quad3_tris(vec3(-h,-h,-h), vec3(-h,-h, h), vec3(-h, h, h), vec3(-h, h,-h), out + 2);
    // +y
    quad3_tris(vec3(-h, h, h), vec3( h, h, h), vec3( h, h,-h), vec3(-h, h,-h), out + 4);
    // -y
    quad3_tris(vec3(-h,-h,-h), vec3( h,-h,-h), vec3( h,-h, h), vec3(-h,-h, h), out + 6);
    // +z
    quad3_tris(vec3(-h,-h, h), vec3( h,-h, h), vec3( h, h, h), vec3(-h, h, h), out + 8);
    // -z
    quad3_tris(vec3( h,-h,-h), vec3(-h,-h,-h), vec3(-h, h,-h), vec3( h, h,-h), out + 10);
}

static inline int tri3_behind_mask(Triangle3 t, Plane pl)
{
    // which vertices of t are behind the plane, as bits,
    // bit 0 = a, bit 1 = b, bit 2 = c.
    // behind means a negative distance. a vertex exactly on the plane
    // count as in front, the same inclusive rule as clip_in_front
    // 0 = fully in front (keep as is), 7 = fully bheind (drop),
    // anythin else = the plane cuts it
    int m = 0;
    if (plane_dist(pl, t.a) < 0.0f) m |= 1;
    if (plane_dist(pl, t.b) < 0.0f) m |= 2;
    if (plane_dist(pl, t.c) < 0.0f) m |= 4;
    return m;
}

static inline int tri3_clip_plane(Triangle3 t, Plane pl, Triangle3 out[2])
{
    // keeps the part of t that is in front of the plane (distance >= 0),
    // writes it to out, returns how many triangles that is: 0 (nothing in front),
    // 1, or 2 (one corner cut off leaves a quad, split in two).
    // the surviving triangles keep t's winding, so their normals point
    // the same way as t's.
    // a cut point is made only where an edge goes strictly from
    // one side to the other. a vertex exactly on the plane is just kept,
    // so a triangle that only touches the plane from behind (at a point, or
    // along an edge) gives 0 and not a zero-area sliver.

    Vec3 v[3] = {t.a, t.b, t.c};
    float d[3] = {plane_dist(pl, t.a), plane_dist(pl, t.b), plane_dist(pl, t.c)};

    Vec3 poly[4];  // a plane adds at most one vertex to a triangle
    int n = 0;

    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;

        if (d[i] >= 0.0f) poly[n++] = v[i];

        if ((d[i] < 0.0f && d[j] > 0.0f) || (d[i] > 0.0f && d[j] < 0.0f)) {
            poly[n++] = vec3_lerp(v[i], v[j], plane_edge_t(pl, v[i], v[j]));
        }
    }

    if (n < 3) return 0;

    out[0] = (Triangle3){poly[0], poly[1], poly[2]};
    if (n == 3) return 1;

    out[1] = (Triangle3){poly[0], poly[2], poly[3]};
    return 2;
}


#endif // BLIP_GEOM3D_H
