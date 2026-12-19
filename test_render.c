#include <stdio.h>

#include "bl_test.h"
#include "bl_render.h"

static Vec3 project(Mat4 vp, Vec3 p);
static Tri tv(Vec3 a, ColorRgba ca, Vec3 b, ColorRgba cb, Vec3 c, ColorRgba cc);

static void check_clip_in_front(void);
static void check_clip_outcode(void);
static void check_tri_clip_reject(void);
static void check_clip_to_screen(void);
static void check_tri_is_front(void);
static void check_vertex_lerp(void);
static void check_tri_clip_plane(void);
static void check_tri_to_screen(void);


int main(void)
{
    check_clip_in_front();
    check_clip_outcode();
    check_tri_clip_reject();
    check_clip_to_screen();
    check_tri_is_front();
    check_vertex_lerp();
    check_tri_clip_plane();
    check_tri_to_screen();

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}

static Vec3 project(Mat4 vp, Vec3 p)
{
    return clip_to_screen(mat4_mul_vec4(vp, vec4(p.x, p.y, p.z, 1)), 640, 480);
}

static Tri tv(Vec3 a, ColorRgba ca, Vec3 b, ColorRgba cb, Vec3 c, ColorRgba cc)
{
    return (Tri){vertex(a, ca), vertex(b, cb), vertex(c, cc)};
}

static void check_clip_in_front(void)
{
    // clip-space points directly
    CHECK(clip_in_front(vec4(0, 0, -1, 1)));    // exactly on the near plane: inclusive
    CHECK(!clip_in_front(vec4(0, 0, -2, 1)));   // in front of the camera, but nearer than the near plane
    CHECK(clip_in_front(vec4(0, 0, 0, 1)));
    CHECK(!clip_in_front(vec4(0, 0, 0, 0)));    // w = 0: the divide would blow up
    CHECK(!clip_in_front(vec4(0, 0, 5, -1)));   // w < 0: z looks fine, but the point is behind the camera
    CHECK(clip_in_front(vec4(100, -100, 0, 1))); // x and y play no part

    // through the projection: view-space points
    Mat4 p = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 3.0f);
    CHECK(clip_in_front(mat4_mul_vec4(p, vec4(0, 0, -1, 1))));   // on the near plane
    CHECK(clip_in_front(mat4_mul_vec4(p, vec4(0, 0, -2, 1))));   // inside the view range
    CHECK(clip_in_front(mat4_mul_vec4(p, vec4(0, 0, -10, 1))));  // past the far plane: not this test's job
    CHECK(!clip_in_front(mat4_mul_vec4(p, vec4(0, 0, -0.5f, 1))));  // in front of the camera, nearer than near
    CHECK(!clip_in_front(mat4_mul_vec4(p, vec4(0, 0, 0, 1))));   // at the camera: w = 0
    CHECK(!clip_in_front(mat4_mul_vec4(p, vec4(0, 0, 1, 1))));   // behind the camera
    CHECK(!clip_in_front(mat4_mul_vec4(p, vec4(0, 0, 5, 1))));   // far behind the camera
    CHECK(clip_in_front(mat4_mul_vec4(p, vec4(100, 100, -2, 1)))); // x and y still play no part
}

