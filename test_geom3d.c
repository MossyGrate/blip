#include <stdio.h>

#include "bl_test.h"
#include "bl_geom3d.h"

static float sum_cross_len(const Triangle3 *t, int n);
static float sum_volume6(const Triangle3 *t, int n);
static Triangle3 tz(float za, float zb, float zc);

static void check_plane_dist(void);
static void check_plane_from_point_normal(void);
static void check_tri3_normal(void);
static void check_quad3_tris(void);
static void check_cube3_tris(void);
static void check_tri3_behind_mask(void);
static void check_plane_edge_t(void);
static void check_tri3_clip_plane(void);

int main(void)
{
    check_plane_dist();
    check_plane_from_point_normal();
    check_tri3_normal();
    check_quad3_tris();
    check_cube3_tris();
    check_tri3_behind_mask();
    check_plane_edge_t();
    check_tri3_clip_plane();

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}


static float sum_cross_len(const Triangle3 *t, int n)
{
    // sum of the twice triangle areas (each cross
    // length is 2 * area)
    float s = 0.0f;
    for (int i = 0; i < n; i++) {
        s += vec3_len(vec3_cross(vec3_sub(t[i].b, t[i].a), vec3_sub(t[i].c, t[i].a)));
    }
    return s;
}

static float sum_volume6(const Triangle3 *t, int n)
{
    // six times the signe volume of a closed mesh
    // (the sum of dot(a, cross(b, c)) over the triangles).
    // positive when every triangle faces outward
    float s = 0.0f;
    for (int i = 0; i < n; i++) {
        s += vec3_dot(t[i].a, vec3_cross(t[i].b, t[i].c));
    }
    return s;
}

static Triangle3 tz(float za, float zb, float zc)
{
    return (Triangle3){vec3(0,0,za), vec3(1,0,zb), vec3(0,1,zc)};
}

static void check_plane_dist(void)
{
    // the xy plane (z = 0), normal +z
    Plane xy = { vec3(0,0,1), 0 };
    CHECK_NEAR(plane_dist(xy, vec3(1,2,3)), 3.0f);
    CHECK_NEAR(plane_dist(xy, vec3(1,2,-3)), -3.0f);
    CHECK_NEAR(plane_dist(xy, vec3(5,5,0)), 0.0f);

    // the plane z = 2: d is minus the offset along the normal
    Plane z2 = { vec3(0,0,1), -2 };
    CHECK_NEAR(plane_dist(z2, vec3(0,0,5)), 3.0f);
    CHECK_NEAR(plane_dist(z2, vec3(0,0,2)), 0.0f);
    CHECK_NEAR(plane_dist(z2, vec3(0,0,0)), -2.0f);

    // the plane x = -1, normal +x
    Plane xm = { vec3(1,0,0), 1 };
    CHECK_NEAR(plane_dist(xm, vec3(0,0,0)), 1.0f);
    CHECK_NEAR(plane_dist(xm, vec3(-1,7,7)), 0.0f);
    CHECK_NEAR(plane_dist(xm, vec3(-3,0,0)), -2.0f);

    // the same plane z = 2 with the normal flipped: same places, opposite signs
    Plane z2f = { vec3(0,0,-1), 2 };
    CHECK_NEAR(plane_dist(z2f, vec3(0,0,5)), -3.0f);
    CHECK_NEAR(plane_dist(z2f, vec3(0,0,0)), 2.0f);

    // a tilted plane through (3,4,0): normal (0.6, 0.8, 0) is unit length, and dot(n, (3,4,0)) = 5
    Plane tilt = { vec3(0.6f, 0.8f, 0), -5 };
    CHECK_NEAR(plane_dist(tilt, vec3(3,4,0)), 0.0f);
    CHECK_NEAR(plane_dist(tilt, vec3(6,8,0)), 5.0f);        // 5 along the normal
    CHECK_NEAR(plane_dist(tilt, vec3(0,0,0)), -5.0f);
    CHECK_NEAR(plane_dist(tilt, vec3(0,0,100)), -5.0f);     // moving along the plane changes nothing

    // the near plane in view space: z = -1, the camera looks down -z, so the front is z < -1
    Plane near = { vec3(0,0,-1), -1 };
    CHECK_NEAR(plane_dist(near, vec3(0,0,-2)), 1.0f);       // in view
    CHECK_NEAR(plane_dist(near, vec3(0,0,-1)), 0.0f);       // on the plane
    CHECK_NEAR(plane_dist(near, vec3(0,0,0)), -1.0f);       // at the camera: cut off
    CHECK_NEAR(plane_dist(near, vec3(0,0,1)), -2.0f);       // behind the camera

    // the distance is linear along a line, so the midpoint's distance is the average.
    // this is what lets the clip find where an edge crosses the plane
    Vec3 a = vec3(0,0,0);
    Vec3 b = vec3(0,0,4);
    float da = plane_dist(z2, a);
    float db = plane_dist(z2, b);
    float dm = plane_dist(z2, vec3_scale(vec3_add(a, b), 0.5f));
    CHECK_NEAR(dm, 0.5f * (da + db));
    CHECK_NEAR(dm, 0.0f);
}

