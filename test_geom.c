#include <stdio.h>
#include <math.h>

#include "bl_test.h"
#include "bl_geom.h"
#include "bl_color.h"

static float sum_area2(const Triangle *t, int n);
static int tris_valid(Poly p, const Triangle *t, int n, float sign);

static void check_tri_area2(void);
static void check_tri_bounds(void);
static void check_rect_contains(void);
static void check_tri_contains(void);
static void check_tri_barycentric(void);
static void check_rect_overlap(void);
static void check_seg_dist_sq(void);
static void check_seg_intersect(void);
static void check_seg_clip(void);
static void check_poly_area2(void);
static void check_poly_fan(void);
static void check_poly_regular(void);
static void check_poly_contains(void);
static void check_poly_ear_clip(void);
static void check_circle_contains(void);
static void check_circle_bounds(void);
static void check_circle_overlap(void);
static void check_color_lerp(void);

int main(void)
{
    check_tri_area2();
    check_tri_bounds();
    check_rect_contains();
    check_tri_contains();
    check_tri_barycentric();
    check_rect_overlap();
    check_seg_dist_sq();
    check_seg_intersect();
    check_seg_clip();
    check_poly_area2();
    check_poly_fan();
    check_poly_regular();
    check_poly_contains();
    check_poly_ear_clip();
    check_circle_contains();
    check_circle_bounds();
    check_circle_overlap();
    check_color_lerp();

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}


static float sum_area2(const Triangle *t, int n)
{
    float s = 0.0f;
    for (int i = 0; i < n; i++) s += tri_area2(t[i]);
    return s;
}

static int tris_valid(Poly p, const Triangle *t, int n, float sign)
{
    // every triangle must wind the same way as the polygon (sign = +1 or -1),
    // and its centroid must lie inside the polygon
    for (int i = 0; i < n; i++) {
        if (tri_area2(t[i]) * sign <= 0.0f) return 0;
        Vec2 c = vec2_scale(vec2_add(vec2_add(t[i].a, t[i].b), t[i].c), 1.0f / 3.0f);
        if (!poly_contains(p, c)) return 0;
    }
    return 1;
}

static void check_tri_area2(void)
{
    Triangle t = {vec2(0,0), vec2(1,0), vec2(0,1)};
    Triangle tr = {vec2(0,0), vec2(0,1), vec2(1,0)};
    CHECK_NEAR(tri_area2(t), 1.0f);
    CHECK_NEAR(tri_area2(tr), -1.0f);
}

static void check_tri_bounds(void)
{
    Triangle tb = {vec2(2,5), vec2(8,1), vec2(4,9)};
    Rect b = tri_bounds(tb);
    CHECK_NEAR(b.min.x, 2.0f);
    CHECK_NEAR(b.min.y, 1.0f);
    CHECK_NEAR(b.max.x, 8.0f);
    CHECK_NEAR(b.max.y, 9.0f);
}

static void check_rect_contains(void)
{
    // min is inclusive, max is exclusive
    Rect screen = {vec2(0,0), vec2(640,480)};
    CHECK(rect_contains(screen, vec2(0,0)));
    CHECK(!rect_contains(screen, vec2(10,480)));
    CHECK(!rect_contains(screen, vec2(640,480)));
    CHECK(rect_contains(screen, vec2(639.999f, 479.999f)));
    CHECK(!rect_contains(screen, vec2(-0.001f, 10)));
}

static void check_tri_contains(void)
{
    Triangle t = {vec2(0,0), vec2(10,0), vec2(0,10)};
    Triangle tr = {vec2(0,0), vec2(0,10), vec2(10,0)}; // reverse winding

    CHECK(tri_contains(t, vec2(2,2)));
    CHECK(!tri_contains(t, vec2(8,8)));
    CHECK(tri_contains(t, vec2(5,0)));  // exactly on an edge counts as inside
    CHECK(!tri_contains(t, vec2(-1,5)));

    // must not depend on winding
    CHECK(tri_contains(tr, vec2(2,2)));
    CHECK(!tri_contains(tr, vec2(8,8)));
}