static void check_clip_outcode(void)
{
    // clip-space points directly: inside, and the boundaries are inclusive
    CHECK(clip_outcode(vec4(0, 0, 0, 1)) == 0);
    CHECK(clip_outcode(vec4(1, 1, 1, 1)) == 0);
    CHECK(clip_outcode(vec4(-1, -1, -1, 1)) == 0);

    // one plane at a time
    CHECK(clip_outcode(vec4(-2, 0, 0, 1)) == CLIP_LEFT);
    CHECK(clip_outcode(vec4(2, 0, 0, 1)) == CLIP_RIGHT);
    CHECK(clip_outcode(vec4(0, -2, 0, 1)) == CLIP_BOTTOM);
    CHECK(clip_outcode(vec4(0, 2, 0, 1)) == CLIP_TOP);
    CHECK(clip_outcode(vec4(0, 0, -2, 1)) == CLIP_NEAR);
    CHECK(clip_outcode(vec4(0, 0, 2, 1)) == CLIP_FAR);

    // outside two planes at once
    CHECK(clip_outcode(vec4(2, 2, 0, 1)) == (CLIP_RIGHT | CLIP_TOP));
    CHECK(clip_outcode(vec4(-2, 0, 3, 1)) == (CLIP_LEFT | CLIP_FAR));

    // w < 0 (behind camera): every plane test comes out outside here
    CHECK(clip_outcode(vec4(0, 0, 0, -1)) == (CLIP_LEFT | CLIP_RIGHT |
    CLIP_BOTTOM | CLIP_TOP | CLIP_NEAR | CLIP_FAR));

    // w = 0; the plane tests still make sense, and the eye point
    // itself slips through
    CHECK(clip_outcode(vec4(1, 0, 0, 0)) == CLIP_RIGHT);
    CHECK(clip_outcode(vec4(0, 0, 0, 0)) == 0);

    // through the porjection: view-space points
    Mat4 p = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 3.0f);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 0, -2, 1))) == 0);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 0, -1, 1))) == 0);  // on the near plane
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 0, -3, 1))) == 0);  // on the far plane
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 0, -0.5f, 1))) == CLIP_NEAR);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 0, -4, 1))) == CLIP_FAR);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(3, 0, -2, 1))) == CLIP_RIGHT);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(-3, 0, -2, 1))) == CLIP_LEFT);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, 3, -2, 1))) == CLIP_TOP);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(0, -3, -2, 1))) == CLIP_BOTTOM);
    CHECK(clip_outcode(mat4_mul_vec4(p, vec4(2, 0, -2, 1))) == 0);  // x = w: the side edge, inclusive

    // behind the camera always has the near bit set
    CHECK((clip_outcode(mat4_mul_vec4(p, vec4(0, 0, 1, 1))) & CLIP_NEAR) != 0);
}

