#ifndef BLIP_GEOM_H
#define BLIP_GEOM_H

#include "bl_utils.h"
#include "bl_vec.h"

typedef struct {
    Vec2 a, b;
} Segment;

typedef struct {
    // half-open
    // contains min <= p < max
    // width is max - min
    Vec2 min, max;
} Rect;

typedef struct {
    Vec2 a, b, c;
} Triangle;

typedef struct {
    const Vec2 *pts;
    int count;
} Poly;

typedef struct {
    Vec2 center;
    float radius;
} Circle;


// ++++ segment ++++

static inline Vec2 seg_point(Segment s, float t)
{
    return vec2_lerp(s.a, s.b, t);
}

static inline float seg_dist_sq(Segment s, Vec2 p)
{
    Vec2 ab = vec2_sub(s.b, s.a);
    float len_sq = vec2_len_sq(ab);

    // how far along the segment
    // the closes point is, 0..1
    float t = 0.0f;
    if (len_sq > 0.0f) {
        t = clampf(vec2_dot(vec2_sub(p, s.a), ab) / len_sq, 0.0f, 1.0f);
    }

    Vec2 closest = vec2_add(s.a, vec2_scale(ab, t));
    return vec2_len_sq(vec2_sub(p, closest));
}

static inline int seg_intersect(Segment s0, Segment s1, float *t)
{
    // returns 1 if the segment intersect.
    // *t (0..1) is how far along s0 the hit is,
    // so the hit point is s0.a + t * (s.b - s0.a)
    // parallel and collinear segments return 0
    Vec2 r = vec2_sub(s0.b, s0.a);
    Vec2 s = vec2_sub(s1.b, s1.a);
    float denom = vec2_cross(r, s);
    if (denom == 0.0f) return 0;

    Vec2 ac = vec2_sub(s1.a, s0.a);
    float tt = vec2_cross(ac, s) / denom;
    float u = vec2_cross(ac, r) / denom;

    if (tt < 0.0f || tt > 1.0f || u < 0.0f || u > 1.0f) return 0;

    if (t) *t = tt;
    return 1;
}

static inline int seg_clip(Segment s, Rect r, Segment *out)
{
    // returns 1 if any part of s is inside r,
    // and writes the clipped segment to *out
    // returns 0 if the segment is entirely outside
    float dx = s.b.x - s.a.x;
    float dy = s.b.y - s.a.y;

    // one pair per rect edge: left, right, top, bottom
    float p[4] = { -dx, dx, -dy, dy };
    float q[4] = {
        s.a.x - r.min.x,
        r.max.x - s.a.x,
        s.a.y - r.min.y,
        r.max.y - s.a.y
    };

    float t0 = 0.0f;
    float t1 = 1.0f;

    for (int i = 0; i < 4; i++) {
        if (p[i] == 0.0f) {
            // parallel to this edge: outside if
            // on the wrong side of it
            if (q[i] < 0.0f) return 0;
            continue;
        }

        float t = q[i] / p[i];

        if (p[i] < 0.0f) {
            if (t > t1) return 0;
            if (t > t0) t0 = t;
        } else {
            if (t < t0) return 0;
            if (t < t1) t1 = t;
        }
    }

    out->a = vec2_lerp(s.a, s.b, t0);
    out->b = vec2_lerp(s.a, s.b, t1);
    return 1;
}


// ++++ rect ++++

static inline int rect_contains(Rect r, Vec2 p)
{
    return p.x >= r.min.x && p.x < r.max.x &&
    p.y >= r.min.y && p.y < r.max.y;
}

static inline int rect_overlap(Rect a, Rect b)
{
    return a.min.x < b.max.x && b.min.x < a.max.x &&
    a.min.y < b.max.y && b.min.y < a.max.y;
}

static inline void rect_edges(Rect r, Segment out[4])
{
    Vec2 tl = r.min;
    Vec2 tr = vec2(r.max.x, r.min.y);
    Vec2 br = r.max;
    Vec2 bl = vec2(r.min.x, r.max.y);

    out[0] = (Segment){ tl, tr };
    out[1] = (Segment){ tr, br };
    out[2] = (Segment){ br, bl };
    out[3] = (Segment){ bl, tl };
}

static inline Vec2 rect_center(Rect r)
{
    // rect center from min/max
    return vec2((r.min.x + r.max.x) * 0.5f, (r.min.y + r.max.y) * 0.5f);
}