static void check_tri_barycentric(void)
{
    Triangle t = {vec2(0,0), vec2(10,0), vec2(0,10)};
    Vec3 w;

    // exactly on vertex a
    w = tri_barycentric(t, vec2(0,0));
    CHECK_NEAR(w.x, 1.0f);
    CHECK_NEAR(w.y, 0.0f);
    CHECK_NEAR(w.z, 0.0f);

    // inside
    w = tri_barycentric(t, vec2(3,3));
    CHECK_NEAR(w.x, 0.4f);
    CHECK_NEAR(w.y, 0.3f);
    CHECK_NEAR(w.z, 0.3f);

    // outside: one negative weight, and the sum is still 1
    w = tri_barycentric(t, vec2(8,8));
    CHECK_NEAR(w.x, -0.6f);
    CHECK_NEAR(w.y, 0.8f);
    CHECK_NEAR(w.z, 0.8f);
    CHECK_NEAR(w.x + w.y + w.z, 1.0f);

    // reversed winding gives the same weights for
    // the same vertices
    Triangle tr = {vec2(0,0), vec2(0,10), vec2(10,0)};
    w = tri_barycentric(tr, vec2(3,3));
    CHECK_NEAR(w.x, 0.4f);
    CHECK_NEAR(w.y, 0.3f);
    CHECK_NEAR(w.z, 0.3f);

    // degenerate triangle returns all zerores
    Triangle d = {vec2(0,0), vec2(5,5), vec2(10,10)};
    w = tri_barycentric(d, vec2(2,2));
    CHECK_NEAR(w.x, 0.0f);
    CHECK_NEAR(w.y, 0.0f);
    CHECK_NEAR(w.z, 0.0f);
}

static void check_rect_overlap(void)
{
    Rect a = {vec2(0,0), vec2(10,10)};
    Rect partial = {vec2(5,5), vec2(15,15)};
    Rect edge = {vec2(10,0), vec2(20,10)};    // shares the x = 10 edge with a
    Rect corner = {vec2(10,10), vec2(20,20)}; // shares only the point (10,10)
    Rect inner = {vec2(2,2), vec2(4,4)};      // fully inside a
    Rect far = {vec2(20,20), vec2(30,30)};

    // partial overlap, both argument orders
    CHECK(rect_overlap(a, partial));
    CHECK(rect_overlap(partial, a));

    // touching edge: half-open rects that only share a border
    // do not overlap
    CHECK(!rect_overlap(a, edge));
    CHECK(!rect_overlap(edge, a));

    // one inside the other
    CHECK(rect_overlap(a, inner));
    CHECK(rect_overlap(inner, a));

    // far appart
    CHECK(!rect_overlap(a, far));
    CHECK(!rect_overlap(far, a));

    // touching at single corner
    CHECK(!rect_overlap(a, corner));

    // a rect overlaps itself
    CHECK(rect_overlap(a, a));
}

static void check_seg_dist_sq(void)
{
    Segment s = {vec2(0,0), vec2(10,0)};

    // straight above the middle
    CHECK_NEAR(seg_dist_sq(s, vec2(5,3)), 9.0f);

    // past either end: measured to the nearest
    // endpoint (3-4-5 triangle)
    CHECK_NEAR(seg_dist_sq(s, vec2(-4,3)), 25.0f);
    CHECK_NEAR(seg_dist_sq(s, vec2(14,3)), 25.0f);

    // on the segment
    CHECK_NEAR(seg_dist_sq(s, vec2(5,0)), 0.0f);

    // reversed segment gives the same answer
    Segment sr = {vec2(10,0), vec2(0,0)};
    CHECK_NEAR(seg_dist_sq(sr, vec2(5,3)), 9.0f);

    // diagonal segment: closest point to
    // (0,10) is (5,5), so 25 + 25
    Segment sd = {vec2(0,0), vec2(10,10)};
    CHECK_NEAR(seg_dist_sq(sd, vec2(0,10)), 50.0f);

    // zero-length segment behaves like a point: 3-4-5 again
    Segment sp = {vec2(3,3), vec2(3,3)};
    CHECK_NEAR(seg_dist_sq(sp, vec2(6,7)), 25.0f);
}