static void check_tri_clip_reject(void)
{
    // clip-space triangles directly: fully inside is not rejected
    Vec4 i0 = vec4(0, 0, 0, 1), i1 = vec4(0.5f, 0, 0, 1), i2 = vec4(0, 0.5f, 0, 1);
    CHECK(!tri_clip_reject(i0, i1, i2));

    // all three outside the right plane: rejected, whatever the vertex order
    Vec4 r0 = vec4(2, 0, 0, 1), r1 = vec4(3, 1, 0, 1), r2 = vec4(2, -1, 0, 1);
    CHECK(tri_clip_reject(r0, r1, r2));
    CHECK(tri_clip_reject(r1, r2, r0));
    CHECK(tri_clip_reject(r2, r1, r0));

    // outside different planes with nothing in common: not rejected
    CHECK(!tri_clip_reject(vec4(2, 0, 0, 1), vec4(-2, 0, 0, 1), vec4(0, 0, 0, 1)));

    // outside the corners, but the triangle really crosses the view: not rejected
    CHECK(!tri_clip_reject(vec4(2, 2, 0, 1), vec4(2, -2, 0, 1), vec4(-2, 2, 0, 1)));

    // the limit of this test: entirely outside the view, but no single plane has all three outside
    CHECK(!tri_clip_reject(vec4(3, 0, 0, 1), vec4(0, 3, 0, 1), vec4(3, 3, 0, 1)));

    // all three nearer than the near plane, and all three past the far plane
    CHECK(tri_clip_reject(vec4(0, 0, -2, 1), vec4(0.5f, 0, -2, 1), vec4(0, 0.5f, -2, 1)));
    CHECK(tri_clip_reject(vec4(0, 0, 2, 1), vec4(0.5f, 0, 2, 1), vec4(0, 0.5f, 2, 1)));

    // all three behind the camera (w < 0)
    CHECK(tri_clip_reject(vec4(0, 0, 0, -1), vec4(0.5f, 0, 0, -1), vec4(0, 0.5f, 0, -1)));

    // one vertex behind the camera, two in front: crosses the near plane, not rejected
    CHECK(!tri_clip_reject(vec4(0, 0, 0, -1), vec4(0, 0, 0, 1), vec4(0.5f, 0, 0, 1)));

    // vertices exactly on the right plane (x = w): inclusive, so not rejected
    CHECK(!tri_clip_reject(vec4(1, 0, 0, 1), vec4(1, 1, 0, 1), vec4(1, -1, 0, 1)));

    // through the projection: view-space triangles
    Mat4 p = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 3.0f);

    // fully in view
    CHECK(!tri_clip_reject(mat4_mul_vec4(p, vec4(-0.5f, 0, -2, 1)),
                           mat4_mul_vec4(p, vec4(0.5f, 0, -2, 1)),
                           mat4_mul_vec4(p, vec4(0, 0.5f, -2, 1))));

    // fully to the right of the view
    CHECK(tri_clip_reject(mat4_mul_vec4(p, vec4(3, 0, -2, 1)),
                          mat4_mul_vec4(p, vec4(4, 0, -2, 1)),
                          mat4_mul_vec4(p, vec4(3, 1, -2, 1))));

    // fully behind the camera
    CHECK(tri_clip_reject(mat4_mul_vec4(p, vec4(0, 0, 1, 1)),
                          mat4_mul_vec4(p, vec4(1, 0, 1, 1)),
                          mat4_mul_vec4(p, vec4(0, 1, 1, 1))));

    // fully past the far plane
    CHECK(tri_clip_reject(mat4_mul_vec4(p, vec4(0, 0, -5, 1)),
                          mat4_mul_vec4(p, vec4(1, 0, -5, 1)),
                          mat4_mul_vec4(p, vec4(0, 1, -5, 1))));

    // straddling the near plane: one vertex behind the camera, two in view
    CHECK(!tri_clip_reject(mat4_mul_vec4(p, vec4(0, 0, 1, 1)),
                           mat4_mul_vec4(p, vec4(0, 0, -2, 1)),
                           mat4_mul_vec4(p, vec4(0.5f, 0, -2, 1))));

    // a huge triangle that covers the whole view: every vertex is outside, but it is visible
    CHECK(!tri_clip_reject(mat4_mul_vec4(p, vec4(-10, -10, -2, 1)),
                           mat4_mul_vec4(p, vec4(10, -10, -2, 1)),
                           mat4_mul_vec4(p, vec4(0, 10, -2, 1))));
}

static void check_clip_to_screen(void)
{
    // 640x480 screen, no perspective (w = 1)
    CHECK_VEC3(clip_to_screen(vec4(0, 0, 0, 1), 640, 480), 320, 240, 0.5f);  // center

    // the corners: +x is right, +y is up in NDC, so it becomes
    // y = 0 (the top of the screen)
    CHECK_VEC3(clip_to_screen(vec4(1, 1, 1, 1), 640, 480), 640, 0, 1);      // top
    CHECK_VEC3(clip_to_screen(vec4(-1, -1, -1, 1), 640, 480), 0, 480, 0);  // bottom

    // the y flip on its own
    CHECK_VEC3(clip_to_screen(vec4(0, 1, 0, 1), 640, 480), 320, 0, 0.5f);
    CHECK_VEC3(clip_to_screen(vec4(0, -1, 0, 1), 640, 480), 320, 480, 0.5f);

    // the divide by w: the same point scaled by 2
    // in every component gives the same pixel
    CHECK_VEC3(clip_to_screen(vec4(2, 2, 2, 2), 640, 480), 640, 0, 1);
    CHECK_VEC3(clip_to_screen(vec4(1, -1, 0, 2), 640, 480), 480, 360, 0.5f);  // ndc (0.5, -0.5, 0)

    // a different screen size: the same mapping, scaled
    CHECK_VEC3(clip_to_screen(vec4(0, 0, 0, 1), 100, 50), 50, 25, 0.5f);

    // end to end with mat4_perspective
    // 90 degree fov, aspect 640/480, near 1, far 3
    Mat4 p = mat4_perspective(BL_HALFPI, 640.0f / 480.0f, 1.0f, 3.0f);

    // on the near plane, centerd
    CHECK_VEC3(clip_to_screen(mat4_mul_vec4(p, vec4(0, 0, -1, 1)), 640, 480), 320, 240, 0);
    // halfway: depth is not linear
    CHECK_VEC3(clip_to_screen(mat4_mul_vec4(p, vec4(0, 0, -2, 1)), 640, 480), 320, 240, 0.75f);
    // right of center
    CHECK_VEC3(clip_to_screen(mat4_mul_vec4(p, vec4(1, 0, -1, 1)), 640, 480), 560, 240, 0);
}

