#ifndef BLIP_TEST_H
#define BLIP_TEST_H

#include <stdio.h>
#include <math.h>

static int tests_run = 0;
static int tests_failed = 0;

//  ++++ check ++++

#define CHECK(cond) do { \
    tests_run++; \
    if (!(cond)) { \
        tests_failed++; \
        printf("%s:%d: %s\n", __FILE__, __LINE__, #cond); \
    } \
} while (0)

#define CHECK_NEAR(a, b) CHECK(fabsf((a) - (b)) < 0.001f)


//  ++++ segment ++++

#define CHECK_SEG(s, ax, ay, bx, by) do { \
    CHECK_NEAR((s).a.x, ax); CHECK_NEAR((s).a.y, ay); \
    CHECK_NEAR((s).b.x, bx); CHECK_NEAR((s).b.y, by); \
} while (0)


// ++++ vector ++++

#define CHECK_VEC2(v, vx, vy) do { \
    CHECK_NEAR((v).x, vx); CHECK_NEAR((v).y, vy); \
} while (0)

#define CHECK_VEC3(v, vx, vy, vz) do { \
    CHECK_NEAR((v).x, vx); CHECK_NEAR((v).y, vy); CHECK_NEAR((v).z, vz); \
} while (0)

#define CHECK_VEC4(v, vx, vy, vz, vw) do { \
    CHECK_NEAR((v).x, vx); CHECK_NEAR((v).y, vy); \
    CHECK_NEAR((v).z, vz); CHECK_NEAR((v).w, vw);\
} while (0)


// ++++ matrix ++++

#define CHECK_MAT4(a, ...) do { \
    const float e_[16] = { __VA_ARGS__ }; \
    for (int i_ = 0; i_ < 16; i_++) CHECK_NEAR((a).m[i_], e_[i_]); \
} while (0)

#define CHECK_VERT(v, px, py, pz, cr, cg, cb, ca) do { \
    CHECK_VEC3((v).pos, px, py, pz); \
    CHECK_COLOR((v).color, cr, cg, cb, ca); \
} while (0)


// ++++ colors ++++

#define CHECK_COLOR(c, cr, cg, cb, ca) do { \
    CHECK((c).r == (cr)); CHECK((c).g == (cg)); \
    CHECK((c).b == (cb)); CHECK((c).a == (ca)); \
} while (0)

#endif // BLIP_TEST_H