static void check_seg_intersect(void)
{
    float t;

    // X shape: crosses at the middle of both
    // segments
    Segment x0 = {vec2(0,0), vec2(10,10)};
    Segment x1 = {vec2(0,10), vec2(10,0)};
    CHECK(seg_intersect(x0, x1, &t));
    CHECK_NEAR(t, 0.5f);
    CHECK(seg_intersect(x1, x0, &t));
    CHECK_NEAR(t, 0.5f);

    // parallel
    Segment h0 = {vec2(0,0), vec2(10,0)};
    Segment h1 = {vec2(0,5), vec2(10,5)};
    CHECK(!seg_intersect(h0, h1, &t));

    // the infinite lines cross, but the second
    // segment stops short
    Segment stub = {vec2(5,1), vec2(5,5)};
    CHECK(!seg_intersect(h0, stub, &t));

    // touching at an endpoint counts as a hit,
    // at t = 1
    Segment touch = {vec2(10,0), vec2(10,5)};
    CHECK(seg_intersect(h0, touch, &t));
    CHECK_NEAR(t, 1.0f);

    // crossing off-center: t is measured along
    // the first segment
    Segment v = {vec2(2,-5), vec2(2,5)};
    CHECK(seg_intersect(h0, v, &t));
    CHECK_NEAR(t, 0.2f);
    CHECK(seg_intersect(v, h0, &t));
    CHECK_NEAR(t, 0.5f);

    // a miss leaves t untouched
    t = -1.0f;
    CHECK(!seg_intersect(h0, h1, &t));
    CHECK_NEAR(t, -1.0f);

    // a null t is allowed when you only want yes/no
    CHECK(seg_intersect(x0, x1, NULL));

    // collinear overlapping segments return 0.
    Segment col = {vec2(5,0), vec2(15,0)};
    CHECK(!seg_intersect(h0, col, &t));
}

static void check_seg_clip(void)
{
    Rect r = {vec2(0,0), vec2(100,100)};
    Segment out;

    // fully inside: unchanged
    Segment inside = {vec2(10,10), vec2(50,50)};
    CHECK(seg_clip(inside, r, &out));
    CHECK_SEG(out, 10, 10, 50, 50);

    // starts outside on the left, ends inside
    Segment left = {vec2(-50,50), vec2(50,50)};
    CHECK(seg_clip(left, r, &out));
    CHECK_SEG(out, 0, 50, 50, 50);

    // crosses the whole rect: both ends trimmed
    Segment through = {vec2(-50,50), vec2(150,50)};
    CHECK(seg_clip(through, r, &out));
    CHECK_SEG(out, 0, 50, 100, 50);

    // cuts a corner: trimmed at the left and top edges
    Segment corner = {vec2(-20,50), vec2(50, -20)};
    CHECK(seg_clip(corner, r, &out));
    CHECK_SEG(out, 0, 30, 30, 0);

    // reversed direction: the clipped ends follow the input order
    Segment rev = {vec2(50,50), vec2(-50,50)};
    CHECK(seg_clip(rev, r, &out));
    CHECK_SEG(out, 50, 50, 0, 50);

    // bounding box overlaps the rect,
    // but then line misses the corner
    Segment near_miss = {vec2(-20,10), vec2(10,-20)};
    CHECK(!seg_clip(near_miss, r, &out));

    // parallel to the top edge and above it
    Segment above = {vec2(-10,-5), vec2(50,-5)};
    CHECK(!seg_clip(above, r, &out));

    // entirely outside, diagonal, not parallel to any edge
    Segment away = {vec2(-50,-50), vec2(-10,-10)};
    CHECK(!seg_clip(away, r, &out));

    // zero-length segment: a point inside and a point outside
    Segment dot_in = {vec2(50,50), vec2(50,50)};
    CHECK(seg_clip(dot_in, r, &out));
    CHECK_SEG(out, 50, 50, 50, 50);
    Segment dot_out = {vec2(150,50), vec2(150,50)};
    CHECK(!seg_clip(dot_out, r, &out));

    // a miss leaves out untouched
    out = (Segment){vec2(-1,-1), vec2(-1,-1)};
    CHECK(!seg_clip(away, r, &out));
    CHECK_SEG(out, -1, -1, -1, -1);
}