static inline Vec2 rect_size(Rect r)
{
    // rect size from min/max
    return vec2(r.max.x - r.min.x, r.max.y - r.min.y);
}

static inline Rect rect_from_center(Vec2 center, Vec2 size)
{
    // centered-bounds rectangle from pos and size
    Vec2 half = vec2(size.x * 0.5f, size.y * 0.5f);

    return (Rect){
        vec2(center.x - half.x, center.y - half.y),
        vec2(center.x + half.x, center.y + half.y)
    };
}



// ++++ tri ++++

static inline float tri_area2(Triangle t)
{
    // twice the signed area
    // y-down screen space: negative = ccw on screen
    return vec2_cross(vec2_sub(t.b, t.a), vec2_sub(t.c, t.a));
}

static inline Rect tri_bounds(Triangle t)
{
    return (Rect){
        vec2(minf3(t.a.x, t.b.x, t.c.x), minf3(t.a.y, t.b.y, t.c.y)),
        vec2(maxf3(t.a.x, t.b.x, t.c.x), maxf3(t.a.y, t.b.y, t.c.y))
    };
}

static inline int tri_contains(Triangle t, Vec2 p)
{
    float d0 = vec2_cross(vec2_sub(t.b, t.a), vec2_sub(p, t.a));
    float d1 = vec2_cross(vec2_sub(t.c, t.b), vec2_sub(p, t.b));
    float d2 = vec2_cross(vec2_sub(t.a, t.c), vec2_sub(p, t.c));

    int has_neg = d0 < 0 || d1 < 0 || d2 < 0;
    int has_pos = d0 > 0 || d1 > 0 || d2 > 0;

    return !(has_neg && has_pos);
}

static inline Vec3 tri_barycentric(Triangle t, Vec2 p)
{
    // weights of p relative to a, b, c; sum to 1
    // p == wa*a + wb*b + wc*c
    // all >= 0 means inside
    float area2 = tri_area2(t);
    if (area2 == 0.0f) return vec3(0.0f, 0.0f, 0.0f);

    float inv = 1.0f / area2;
    float wa = vec2_cross(vec2_sub(t.c, t.b), vec2_sub(p, t.b)) * inv;
    float wb = vec2_cross(vec2_sub(t.a, t.c), vec2_sub(p, t.c)) * inv;
    float wc = vec2_cross(vec2_sub(t.b, t.a), vec2_sub(p, t.a)) * inv;

    return vec3(wa, wb, wc);
}


// ++++ poly ++++

static inline float poly_area2(Poly p)
{
    if (p.count < 3) return 0.0f;

    float sum = 0.0f;
    for (int i = 0; i < p.count; i++) {
        Vec2 a = p.pts[i];
        Vec2 b = p.pts[(i + 1) % p.count];
        sum += vec2_cross(a, b);
    }
    return sum;
}

static inline int poly_fan(Poly p, Triangle *out, int out_cap)
{
    // convex only. writes count - 2 triangles to out
    // and returns how many.
    // returns 0 if there are fewer than 3 points
    // or out_cap is too small.
    // every triangle keeps the polygon's winding
    int n = p.count - 2;
    if (n < 1 || out_cap < n) return 0;

    for (int i = 0; i < n; i++) {
        out[i] = (Triangle){
            p.pts[0], p.pts[i + 1], p.pts[i + 2]
        };
    }
    return n;
}

static inline int poly_regular(Vec2 center, float radius, int n, float start_angle, Vec2 *out)
{
    // writes n points on a circle around center,
    // starting at start_angle (radians),
    // stepping the same direction as increasing angle.
    // returns n, or 0 if n < 3
    if (n < 3) return 0;

    float step = BL_TAU / (float)n;
    for (int i = 0; i < n; i++) {
        Vec2 dir = vec2_from_angle(start_angle + step * i);
        out[i] = vec2_add(center, vec2_scale(dir, radius));
    }

    return n;
}

static inline int poly_contains(Poly p, Vec2 pt)
{
    // even-odd rule: casts a ray to the right
    // and counts edge crossings.
    // points exactly on an edge may go either way
    int inside = 0;

    for (int i = 0, j = p.count - 1; i < p.count; j = i++) {
        Vec2 a = p.pts[i];
        Vec2 b = p.pts[j];

        if ((a.y > pt.y) != (b.y > pt.y)) {
            float x = a.x + (pt.y - a.y) * (b.x - a.x) / (b.y - a.y);
            if (pt.x < x) inside = !inside;
        }
    }

    return inside;
}