static void check_plane_from_point_normal(void)
{
    Plane pl;

    // through the origin, facing +z
    pl = plane_from_point_normal(vec3(0,0,0), vec3(0,0,1));
    CHECK_VEC3(pl.n, 0,0,1);
    CHECK_NEAR(pl.d, 0.0f);

    // through (0,0,2), facing +z: the same plane as the hand-built z = 2
    pl = plane_from_point_normal(vec3(0,0,2), vec3(0,0,1));
    CHECK_VEC3(pl.n, 0,0,1);
    CHECK_NEAR(pl.d, -2.0f);

    // a longer normal is normalized, so the result does not change
    pl = plane_from_point_normal(vec3(0,0,2), vec3(0,0,5));
    CHECK_VEC3(pl.n, 0,0,1);
    CHECK_NEAR(pl.d, -2.0f);

    // flipping the normal flips d too: the same place, the opposite front
    pl = plane_from_point_normal(vec3(0,0,2), vec3(0,0,-1));
    CHECK_VEC3(pl.n, 0,0,-1);
    CHECK_NEAR(pl.d, 2.0f);

    // a tilted plane: normal (3,4,0) has length 5, so n = (0.6, 0.8, 0) and d = -5
    pl = plane_from_point_normal(vec3(3,4,0), vec3(3,4,0));
    CHECK_VEC3(pl.n, 0.6f, 0.8f, 0);
    CHECK_NEAR(pl.d, -5.0f);

    // the point you gave is on the plane, for any point and any normal
    pl = plane_from_point_normal(vec3(1,2,3), vec3(4,-5,6));
    CHECK_NEAR(plane_dist(pl, vec3(1,2,3)), 0.0f);

    // the stored normal is always unit length
    CHECK_NEAR(vec3_len(pl.n), 1.0f);

    // distance along the normal: moving 4 in front gives +4, moving 1 behind gives -1
    pl = plane_from_point_normal(vec3(1,2,3), vec3(0,0,2));
    CHECK_NEAR(plane_dist(pl, vec3(1,2,7)), 4.0f);
    CHECK_NEAR(plane_dist(pl, vec3(1,2,2)), -1.0f);

    // moving along the plane changes nothing
    pl = plane_from_point_normal(vec3(1,2,3), vec3(0,0,1));
    CHECK_NEAR(plane_dist(pl, vec3(100,-50,3)), 0.0f);

    // a zero normal has no direction
    pl = plane_from_point_normal(vec3(1,2,3), vec3(0,0,0));
    CHECK_VEC3(pl.n, 0,0,0);
    CHECK_NEAR(pl.d, 0.0f);
    CHECK_NEAR(plane_dist(pl, vec3(5,5,5)), 0.0f);

    // the view-space near plane at z = -1, facing -z: the same as the one built by hand last time
    pl = plane_from_point_normal(vec3(0,0,-1), vec3(0,0,-1));
    CHECK_VEC3(pl.n, 0,0,-1);
    CHECK_NEAR(pl.d, -1.0f);
}