static void check_poly_area2(void)
{
    // square: twice the area of 100
    Vec2 sq[4] = {vec2(0,0), vec2(10,0), vec2(10,10), vec2(0,10)};
    Vec2 sq_rev[4] = {vec2(0,10), vec2(10,10), vec2(10,0), vec2(0,0)};
    Poly p = {sq, 4};
    Poly pr = {sq_rev, 4};
    CHECK_NEAR(poly_area2(p), 200.0f);
    CHECK_NEAR(poly_area2(pr), -200.0f);

    // a triangle as a Poly agrees with
    // tri_area2
    Vec2 tp[3] = {vec2(0,0), vec2(1,0), vec2(0,1)};
    Poly pt = {tp, 3};
    CHECK_NEAR(poly_area2(pt), tri_area2((Triangle){tp[0], tp[1], tp[2]}));

    // concave L shape, both windings
    Vec2 L[6] = {vec2(0,0), vec2(10,0), vec2(10,4), vec2(4,4), vec2(4,10), vec2(0,10)};
    Vec2 L_rev[6] = {vec2(0,10), vec2(4,10), vec2(4,4), vec2(10,4), vec2(10,0), vec2(0,0)};
    Poly pl = {L, 6};
    Poly plr = {L_rev, 6};
    CHECK_NEAR(poly_area2(pl), 128.0f);
    CHECK_NEAR(poly_area2(plr), -128.0f);

    // fewer than 3 points: no area
    Poly none = {sq, 0};
    Poly two = {sq, 2};
    CHECK_NEAR(poly_area2(none), 0.0f);
    CHECK_NEAR(poly_area2(two), 0.0f);
}

static void check_poly_fan(void)
{
    Triangle tris[4];
    int n;

    // square: 2 triangles, all sharing point 0
    Vec2 sq[4] = {vec2(0,0), vec2(10,0), vec2(10,10), vec2(0,10)};
    Poly p = {sq, 4};
    n = poly_fan(p, tris, 4);
    CHECK(n == 2);
    CHECK_VEC2(tris[0].a, 0, 0);
    CHECK_VEC2(tris[0].b, 10, 0);
    CHECK_VEC2(tris[0].c, 10, 10);
    CHECK_VEC2(tris[1].a, 0, 0);
    CHECK_VEC2(tris[1].b, 10, 10);
    CHECK_VEC2(tris[1].c, 0, 10);

    // a triangle in gives the same triangle out
    Vec2 tp[3] = {vec2(1,2), vec2(5,2), vec2(1,7)};
    Poly pt = {tp, 3};
    n = poly_fan(pt, tris, 4);
    CHECK(n == 1);
    CHECK_VEC2(tris[0].a, 1, 2);
    CHECK_VEC2(tris[0].b, 5, 2);
    CHECK_VEC2(tris[0].c, 1, 7);

    // convex pentagon: 3 triangles, areas
    // worked out by hand
    Vec2 pent[5] = {vec2(0,0), vec2(10,0), vec2(14,6), vec2(5,11), vec2(-4,6)};
    Poly pp = {pent, 5};
    n = poly_fan(pp, tris, 4);
    CHECK(n == 3);
    CHECK_NEAR(tri_area2(tris[0]), 60.0f);
    CHECK_NEAR(tri_area2(tris[1]), 124.0f);
    CHECK_NEAR(tri_area2(tris[2]), 74.0f);
    CHECK_NEAR(tri_area2(tris[0]) + tri_area2(tris[1]) + tri_area2(tris[2]), poly_area2(pp));
    CHECK_VEC2(tris[2].c, -4, 6); // the last triangle ends at the last point

    // capacity too small: returns 0 and leaves out untouched
    tris[0] = (Triangle){vec2(-1,-1), vec2(-1,-1), vec2(-1,-1)};
    n = poly_fan(p, tris, 1);
    CHECK(n == 0);
    CHECK_VEC2(tris[0].a, -1, -1);

    // fewer than 3 points
    Poly two = {sq, 2};
    Poly none = {sq, 0};
    CHECK(poly_fan(two, tris, 4) == 0);
    CHECK(poly_fan(none, tris, 4) == 0);
}