static inline int poly_corner_convex(Poly p, int i, float winding_sign)
{
    // 1 if the corner at index i bends the same way
    // as the polygon's overall winding.
    // winding_signs is the sign of poly_area2 (pass +1.0f or -1.0f)
    Vec2 prev = p.pts[(i + p.count - 1) % p.count];
    Vec2 cur = p.pts[i];
    Vec2 next = p.pts[(i + 1) % p.count];

    float c = vec2_cross(vec2_sub(cur, prev), vec2_sub(next, cur));
    return c * winding_sign > 0.0f;
}

static inline int poly_is_ear(Poly p, int i, float winding_sign)
{
    // 1 if the corner at index i can be cut off:
    // it is convex, and no other vertex lies
    // inside the triangle (prev, cur, next)
    if (!poly_corner_convex(p, i, winding_sign)) return 0;

    int ip = (i + p.count - 1) % p.count;
    int in = (i + 1) % p.count;

    Triangle t = {
        p.pts[ip], p.pts[i], p.pts[in]
    };

    for (int k = 0; k < p.count; k++) {
        if (k == ip || k == i ||  k == in) continue;
        if (tri_contains(t, p.pts[k])) return 0;
    }

    return 1;
}

static inline int poly_live_is_ear(Poly p, const int *idx, int m, int k, float winding_sign)
{
    // ear test over a list of live points.
    // idx holds m indeces into p.pts (the points still alive, in polygon order)
    // k is position in idx (0..m-1), not an index into p.pts
    int kp = (k + m - 1) % m;
    int kn = (k + 1) % m;

    Vec2 prev = p.pts[idx[kp]];
    Vec2 cur = p.pts[idx[k]];
    Vec2 next = p.pts[idx[kn]];

    float c = vec2_cross(vec2_sub(cur, prev), vec2_sub(next, cur));
    if (c * winding_sign <= 0.0f) return 0;

    Triangle t = { prev, cur, next };

    for (int j = 0; j < m; j++) {
        if (j == kp || j == k || j == kn) continue;
        if (tri_contains(t, p.pts[idx[j]])) return 0;
    }

    return 1;
}

static inline int poly_ear_clip(Poly p, int *scratch, Triangle *out, int out_cap)
{
    // triangulates a simple polygon (convex or concave) by ear clipping
    // scratch: caller array of p.count ints
    // out: caller array with room for p.count - 2 triangles
    // returns the number of triangles written. if it less than p.count -2,
    // no ear could be found (the polygon is not simple)
    // and holds what was cut so far.
    // returns 0 if there are fewer than 3 points or out_cap is too small
    int n = p.count - 2;
    if (n < 1 || out_cap < n) return 0;

    for (int i = 0; i < p.count; i++) scratch[i] = i;

    float sign = (poly_area2(p) > 0.0f) ? 1.0f : -1.0f;
    int m = p.count;
    int written = 0;

    while (m > 3) {
        int found = -1;
        for (int k = 0; k < m; k++) {
            if (poly_live_is_ear(p, scratch, m, k, sign)) {
                found = k;
                break;
            }
        }
        if (found < 0) return written;

        int kp = (found + m - 1) % m;
        int kn = (found + 1) % m;
        out[written++] = (Triangle){
            p.pts[scratch[kp]], p.pts[scratch[found]], p.pts[scratch[kn]]
        };

        // remove the cut point from the live list
        for (int k = found; k < m - 1; k++) {
            scratch[k] = scratch[k + 1];
        }
        m--;
    }

    out[written++] = (Triangle){
        p.pts[scratch[0]], p.pts[scratch[1]], p.pts[scratch[2]]
    };

    return written;
}


// ++++ circle ++++

static inline int circle_contains(Circle c, Vec2 p)
{
    return vec2_len_sq(vec2_sub(p, c.center)) < c.radius * c.radius;
}

static inline Rect circle_bounds(Circle c)
{
    return (Rect){
        vec2(c.center.x - c.radius, c.center.y - c.radius),
        vec2(c.center.x + c.radius, c.center.y + c.radius)
    };
}

static inline int circle_overlap(Circle a, Circle b)
{
    float r = a.radius + b.radius;
    return vec2_len_sq(vec2_sub(b.center, a.center)) < r * r;
}

#endif // BLIP_GEOM_H