static void check_tri3_normal(void)
{
    // counter-clockwise in the xy plane, seen from +z: the normal points at the viewer
    Triangle3 t = { vec3(0,0,0), vec3(1,0,0), vec3(0,1,0) };
    CHECK_VEC3(tri3_normal(t), 0, 0, 1);

    // swapping two vertices flips it
    Triangle3 tr = { vec3(0,0,0), vec3(0,1,0), vec3(1,0,0) };
    CHECK_VEC3(tri3_normal(tr), 0, 0, -1);

    // the other two planes
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(0,0,0), vec3(0,0,1), vec3(1,0,0) }), 0, 1, 0);
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(0,0,0), vec3(0,1,0), vec3(0,0,1) }), 1, 0, 0);

    // size and position do not matter, only the shape's orientation
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(0,0,0), vec3(5,0,0), vec3(0,5,0) }), 0, 0, 1);
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(10,20,30), vec3(11,20,30), vec3(10,21,30) }), 0, 0, 1);

    // a tilted triangle: edges (1,0,0) and (0,1,1) cross to (0,-1,1), length sqrt(2)
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(0,0,0), vec3(1,0,0), vec3(0,1,1) }), 0, -0.70710678f, 0.70710678f);

    // an arbitrary triangle: the normal is unit length and perpendicular to both edges
    Triangle3 g = { vec3(1,2,3), vec3(4,-1,2), vec3(0,5,7) };
    Vec3 n = tri3_normal(g);
    CHECK_NEAR(vec3_len(n), 1.0f);
    CHECK_NEAR(vec3_dot(n, vec3_sub(g.b, g.a)), 0.0f);
    CHECK_NEAR(vec3_dot(n, vec3_sub(g.c, g.a)), 0.0f);

    // no area, no normal: collinear points and a repeated point
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(0,0,0), vec3(1,1,1), vec3(2,2,2) }), 0, 0, 0);
    CHECK_VEC3(tri3_normal((Triangle3){ vec3(1,1,1), vec3(1,1,1), vec3(5,5,5) }), 0, 0, 0);

    // facing the camera: the normal points toward an eye on the front side
    Vec3 front_eye = vec3(0, 0, 5);
    Vec3 back_eye = vec3(0, 0, -5);
    CHECK(vec3_dot(tri3_normal(t), vec3_sub(front_eye, t.a)) > 0.0f);
    CHECK(vec3_dot(tri3_normal(t), vec3_sub(back_eye, t.a)) < 0.0f);
}

static void check_quad3_tris(void)
{
    Triangle3 t[2];

    // unit square in the xy plane, counter-clockwise as seen from +z
    quad3_tris(vec3(0,0,0), vec3(1,0,0), vec3(1,1,0), vec3(0,1,0), t);
    CHECK_VEC3(t[0].a, 0,0,0);
    CHECK_VEC3(t[0].b, 1,0,0);
    CHECK_VEC3(t[0].c, 1,1,0);
    CHECK_VEC3(t[1].a, 0,0,0);
    CHECK_VEC3(t[1].b, 1,1,0);
    CHECK_VEC3(t[1].c, 0,1,0);
    CHECK_VEC3(tri3_normal(t[0]), 0,0,1);
    CHECK_VEC3(tri3_normal(t[1]), 0,0,1);

    // the corners in the opposite order flip both normals
    quad3_tris(vec3(0,0,0), vec3(0,1,0), vec3(1,1,0), vec3(1,0,0), t);
    CHECK_VEC3(tri3_normal(t[0]), 0,0,-1);
    CHECK_VEC3(tri3_normal(t[1]), 0,0,-1);

    // a quad facing +x
    quad3_tris(vec3(0,0,0), vec3(0,1,0), vec3(0,1,1), vec3(0,0,1), t);
    CHECK_VEC3(tri3_normal(t[0]), 1,0,0);
    CHECK_VEC3(tri3_normal(t[1]), 1,0,0);

    // position does not change the normals
    quad3_tris(vec3(10,20,30), vec3(11,20,30), vec3(11,21,30), vec3(10,21,30), t);
    CHECK_VEC3(tri3_normal(t[0]), 0,0,1);
    CHECK_VEC3(tri3_normal(t[1]), 0,0,1);

    // a 2 x 3 rectangle (area 6): each triangle is half of it, so each cross length is 6
    quad3_tris(vec3(0,0,0), vec3(2,0,0), vec3(2,3,0), vec3(0,3,0), t);
    CHECK_NEAR(vec3_len(vec3_cross(vec3_sub(t[0].b, t[0].a), vec3_sub(t[0].c, t[0].a))), 6.0f);
    CHECK_NEAR(vec3_len(vec3_cross(vec3_sub(t[1].b, t[1].a), vec3_sub(t[1].c, t[1].a))), 6.0f);
}