static void check_poly_regular(void)
{
    Vec2 pts[8];
    int n;

    // n = 4 from angle 0: right, down, left, up (y points down on screen)
    n = poly_regular(vec2(0,0), 1.0f, 4, 0.0f, pts);
    CHECK(n == 4);
    CHECK_VEC2(pts[0], 1, 0);
    CHECK_VEC2(pts[1], 0, 1);
    CHECK_VEC2(pts[2], -1, 0);
    CHECK_VEC2(pts[3], 0, -1);

    // center and radius are applied
    poly_regular(vec2(10,20), 5.0f, 4, 0.0f, pts);
    CHECK_VEC2(pts[0], 15, 20);
    CHECK_VEC2(pts[1], 10, 25);
    CHECK_VEC2(pts[2], 5, 20);
    CHECK_VEC2(pts[3], 10, 15);

    // start angle of 45 degrees, radius sqrt(2): an axis-aligned square
    poly_regular(vec2(0,0), sqrtf(2.0f), 4, BL_TAU / 8.0f, pts);
    CHECK_VEC2(pts[0], 1, 1);
    CHECK_VEC2(pts[1], -1, 1);
    CHECK_VEC2(pts[2], -1, -1);
    CHECK_VEC2(pts[3], 1, -1);

    // triangle with radius 2
    poly_regular(vec2(0,0), 2.0f, 3, 0.0f, pts);
    CHECK_VEC2(pts[0], 2, 0);
    CHECK_VEC2(pts[1], -1, sqrtf(3.0f));
    CHECK_VEC2(pts[2], -1, -sqrtf(3.0f));

    // every point sits exactly one radius from the center
    Vec2 c = vec2(4,-2);
    n = poly_regular(c, 3.0f, 7, 0.3f, pts);
    CHECK(n == 7);
    for (int i = 0; i < 7; i++) {
        CHECK_NEAR(vec2_distance(c, pts[i]), 3.0f);
    }

    // hexagon, radius 2: area2 = n * r * r * sin(TAU / n) = 12 * sqrt(3)
    n = poly_regular(vec2(0,0), 2.0f, 6, 0.0f, pts);
    Poly hex = {pts, 6};
    CHECK(n == 6);
    CHECK_NEAR(poly_area2(hex), 12.0f * sqrtf(3.0f));

    // fewer than 3 points: returns 0 and leaves out untouched
    pts[0] = vec2(-1,-1);
    CHECK(poly_regular(vec2(0,0), 1.0f, 2, 0.0f, pts) == 0);
    CHECK_VEC2(pts[0], -1, -1);
    CHECK(poly_regular(vec2(0,0), 1.0f, 0, 0.0f, pts) == 0);
}

static void check_poly_contains(void)
{
    // square
    Vec2 sq[4] = {vec2(0,0), vec2(10,0), vec2(10,10), vec2(0,10)};
    Poly p = {sq, 4};
    CHECK(poly_contains(p, vec2(5,5)));
    CHECK(!poly_contains(p, vec2(15,5)));
    CHECK(!poly_contains(p, vec2(5,-1)));
    CHECK(!poly_contains(p, vec2(5,11)));
    CHECK(!poly_contains(p, vec2(-5,5)));
    CHECK(!poly_contains(p, vec2(-1,0)));    // same height as two vertices

    // reversed winding gives the same answers
    Vec2 sq_rev[4] = {vec2(0,10), vec2(10,10), vec2(10,0), vec2(0,0)};
    Poly pr = {sq_rev, 4};
    CHECK(poly_contains(pr, vec2(5,5)));
    CHECK(!poly_contains(pr, vec2(15,5)));
    CHECK(!poly_contains(pr, vec2(-1,0)));

    // concave L shape: the notch is outside
    Vec2 L[6] = {vec2(0,0), vec2(10,0), vec2(10,4), vec2(4,4), vec2(4,10), vec2(0,10)};
    Poly pl = {L, 6};
    CHECK(poly_contains(pl, vec2(2,2)));
    CHECK(poly_contains(pl, vec2(2,8)));     // tall arm
    CHECK(poly_contains(pl, vec2(8,2)));     // wide arm
    CHECK(!poly_contains(pl, vec2(8,8)));    // notch
    CHECK(!poly_contains(pl, vec2(6,6)));    // notch
    CHECK(!poly_contains(pl, vec2(12,2)));
    CHECK(!poly_contains(pl, vec2(-1,5)));
    CHECK(poly_contains(pl, vec2(2,4)));     // same height as vertices (4,4) and (10,4)
    CHECK(!poly_contains(pl, vec2(-1,4)));   // same height, outside

    // L shape, reversed
    Vec2 L_rev[6] = {vec2(0,10), vec2(4,10), vec2(4,4), vec2(10,4), vec2(10,0), vec2(0,0)};
    Poly plr = {L_rev, 6};
    CHECK(poly_contains(plr, vec2(2,8)));
    CHECK(!poly_contains(plr, vec2(8,8)));
    CHECK(poly_contains(plr, vec2(8,2)));

    // 32-gon, radius 10: close to a circle, but still a polygon
    Vec2 c[32];
    poly_regular(vec2(0,0), 10.0f, 32, 0.0f, c);
    Poly pc = {c, 32};
    CHECK(poly_contains(pc, vec2(0.3f,0.2f)));
    CHECK(poly_contains(pc, vec2(5,5)));
    CHECK(poly_contains(pc, vec2(9.9f,0.5f)));
    CHECK(!poly_contains(pc, vec2(10.5f,0.5f)));
    CHECK(!poly_contains(pc, vec2(7.5f,7.5f)));

    // degenerate polygons contain nothing
    Vec2 line[2] = {vec2(0,0), vec2(0,10)};
    Poly two = {line, 2};
    Poly none = {sq, 0};
    CHECK(!poly_contains(two, vec2(-1,5)));
    CHECK(!poly_contains(none, vec2(5,5)));
}