static void check_tri_is_front(void)
{
    // screen space directly: (0,0) -> (10,0) -> (0,-10) goes right
    // then up: counter-clockwise
    Vec3 f0 = vec3(0, 0, 0);
    Vec3 f1 = vec3(10, 0, 0);
    Vec3 f2 = vec3(0, -10, 0);
    CHECK(tri_is_front(f0, f1, f2));
    CHECK(tri_is_front(f1, f2, f0));   // starting at another vertex keeps the winding
    CHECK(tri_is_front(f2, f0, f1));
    CHECK(!tri_is_front(f0, f2, f1));  // swapping two vertices flips it
    CHECK(!tri_is_front(f2, f1, f0));

    // the same shape mirrored below the axis goes right then down,
    // clockwise
    Vec3 b2 = vec3(0, 10, 0);
    CHECK(!tri_is_front(f0, f1, b2));
    CHECK(tri_is_front(f0, b2, f1));

    // no area: collinear points are not front
    CHECK(!tri_is_front(vec3(0, 0, 0), vec3(5, 5, 0), vec3(10, 10, 0)));

    // depth plays no part
    CHECK(tri_is_front(vec3(0, 0, 0.1f), vec3(10, 0, 0.9f), vec3(0, -10, 0.5f)));

    // the whole pipeline: a world triangle counter-clockwise in y-up view
    Vec3 a = vec3(0, 0, 0);
    Vec3 b = vec3(1, 0, 0);
    Vec3 c = vec3(0, 1, 0);
    Vec3 up = vec3(0, 1, 0);
    Mat4 proj = mat4_perspective(BL_HALFPI, 640.0f / 480.0f, 1.0f, 10.0f);

    // camera at z = 5 looking at the origin: the triangle faces the camera
    Mat4 vp = mat4_mul(proj, mat4_look_at(vec3(0, 0, 5), vec3(0, 0, 0), up));
    Vec3 sa = project(vp, a);
    Vec3 sb = project(vp, b);
    Vec3 sc = project(vp, c);
    CHECK(tri_is_front(sa, sb, sc));
    CHECK(!tri_is_front(sa, sc, sb));
    CHECK_NEAR(sb.x, 368.0f);   // 320 + 0.15 * 320
    CHECK_NEAR(sc.y, 192.0f);   // 240 - 0.2 * 240
    CHECK_NEAR(tri_area2((Triangle){vec2(sa.x, sa.y), vec2(sb.x, sb.y), vec2(sc.x, sc.y)}), -2304.0f);

    // camera ata z = -5: the same triangle seen from behind faces away
    Mat4 vp2 = mat4_mul(proj, mat4_look_at(vec3(0, 0, -5), vec3(0, 0, 0), up));
    Vec3 ta = project(vp2, a);
    Vec3 tb = project(vp2, b);
    Vec3 tc = project(vp2, c);
    CHECK(!tri_is_front(ta, tb, tc));
    CHECK(tri_is_front(ta, tc, tb));
    CHECK_NEAR(tri_area2((Triangle){vec2(ta.x, ta.y), vec2(tb.x, tb.y), vec2(tc.x, tc.y)}), 2304.0f);
}