static void check_cube3_tris(void)
{
    Triangle3 t[12];
    cube3_tris(2.0f, t);

    // two triangles per face, in the order +x, -x, +y, -y, +z, -z
    Vec3 face[6] = { vec3(1,0,0), vec3(-1,0,0), vec3(0,1,0), vec3(0,-1,0), vec3(0,0,1), vec3(0,0,-1) };
    for (int i = 0; i < 12; i++) {
        Vec3 f = face[i / 2];
        CHECK_VEC3(tri3_normal(t[i]), f.x, f.y, f.z);
    }

    // every normal points away from the center
    for (int i = 0; i < 12; i++) {
        Vec3 centroid = vec3_scale(vec3_add(vec3_add(t[i].a, t[i].b), t[i].c), 1.0f / 3.0f);
        CHECK(vec3_dot(tri3_normal(t[i]), centroid) > 0.0f);
    }

    // every vertex is a corner: squared distance from the center is 3 * h * h = 3
    for (int i = 0; i < 12; i++) {
        CHECK_NEAR(vec3_len_sq(t[i].a), 3.0f);
        CHECK_NEAR(vec3_len_sq(t[i].b), 3.0f);
        CHECK_NEAR(vec3_len_sq(t[i].c), 3.0f);
    }

    // surface area 6 * 2 * 2 = 24, so the cross lengths add up to 48
    CHECK_NEAR(sum_cross_len(t, 12), 48.0f);

    // volume 2 * 2 * 2 = 8, so six times the volume is 48
    CHECK_NEAR(sum_volume6(t, 12), 48.0f);

    // side length 4: area 96 (cross lengths 192), volume 64 (six times it, 384)
    Triangle3 u[12];
    cube3_tris(4.0f, u);
    CHECK_NEAR(sum_cross_len(u, 12), 192.0f);
    CHECK_NEAR(sum_volume6(u, 12), 384.0f);
}

static void check_tri3_behind_mask(void)
{
    Plane pl = { vec3(0,0,1), -2 };        // z = 2, front is z > 2

    // nothing behind, everything behind, and a triangle lying on the plane
    CHECK(tri3_behind_mask(tz(3,3,3), pl) == 0);
    CHECK(tri3_behind_mask(tz(0,0,0), pl) == 7);
    CHECK(tri3_behind_mask(tz(2,2,2), pl) == 0);

    // one vertex behind: each position gives its own bit
    CHECK(tri3_behind_mask(tz(0,3,3), pl) == 1);
    CHECK(tri3_behind_mask(tz(3,0,3), pl) == 2);
    CHECK(tri3_behind_mask(tz(3,3,0), pl) == 4);

    // two vertices behind
    CHECK(tri3_behind_mask(tz(0,0,3), pl) == 3);
    CHECK(tri3_behind_mask(tz(0,3,0), pl) == 5);
    CHECK(tri3_behind_mask(tz(3,0,0), pl) == 6);

    // a vertex on the plane is in front: only the two below it are behind
    CHECK(tri3_behind_mask(tz(2,0,0), pl) == 6);

    // flipping the plane swaps front and behind: z = 2 facing -z
    Plane flip = { vec3(0,0,-1), 2 };
    CHECK(tri3_behind_mask(tz(3,3,3), flip) == 7);
    CHECK(tri3_behind_mask(tz(0,0,0), flip) == 0);
    CHECK(tri3_behind_mask(tz(0,3,3), flip) == 6);

    // the view-space near plane at z = -1, facing -z: the camera looks down -z
    Plane near = { vec3(0,0,-1), -1 };
    CHECK(tri3_behind_mask(tz(-2,-3,-2), near) == 0);     // all in view
    CHECK(tri3_behind_mask(tz(-2,0,1), near) == 6);       // one in view, two at or behind the camera

    // only the distance along the normal matters, not x or y
    CHECK(tri3_behind_mask((Triangle3){ vec3(100,-50,0), vec3(-7,8,3), vec3(0,0,3) }, pl) == 1);
}