static void check_poly_ear_clip(void)
{
    int scratch[8];
    Triangle tris[8];
    int n;

    // convex square: 2 triangles covering area2 = 200
    Vec2 sq[4] = {vec2(0,0), vec2(10,0), vec2(10,10), vec2(0,10)};
    Poly p = {sq, 4};
    n = poly_ear_clip(p, scratch, tris, 8);
    CHECK(n == 2);
    CHECK_NEAR(sum_area2(tris, n), 200.0f);
    CHECK(tris_valid(p, tris, n, 1.0f));

    // a triangle in gives the same triangle out
    Vec2 tp[3] = {vec2(1,2), vec2(5,2), vec2(1,7)};
    Poly pt = {tp, 3};
    n = poly_ear_clip(pt, scratch, tris, 8);
    CHECK(n == 1);
    CHECK_VEC2(tris[0].a, 1, 2);
    CHECK_VEC2(tris[0].b, 5, 2);
    CHECK_VEC2(tris[0].c, 1, 7);

    // concave L shape, both windings
    Vec2 L[6] = {vec2(0,0), vec2(10,0), vec2(10,4), vec2(4,4), vec2(4,10), vec2(0,10)};
    Poly pl = {L, 6};
    n = poly_ear_clip(pl, scratch, tris, 8);
    CHECK(n == 4);
    CHECK_NEAR(sum_area2(tris, n), 128.0f);
    CHECK(tris_valid(pl, tris, n, 1.0f));

    Vec2 L_rev[6] = {vec2(0,10), vec2(4,10), vec2(4,4), vec2(10,4), vec2(10,0), vec2(0,0)};
    Poly plr = {L_rev, 6};
    n = poly_ear_clip(plr, scratch, tris, 8);
    CHECK(n == 4);
    CHECK_NEAR(sum_area2(tris, n), -128.0f);
    CHECK(tris_valid(plr, tris, n, -1.0f));

    // concave arrowhead: the notch at (4,5) is the reflex corner
    Vec2 ar[4] = {vec2(0,0), vec2(10,5), vec2(0,10), vec2(4,5)};
    Poly pa = {ar, 4};
    n = poly_ear_clip(pa, scratch, tris, 8);
    CHECK(n == 2);
    CHECK_NEAR(sum_area2(tris, n), 60.0f);
    CHECK(tris_valid(pa, tris, n, 1.0f));

    Vec2 ar_rev[4] = {vec2(4,5), vec2(0,10), vec2(10,5), vec2(0,0)};
    Poly par = {ar_rev, 4};
    n = poly_ear_clip(par, scratch, tris, 8);
    CHECK(n == 2);
    CHECK_NEAR(sum_area2(tris, n), -60.0f);
    CHECK(tris_valid(par, tris, n, -1.0f));

    // capacity too small: returns 0 and leaves out untouched
    tris[0] = (Triangle){vec2(-1,-1), vec2(-1,-1), vec2(-1,-1)};
    n = poly_ear_clip(p, scratch, tris, 1);
    CHECK(n == 0);
    CHECK_VEC2(tris[0].a, -1, -1);

    // fewer than 3 points
    Poly two = {sq, 2};
    Poly none = {sq, 0};
    CHECK(poly_ear_clip(two, scratch, tris, 8) == 0);
    CHECK(poly_ear_clip(none, scratch, tris, 8) == 0);

    // four collinear points have no ear: nothing is written
    Vec2 line[4] = {vec2(0,0), vec2(5,0), vec2(10,0), vec2(15,0)};
    Poly pline = {line, 4};
    tris[0] = (Triangle){vec2(-1,-1), vec2(-1,-1), vec2(-1,-1)};
    n = poly_ear_clip(pline, scratch, tris, 8);
    CHECK(n == 0);
    CHECK_VEC2(tris[0].a, -1, -1);
}