static void check_vertex_lerp(void)
{
    Vertex a = vertex(vec3(0,0,0), rgba(0, 100, 200, 255));
    Vertex b = vertex(vec3(10,20,30), rgba(100, 200, 0, 55));
    Vertex v;

    // the constructor stores what it is given
    v = vertex(vec3(1,2,3), rgb(4, 5, 6));
    CHECK_VEC3(v.pos, 1,2,3);
    CHECK_COLOR(v.color, 4, 5, 6, 255);

    // the ends and the points between: position and color move together
    v = vertex_lerp(a, b, 0.0f);
    CHECK_VEC3(v.pos, 0,0,0);
    CHECK_COLOR(v.color, 0, 100, 200, 255);

    v = vertex_lerp(a, b, 1.0f);
    CHECK_VEC3(v.pos, 10,20,30);
    CHECK_COLOR(v.color, 100, 200, 0, 55);

    v = vertex_lerp(a, b, 0.5f);
    CHECK_VEC3(v.pos, 5,10,15);
    CHECK_COLOR(v.color, 50, 150, 100, 155);

    v = vertex_lerp(a, b, 0.25f);
    CHECK_VEC3(v.pos, 2.5f, 5, 7.5f);
    CHECK_COLOR(v.color, 25, 125, 150, 205);

    // t = 2: the position goes on, the color clamps
    v = vertex_lerp(a, b, 2.0f);
    CHECK_VEC3(v.pos, 20,40,60);
    CHECK_COLOR(v.color, 200, 255, 0, 0);

    // the same vertex at both ends stays put
    Vertex s = vertex(vec3(1,2,3), rgba(10, 20, 30, 40));
    v = vertex_lerp(s, s, 0.3f);
    CHECK_VEC3(v.pos, 1,2,3);
    CHECK_COLOR(v.color, 10, 20, 30, 40);

    // position and color are independent: same place, different colors
    v = vertex_lerp(vertex(vec3(1,2,3), rgb(255, 0, 0)), vertex(vec3(1,2,3), rgb(0, 0, 255)), 0.5f);
    CHECK_VEC3(v.pos, 1,2,3);
    CHECK_COLOR(v.color, 128, 0, 128, 255);

    // a near-plane cut: red at z = 0 to blue at z = -4, cut at t = 0.25 (the same edge as the clip tests)
    v = vertex_lerp(vertex(vec3(1,2,0), rgb(255, 0, 0)), vertex(vec3(1,2,-4), rgb(0, 0, 255)), 0.25f);
    CHECK_VEC3(v.pos, 1,2,-1);
    CHECK_COLOR(v.color, 191, 0, 64, 255);
}