static void check_plane_edge_t(void)
{
    Plane z2 = { vec3(0,0,1), -2 };        // z = 2, front is z > 2

    // straddling the plane along the z axis: the distances are (-2, 2), (2, -2), (-2, 1) and (-1, 4)
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,0), vec3(0,0,4)), 0.5f);
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,4), vec3(0,0,0)), 0.5f);
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,0), vec3(0,0,3)), 2.0f / 3.0f);
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,1), vec3(0,0,6)), 0.2f);

    // a slanted edge: only the distance along the normal sets t, and the point lands on the plane
    Vec3 a = vec3(0,0,0);
    Vec3 b = vec3(4,8,4);
    float t = plane_edge_t(z2, a, b);
    CHECK_NEAR(t, 0.5f);
    CHECK_VEC3(vec3_lerp(a, b, t), 2, 4, 2);

    // an end exactly on the plane: t is 0 at a, 1 at b
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,2), vec3(0,0,5)), 0.0f);
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,0), vec3(0,0,2)), 1.0f);

    // the view-space near plane at z = -1, facing -z
    Plane near = { vec3(0,0,-1), -1 };
    CHECK_NEAR(plane_edge_t(near, vec3(0,0,1), vec3(0,0,-3)), 0.5f);
    a = vec3(1,2,0);
    b = vec3(1,2,-4);
    t = plane_edge_t(near, a, b);
    CHECK_NEAR(t, 0.25f);
    CHECK_VEC3(vec3_lerp(a, b, t), 1, 2, -1);

    // flipping the plane flips both distances, so t does not change
    Plane z2f = { vec3(0,0,-1), 2 };
    CHECK_NEAR(plane_edge_t(z2f, vec3(0,0,0), vec3(0,0,3)), 2.0f / 3.0f);

    // a tilted plane through (1,2,3): the ends are on opposite sides, and the cut lands on the plane
    Plane g = plane_from_point_normal(vec3(1,2,3), vec3(4,-5,6));
    a = vec3(5,1,-2);                       // 4*4 - 5*(-1) + 6*(-5) = -9 (behind)
    b = vec3(3,-1,5);                       // 4*2 - 5*(-3) + 6*2 = 35 (in front)
    CHECK(plane_dist(g, a) < 0.0f);
    CHECK(plane_dist(g, b) > 0.0f);
    t = plane_edge_t(g, a, b);
    CHECK_NEAR(t, 9.0f / 44.0f);            // -9 / (-9 - 35)
    CHECK_NEAR(plane_dist(g, vec3_lerp(a, b, t)), 0.0f);

    // no single crossing: parallel to the plane, and lying in it
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,5), vec3(3,3,5)), 0.0f);
    CHECK_NEAR(plane_edge_t(z2, vec3(0,0,2), vec3(3,3,2)), 0.0f);
}