static void check_circle_contains(void)
{
    // center at the origin, radius 10
    Circle c = {vec2(0,0), 10.0f};
    CHECK(circle_contains(c, vec2(0,0)));
    CHECK(circle_contains(c, vec2(3,4)));        // distance 5
    CHECK(circle_contains(c, vec2(-3,-4)));
    CHECK(circle_contains(c, vec2(9.99f,0)));
    CHECK(!circle_contains(c, vec2(10,0)));      // exactly on the rim: outside
    CHECK(!circle_contains(c, vec2(0,-10)));     // rim, other side
    CHECK(!circle_contains(c, vec2(8,8)));       // inside the bounding square, outside the circle

    // center away from the origin
    Circle o = {vec2(5,5), 2.0f};
    CHECK(circle_contains(o, vec2(6,5)));
    CHECK(circle_contains(o, vec2(6.9f,5)));
    CHECK(!circle_contains(o, vec2(7,5)));       // rim
    CHECK(!circle_contains(o, vec2(5,7.01f)));

    // negative center coordinates, rim at a 3-4-5 distance of exactly 5
    Circle n = {vec2(-3,-3), 5.0f};
    CHECK(!circle_contains(n, vec2(0,1)));       // dx 3, dy 4: rim
    CHECK(circle_contains(n, vec2(0,0.9f)));     // dx 3, dy 3.9: just inside

    // zero radius contains nothing, not even its own center
    Circle z = {vec2(5,5), 0.0f};
    CHECK(!circle_contains(z, vec2(5,5)));
    CHECK(!circle_contains(z, vec2(5.1f,5)));
}

static void check_circle_bounds(void)
{
    Circle c = {vec2(0,0), 10.0f};
    Rect b = circle_bounds(c);
    CHECK_VEC2(b.min, -10, -10);
    CHECK_VEC2(b.max, 10, 10);

    // center away from the origin
    Circle o = {vec2(5,5), 2.0f};
    b = circle_bounds(o);
    CHECK_VEC2(b.min, 3, 3);
    CHECK_VEC2(b.max, 7, 7);

    // negative center coordinates
    Circle n = {vec2(-3,-3), 5.0f};
    b = circle_bounds(n);
    CHECK_VEC2(b.min, -8, -8);
    CHECK_VEC2(b.max, 2, 2);

    // always a square, 2 * radius on each side
    Circle w = {vec2(1,2), 3.5f};
    b = circle_bounds(w);
    CHECK_NEAR(b.max.x - b.min.x, 7.0f);
    CHECK_NEAR(b.max.y - b.min.y, 7.0f);

    // zero radius collapses to the center point
    Circle z = {vec2(5,5), 0.0f};
    b = circle_bounds(z);
    CHECK_VEC2(b.min, 5, 5);
    CHECK_VEC2(b.max, 5, 5);

    // bounds against the circle itself, using the corner gap from your sketch
    b = circle_bounds(c);
    CHECK(rect_contains(b, vec2(0,0)));
    CHECK(circle_contains(c, vec2(0,0)));
    CHECK(rect_contains(b, vec2(8,8)));          // in the box
    CHECK(!circle_contains(c, vec2(8,8)));       // but not in the circle
    CHECK(!rect_contains(b, vec2(10,0)));        // max edge is exclusive
    CHECK(rect_contains(b, vec2(-10,0)));        // min edge is inclusive
    CHECK(!circle_contains(c, vec2(-10,0)));     // but the circle's rim is outside
}