static void check_tri_clip_plane(void)
{
    ColorRgba R = rgb(255, 0, 0);
    ColorRgba G = rgb(0, 255, 0);
    ColorRgba B = rgb(0, 0, 255);
    Plane z2 = { vec3(0,0,1), -2 };
    Tri out[2];
    int n;

    // fully in front: returned unchanged, colors included
    n = tri_clip_plane(tv(vec3(0,0,3), R, vec3(4,0,3), G, vec3(0,4,5), B), z2, out);
    CHECK(n == 1);
    CHECK_VERT(out[0].a, 0,0,3, 255,0,0,255);
    CHECK_VERT(out[0].b, 4,0,3, 0,255,0,255);
    CHECK_VERT(out[0].c, 0,4,5, 0,0,255,255);

    // fully behind: nothing left
    CHECK(tri_clip_plane(tv(vec3(0,0,0), R, vec3(4,0,1), G, vec3(0,4,1), B), z2, out) == 0);

    // one vertex behind (d = -2, 2, 2): the cuts are halfway, so each cut color is the average of its edge
    Tri one = tv(vec3(0,0,0), R, vec3(4,0,4), G, vec3(0,4,4), B);
    n = tri_clip_plane(one, z2, out);
    CHECK(n == 2);
    CHECK_VERT(out[0].a, 2,0,2, 128,128,0,255);        // halfway from red to green
    CHECK_VERT(out[0].b, 4,0,4, 0,255,0,255);
    CHECK_VERT(out[0].c, 0,4,4, 0,0,255,255);
    CHECK_VERT(out[1].a, 2,0,2, 128,128,0,255);
    CHECK_VERT(out[1].b, 0,4,4, 0,0,255,255);
    CHECK_VERT(out[1].c, 0,2,2, 128,0,128,255);        // halfway from blue to red

    // the positions agree with the plain clip that was already tested
    Triangle3 pos_out[2];
    int pn = tri3_clip_plane((Triangle3){ one.a.pos, one.b.pos, one.c.pos }, z2, pos_out);
    CHECK(pn == n);
    for (int i = 0; i < pn; i++) {
        CHECK(vec3_len_sq(vec3_sub(out[i].a.pos, pos_out[i].a)) < 0.000001f);
        CHECK(vec3_len_sq(vec3_sub(out[i].b.pos, pos_out[i].b)) < 0.000001f);
        CHECK(vec3_len_sq(vec3_sub(out[i].c.pos, pos_out[i].c)) < 0.000001f);
    }

    // two vertices behind (d = -2, -2, 2): one triangle, both cuts halfway
    n = tri_clip_plane(tv(vec3(0,0,0), R, vec3(0,4,0), G, vec3(4,0,4), B), z2, out);
    CHECK(n == 1);
    CHECK_VERT(out[0].a, 2,2,2, 0,128,128,255);        // halfway from green to blue
    CHECK_VERT(out[0].b, 4,0,4, 0,0,255,255);
    CHECK_VERT(out[0].c, 2,0,2, 128,0,128,255);        // halfway from blue to red

    // one vertex on the plane, one in front, one behind (d = 0, 1, -1): a single cut on one edge
    n = tri_clip_plane(tv(vec3(0,0,2), R, vec3(4,0,3), G, vec3(0,4,1), B), z2, out);
    CHECK(n == 1);
    CHECK_VERT(out[0].a, 0,0,2, 255,0,0,255);
    CHECK_VERT(out[0].b, 4,0,3, 0,255,0,255);
    CHECK_VERT(out[0].c, 2,2,2, 0,128,128,255);

    // touching the plane from behind: at one vertex, and along an edge
    CHECK(tri_clip_plane(tv(vec3(0,0,2), R, vec3(4,0,1), G, vec3(0,4,1), B), z2, out) == 0);
    CHECK(tri_clip_plane(tv(vec3(0,0,2), R, vec3(4,0,2), G, vec3(0,4,1), B), z2, out) == 0);

    // the near plane at z = -1 facing -z, one corner behind the camera (d = 1, 1, -2):
    // the cuts are 1/3 and 2/3 of the way to the blue corner, so they are one-third and two-thirds blue
    Plane near = { vec3(0,0,-1), -1 };
    n = tri_clip_plane(tv(vec3(0,0,-2), R, vec3(4,0,-2), G, vec3(0,4,1), B), near, out);
    CHECK(n == 2);
    CHECK_VERT(out[0].a, 0,0,-2, 255,0,0,255);
    CHECK_VERT(out[0].b, 4,0,-2, 0,255,0,255);
    CHECK_VERT(out[0].c, 8.0f/3.0f, 4.0f/3.0f, -1, 0,170,85,255);
    CHECK_VERT(out[1].a, 0,0,-2, 255,0,0,255);
    CHECK_VERT(out[1].b, 8.0f/3.0f, 4.0f/3.0f, -1, 0,170,85,255);
    CHECK_VERT(out[1].c, 0, 4.0f/3.0f, -1, 170,0,85,255);
}