static void check_tri3_clip_plane(void)
{
    Plane z2 = { vec3(0,0,1), -2 };
    Triangle3 out[2];
    int n;

    // fully in front: returned unchanged
    Triangle3 in = { vec3(0,0,3), vec3(4,0,3), vec3(0,4,5) };
    n = tri3_clip_plane(in, z2, out);
    CHECK(n == 1);
    CHECK_VEC3(out[0].a, 0,0,3);
    CHECK_VEC3(out[0].b, 4,0,3);
    CHECK_VEC3(out[0].c, 0,4,5);

    // fully behind: nothing left
    Triangle3 behind = { vec3(0,0,0), vec3(4,0,1), vec3(0,4,1) };
    CHECK(tri3_clip_plane(behind, z2, out) == 0);

    // lying in the plane: on the plane counts as in front, so it is kept
    Triangle3 flat = { vec3(0,0,2), vec3(4,0,2), vec3(0,4,2) };
    n = tri3_clip_plane(flat, z2, out);
    CHECK(n == 1);
    CHECK_VEC3(out[0].a, 0,0,2);
    CHECK_VEC3(out[0].b, 4,0,2);
    CHECK_VEC3(out[0].c, 0,4,2);

    // one vertex behind (d = -2, 2, 2): the cut leaves a quad, so 2 triangles
    Triangle3 one = { vec3(0,0,0), vec3(4,0,4), vec3(0,4,4) };
    n = tri3_clip_plane(one, z2, out);
    CHECK(n == 2);
    CHECK_VEC3(out[0].a, 2,0,2);
    CHECK_VEC3(out[0].b, 4,0,4);
    CHECK_VEC3(out[0].c, 0,4,4);
    CHECK_VEC3(out[1].a, 2,0,2);
    CHECK_VEC3(out[1].b, 0,4,4);
    CHECK_VEC3(out[1].c, 0,2,2);

    // the winding survived: both pieces face the same way as the original
    Vec3 on = tri3_normal(one);
    CHECK_VEC3(tri3_normal(out[0]), on.x, on.y, on.z);
    CHECK_VEC3(tri3_normal(out[1]), on.x, on.y, on.z);

    // the two pieces cover 12 * sqrt(3) of the original 16 * sqrt(3) (cross lengths)
    CHECK_NEAR(sum_cross_len(out, 2), 12.0f * sqrtf(3.0f));

    // the new corners lie on the plane
    CHECK_NEAR(plane_dist(z2, out[0].a), 0.0f);
    CHECK_NEAR(plane_dist(z2, out[1].a), 0.0f);
    CHECK_NEAR(plane_dist(z2, out[1].c), 0.0f);

    // the front piece and the behind piece add up to the whole triangle
    Plane z2f = { vec3(0,0,-1), 2 };
    Triangle3 front[2];
    Triangle3 back[2];
    int nf = tri3_clip_plane(one, z2, front);
    int nb = tri3_clip_plane(one, z2f, back);
    CHECK(nb == 1);
    CHECK_NEAR(sum_cross_len(front, nf) + sum_cross_len(back, nb), sum_cross_len(&one, 1));

    // two vertices behind (d = -2, -2, 2): one smaller triangle
    Triangle3 two = { vec3(0,0,0), vec3(0,4,0), vec3(4,0,4) };
    n = tri3_clip_plane(two, z2, out);
    CHECK(n == 1);
    CHECK_VEC3(out[0].a, 2,2,2);
    CHECK_VEC3(out[0].b, 4,0,4);
    CHECK_VEC3(out[0].c, 2,0,2);
    Vec3 tn = tri3_normal(two);
    CHECK_VEC3(tri3_normal(out[0]), tn.x, tn.y, tn.z);

    // one vertex on the plane, one in front, one behind (d = 0, 1, -1): a cut on one edge only
    Triangle3 touch = { vec3(0,0,2), vec3(4,0,3), vec3(0,4,1) };
    n = tri3_clip_plane(touch, z2, out);
    CHECK(n == 1);
    CHECK_VEC3(out[0].a, 0,0,2);
    CHECK_VEC3(out[0].b, 4,0,3);
    CHECK_VEC3(out[0].c, 2,2,2);

    // touching the plane from behind: at one vertex (d = 0, -1, -1), and along an edge (d = 0, 0, -1)
    CHECK(tri3_clip_plane((Triangle3){ vec3(0,0,2), vec3(4,0,1), vec3(0,4,1) }, z2, out) == 0);
    CHECK(tri3_clip_plane((Triangle3){ vec3(0,0,2), vec3(4,0,2), vec3(0,4,1) }, z2, out) == 0);

    // the view-space near plane at z = -1, facing -z: a triangle with one corner behind the camera
    // d = 1, 1, -2, and the cuts are 1/3 and 2/3 of the way along the two edges to the corner
    Plane near = { vec3(0,0,-1), -1 };
    Triangle3 cam = { vec3(0,0,-2), vec3(4,0,-2), vec3(0,4,1) };
    n = tri3_clip_plane(cam, near, out);
    CHECK(n == 2);
    CHECK_VEC3(out[0].c, 8.0f / 3.0f, 4.0f / 3.0f, -1);
    CHECK_VEC3(out[1].c, 0, 4.0f / 3.0f, -1);
}