static void check_circle_overlap(void)
{
    Circle a = {vec2(0,0), 10.0f};

    // partial overlap, both argument orders
    Circle partial = {vec2(15,0), 10.0f};
    CHECK(circle_overlap(a, partial));
    CHECK(circle_overlap(partial, a));

    // touching at exactly one point: distance 20 = 10 + 10, strict < says no
    Circle touch = {vec2(20,0), 10.0f};
    CHECK(!circle_overlap(a, touch));
    CHECK(!circle_overlap(touch, a));

    // far apart
    Circle far = {vec2(30,0), 10.0f};
    CHECK(!circle_overlap(a, far));
    CHECK(!circle_overlap(far, a));

    // one inside the other
    Circle inner = {vec2(2,0), 1.0f};
    CHECK(circle_overlap(a, inner));
    CHECK(circle_overlap(inner, a));

    // diagonal 3-4-5 case: center distance is exactly 20
    Circle diag_touch = {vec2(12,16), 10.0f};
    CHECK(!circle_overlap(a, diag_touch));
    CHECK(!circle_overlap(diag_touch, a));
    Circle diag_hit = {vec2(12,15), 10.0f};      // distance about 19.2
    CHECK(circle_overlap(a, diag_hit));

    // a circle overlaps itself
    CHECK(circle_overlap(a, a));

    // negative centers, distance exactly 5
    Circle n0 = {vec2(-3,-3), 3.0f};
    Circle n1 = {vec2(0,1), 2.0f};               // 3 + 2 = 5: touching
    Circle n2 = {vec2(0,1), 2.5f};               // 3 + 2.5 = 5.5: overlapping
    CHECK(!circle_overlap(n0, n1));
    CHECK(circle_overlap(n0, n2));

    // zero radius acts like a point, consistent with circle_contains
    Circle p_in = {vec2(5,5), 0.0f};
    Circle p_rim = {vec2(10,0), 0.0f};
    Circle p_same = {vec2(0,0), 0.0f};
    CHECK(circle_overlap(a, p_in));              // inside
    CHECK(!circle_overlap(a, p_rim));            // on the rim: outside
    CHECK(!circle_overlap(p_same, p_same));      // 0 < 0 is false
}

static void check_color_lerp(void)
{
    ColorRgba a = rgba(0, 100, 200, 255);
    ColorRgba b = rgba(100, 200, 0, 55);

    // the ends and the points between, every channel moving by a different amount
    CHECK_COLOR(color_lerp(a, b, 0.0f), 0, 100, 200, 255);
    CHECK_COLOR(color_lerp(a, b, 1.0f), 100, 200, 0, 55);
    CHECK_COLOR(color_lerp(a, b, 0.5f), 50, 150, 100, 155);
    CHECK_COLOR(color_lerp(a, b, 0.25f), 25, 125, 150, 205);

    // rounding: halfway from black to white is 127.5, which rounds up
    CHECK_COLOR(color_lerp(rgb(0, 0, 0), rgb(255, 255, 255), 0.5f), 128, 128, 128, 255);

    // t outside 0..1 extrapolates and then clamps: no wrap-around
    CHECK_COLOR(color_lerp(a, b, 2.0f), 200, 255, 0, 0);
    CHECK_COLOR(color_lerp(a, b, -1.0f), 0, 0, 255, 255);

    // the same color at both ends stays put
    ColorRgba c = rgba(10, 20, 30, 40);
    CHECK_COLOR(color_lerp(c, c, 0.3f), 10, 20, 30, 40);

    // halfway from red to blue: the muddy purple in the middle of a gouraud edge
    CHECK_COLOR(color_lerp(rgb(255, 0, 0), rgb(0, 0, 255), 0.5f), 128, 0, 128, 255);

    // alpha blends on its own
    CHECK_COLOR(color_lerp(rgba(10, 10, 10, 0), rgba(10, 10, 10, 255), 0.5f), 10, 10, 10, 128);

    // it agrees with color_mix3 when the third weight is 0: (1 - t, t, 0)
    ColorRgba m = color_mix3(a, b, rgb(7, 8, 9), vec3(0.75f, 0.25f, 0.0f));
    ColorRgba l = color_lerp(a, b, 0.25f);
    CHECK(l.r == m.r);
    CHECK(l.g == m.g);
    CHECK(l.b == m.b);
    CHECK(l.a == m.a);
}