static void check_tri_to_screen(void)
{
    ColorRgba R = rgb(255, 0, 0);
    ColorRgba G = rgb(0, 255, 0);
    ColorRgba B = rgb(0, 0, 255);
    Mat4 p = mat4_perspective(BL_HALFPI, 640.0f / 480.0f, 1.0f, 3.0f);
    Tri s;
    int n;

    // a triangle 2 in front of the camera: positions land on pixels, colors stay on their vertices
    n = tri_to_screen(tv(vec3(0,0,-2), R, vec3(2,0,-2), G, vec3(0,2,-2), B), p, 640, 480, &s);
    CHECK(n == 1);
    CHECK_VERT(s.a, 320,240,0.75f, 255,0,0,255);
    CHECK_VERT(s.b, 560,240,0.75f, 0,255,0,255);
    CHECK_VERT(s.c, 320,0,0.75f, 0,0,255,255);
    CHECK(tri_is_front(s.a.pos, s.b.pos, s.c.pos));

    // the same corners in the opposite order: still projects, but the winding is back
    n = tri_to_screen(tv(vec3(0,0,-2), R, vec3(0,2,-2), B, vec3(2,0,-2), G), p, 640, 480, &s);
    CHECK(n == 1);
    CHECK(!tri_is_front(s.a.pos, s.b.pos, s.c.pos));

    // on the near plane (z = -1): depth is 0
    n = tri_to_screen(tv(vec3(0,0,-1), R, vec3(1,0,-1), G, vec3(0,1,-1), B), p, 640, 480, &s);
    CHECK(n == 1);
    CHECK_VEC3(s.a.pos, 320,240,0);
    CHECK_VEC3(s.b.pos, 560,240,0);
    CHECK_VEC3(s.c.pos, 320,0,0);

    // another screen size: the same mapping, scaled to 100 x 50
    n = tri_to_screen(tv(vec3(0,0,-2), R, vec3(2,0,-2), G, vec3(0,2,-2), B), p, 100, 50, &s);
    CHECK(n == 1);
    CHECK_VEC3(s.a.pos, 50,25,0.75f);
    CHECK_VEC3(s.b.pos, 87.5f,25,0.75f);
    CHECK_VEC3(s.c.pos, 50,0,0.75f);

    // w <= 0 anywhere: refused, and out is left alone
    Tri keep = tv(vec3(-1,-1,-1), R, vec3(-1,-1,-1), G, vec3(-1,-1,-1), B);
    CHECK(tri_to_screen(tv(vec3(0,0,0), R, vec3(2,0,-2), G, vec3(0,2,-2), B), p, 640, 480, &keep) == 0);   // w = 0
    CHECK(tri_to_screen(tv(vec3(0,0,1), R, vec3(2,0,-2), G, vec3(0,2,-2), B), p, 640, 480, &keep) == 0);   // w = -1
    CHECK(tri_to_screen(tv(vec3(0,0,1), R, vec3(1,0,2), G, vec3(0,1,3), B), p, 640, 480, &keep) == 0);     // all behind
    CHECK_NEAR(keep.a.pos.x, -1.0f);

    // nearer than the near plane but still in front of the camera (w = 0.9): accepted, with a negative depth.
    // clip_in_front would reject it, and this function deliberately does not
    n = tri_to_screen(tv(vec3(0,0,-0.9f), R, vec3(1,0,-2), G, vec3(0,1,-2), B), p, 640, 480, &s);
    CHECK(n == 1);
    CHECK_VEC3(s.a.pos, 320,240,-1.0f / 6.0f);
    CHECK(!clip_in_front(mat4_mul_vec4(p, vec4(0,0,-0.9f,1))));
}
