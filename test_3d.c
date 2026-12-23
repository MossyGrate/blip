#include <stdio.h>
#include <math.h>

#include "bl_test.h"
#include "bl_vec.h"
#include "bl_mat.h"


static void check_vec3_basic(void);
static void check_vec3_dot(void);
static void check_vec3_cross(void);
static void check_vec3_len(void);
static void check_vec3_normalize(void);
static void check_vec3_lerp(void);

static void check_mat4_identity(void);
static void check_mat4_mul_vec4(void);
static void check_mat4_mul(void);
static void check_mat4_translate(void);
static void check_mat4_scale(void);
static void check_mat4_rotate_z_cs(void);
static void check_mat4_rotate_z(void);
static void check_mat4_rotate_x_cs(void);
static void check_mat4_rotate_x(void);
static void check_mat4_rotate_y_cs(void);
static void check_mat4_rotate_y(void);
static void check_mat4_trs(void);
static void check_mat4_look_at(void);
static void check_mat4_perspective(void);
static void check_mat4_orthographic(void);
static void check_mat4_transpose(void);
static void check_mat4_mul_point(void);
static void check_mat4_mul_dir(void);


int main(void)
{
    check_vec3_basic();
    check_vec3_dot();
    check_vec3_cross();
    check_vec3_len();
    check_vec3_normalize();
    check_vec3_lerp();
    check_mat4_identity();
    check_mat4_mul_vec4();
    check_mat4_mul();
    check_mat4_translate();
    check_mat4_scale();
    check_mat4_rotate_z_cs();
    check_mat4_rotate_z();
    check_mat4_rotate_x_cs();
    check_mat4_rotate_x();
    check_mat4_rotate_y_cs();
    check_mat4_rotate_y();
    check_mat4_trs();
    check_mat4_look_at();
    check_mat4_perspective();
    check_mat4_orthographic();
    check_mat4_transpose();
    check_mat4_mul_point();
    check_mat4_mul_dir();

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}


static void check_vec3_basic(void)
{
    Vec3 a = vec3(1, 2, 3);
    Vec3 b = vec3(4, -5, 6);
    Vec3 zero = vec3(0, 0, 0);

    CHECK_VEC3(vec3_add(a, b), 5, -3, 9);
    CHECK_VEC3(vec3_add(a, zero), 1, 2, 3);

    CHECK_VEC3(vec3_sub(a, b), -3, 7, -3);
    CHECK_VEC3(vec3_sub(b, a), 3, -7, 3);
    CHECK_VEC3(vec3_sub(a, a), 0, 0, 0);

    CHECK_VEC3(vec3_scale(a, 2.0f), 2, 4, 6);
    CHECK_VEC3(vec3_scale(a, -1.0f), -1, -2, -3);
    CHECK_VEC3(vec3_scale(a, 0.0f), 0, 0, 0);
}

static void check_vec3_dot(void)
{
    Vec3 a = vec3(1, 2, 3);
    Vec3 b = vec3(4, -5, 6);
    Vec3 x = vec3(1, 0, 0);
    Vec3 y = vec3(0, 1, 0);
    Vec3 z = vec3(0, 0, 1);

    // 1*4 + 2*(-5) + 3*6
    CHECK_NEAR(vec3_dot(a, b), 12.0f);
    CHECK_NEAR(vec3_dot(b, a), 12.0f); // symmetric

    // with itself: squared length, 1 + 4 + 9
    CHECK_NEAR(vec3_dot(a, a), 14.0f);

    // opposite direction
    CHECK_NEAR(vec3_dot(a, vec3_scale(a, -1.0f)), -14.0f);

    // perpendicular axes
    CHECK_NEAR(vec3_dot(x, y), 0.0f);
    CHECK_NEAR(vec3_dot(y, z), 0.0f);
    CHECK_NEAR(vec3_dot(x, z), 0.0f);

    // a unit axis with itself
    CHECK_NEAR(vec3_dot(x, x), 1.0f);

    // zero vector
    CHECK_NEAR(vec3_dot(a, vec3(0, 0, 0)), 0.0f);
}

static void check_vec3_cross(void)
{
    Vec3 a = vec3(1, 2, 3);
    Vec3 b = vec3(4, -5, 6);
    Vec3 x = vec3(1, 0, 0);
    Vec3 y = vec3(0, 1, 0);
    Vec3 z = vec3(0, 0, 1);

    // general case
    CHECK_VEC3(vec3_cross(a, b), 27, 6, -13);
    CHECK_VEC3(vec3_cross(b, a), -27, -6, 13); // swapping the order flips the sign

    // the right-handed convention: x cross y is +z, and it cycles
    CHECK_VEC3(vec3_cross(x, y), 0, 0, 1);
    CHECK_VEC3(vec3_cross(y, z), 1, 0, 0);
    CHECK_VEC3(vec3_cross(z, x), 0, 1, 0);
    CHECK_VEC3(vec3_cross(y, x), 0, 0, -1);

    // parallel vectors give zero
    CHECK_VEC3(vec3_cross(a, a), 0, 0, 0);
    CHECK_VEC3(vec3_cross(a, vec3_scale(a, 2.0f)), 0, 0, 0);

    // the result is perpendicular to both inputs
    Vec3 n = vec3_cross(a, b);
    CHECK_NEAR(vec3_dot(n, a), 0.0f);
    CHECK_NEAR(vec3_dot(n, b), 0.0f);

    // flat in xy plane, it matches the 2D cross product (the z part)
    CHECK_NEAR(vec3_cross(vec3(2, 3, 0), vec3(5, 7, 0)).z,
    vec2_cross(vec2(2, 3), vec2(5, 7)));
}

static void check_vec3_len(void)
{
        Vec3 a = vec3(1, 2, 3);
    Vec3 zero = vec3(0, 0, 0);

    // squared length
    CHECK_NEAR(vec3_len_sq(a), 14.0f);
    CHECK_NEAR(vec3_len_sq(vec3(2, 3, 6)), 49.0f);
    CHECK_NEAR(vec3_len_sq(zero), 0.0f);
    CHECK_NEAR(vec3_len_sq(vec3_scale(a, -1.0f)), 14.0f);

    // length, using whole-number triples so the answers are exact
    CHECK_NEAR(vec3_len(vec3(3, 4, 0)), 5.0f);
    CHECK_NEAR(vec3_len(vec3(2, 3, 6)), 7.0f);
    CHECK_NEAR(vec3_len(vec3(1, 2, 2)), 3.0f);
    CHECK_NEAR(vec3_len(zero), 0.0f);

    // unit axes
    CHECK_NEAR(vec3_len(vec3(1, 0, 0)), 1.0f);
    CHECK_NEAR(vec3_len(vec3(0, 1, 0)), 1.0f);
    CHECK_NEAR(vec3_len(vec3(0, 0, 1)), 1.0f);

    // scaling a vector scales its length; direction does not matter for length
    CHECK_NEAR(vec3_len(vec3_scale(vec3(2, 3, 6), 2.0f)), 14.0f);
    CHECK_NEAR(vec3_len(vec3_scale(a, -1.0f)), vec3_len(a));

    // length squared agrees with len_sq
    CHECK_NEAR(vec3_len(a) * vec3_len(a), 14.0f);
}

static void check_vec3_normalize(void)
{
    // whole-number triples, so the result are exact
    CHECK_VEC3(vec3_normalize(vec3(3, 4, 0)), 0.6f, 0.8f, 0.0f);
    CHECK_VEC3(vec3_normalize(vec3(2, 3, 6)), 2.0f / 7.0f, 3.0f / 7.0f, 6.0f / 7.0f);

    // negative direction is kept
    CHECK_VEC3(vec3_normalize(vec3(-3, -4, 0)), -0.6f, -0.8f, 0);

    // an axis is already unit length
    CHECK_VEC3(vec3_normalize(vec3(1, 0, 0)), 1, 0, 0);

    // the result always has length 1
    CHECK_NEAR(vec3_len(vec3_normalize(vec3(1, 2, 3))), 1.0f);

    // a scaled copy normalizes to the same direction
    Vec3 a = vec3(1, 2, 3);
    CHECK_NEAR(vec3_dot(vec3_normalize(a), vec3_normalize(vec3_scale(a, 5.0f))), 1.0f);

    // zero vector: no direction, returs zero
    CHECK_VEC3(vec3_normalize(vec3(0, 0, 0)), 0, 0, 0);
}

static void check_vec3_lerp(void)
{
    Vec3 a = vec3(1, 2, 3);
    Vec3 b = vec3(5, -2, 7);

    // the ends and the points between
    CHECK_VEC3(vec3_lerp(a, b, 0.0f), 1, 2, 3);
    CHECK_VEC3(vec3_lerp(a, b, 1.0f), 5, -2, 7);
    CHECK_VEC3(vec3_lerp(a, b, 0.5f), 3, 0, 5);
    CHECK_VEC3(vec3_lerp(a, b, 0.25f), 2, 1, 4);

    // t outside 0..1 extrapolates
    CHECK_VEC3(vec3_lerp(a, b, 2.0f), 9, -6, 11);
    CHECK_VEC3(vec3_lerp(a, b, -1.0f), -3, 6, -1);

    // the same point at both ends stays put
    CHECK_VEC3(vec3_lerp(a, a, 0.3f), 1, 2, 3);

    // z interpolates on its own
    CHECK_VEC3(vec3_lerp(vec3(0,0,0), vec3(0,0,10), 0.3f), 0, 0, 3);

    // flat in the xy plane it agrees with vec2_lerp
    Vec2 v2 = vec2_lerp(vec2(0, 0), vec2(10, 20), 0.3f);
    Vec3 v3 = vec3_lerp(vec3(0, 0, 0), vec3(10, 20, 0), 0.3f);
    CHECK_NEAR(v3.x, v2.x);
    CHECK_NEAR(v3.y, v2.y);
    CHECK_NEAR(v3.z, 0.0f);
}

static void check_mat4_identity(void)
{
    Mat4 i = mat4_identity();

    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            CHECK_NEAR(i.m[r * 4 + c], (r == c) ? 1.0f : 0.0f);
        }
    }
}

static void check_mat4_mul_vec4(void)
{
    // identity returns its input unchanged
    CHECK_VEC4(mat4_mul_vec4(mat4_identity(), vec4(5, 7, 9, 1)), 5, 7, 9, 1);

    // distinct numbers in every slot, so any swapped index shows up
    Mat4 g = {{
        1,  2,  3,  4,
        5,  6,  7,  8,
        9,  10, 11, 12,
        13, 14, 15, 16
    }};
    CHECK_VEC4(mat4_mul_vec4(g, vec4(1, 2, 3, 4)), 30, 70, 110, 150);

    // a unit input picks out one column: row-major
    CHECK_VEC4(mat4_mul_vec4(g, vec4(1, 0, 0, 0)), 1, 5, 9, 13);

    // translation lives in the last column
    Mat4 t = {{
        1, 0, 0, 10,
        0, 1, 0, 20,
        0, 0, 1, 30,
        0, 0, 0, 1
    }};
    CHECK_VEC4(mat4_mul_vec4(t, vec4(1, 2, 3, 1)), 11, 22, 33, 1);  // a point (w = 1) moves
    CHECK_VEC4(mat4_mul_vec4(t, vec4(1, 2, 3, 0)), 1, 2, 3, 0); // a direction (w = 0) does not

    // scale on the diagonal
    Mat4 s = {{
        2, 0, 0, 0,
        0, 3, 0, 0,
        0, 0, 4, 0,
        0, 0, 0, 1
    }};
    CHECK_VEC4(mat4_mul_vec4(s, vec4(1, 1, 1, 1)), 2, 3, 4, 1);

    // 90 degrees about z, right handed: x turns into y
    Mat4 r = {{
        0, -1, 0, 0,
        1, 0, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    }};
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 1)), 0, 1, 0, 1);

    // the bottom row can write w: the hook perspective
    Mat4 p = {{
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, -1, 0
    }};
    CHECK_VEC4(mat4_mul_vec4(p, vec4(1, 2, -5, 1)), 1, 2, -5, 5);
}

static void check_mat4_mul(void)
{
    Mat4 id = mat4_identity();
    Mat4 g = {{
        1, 2, 3, 4,
        5, 6, 7, 8,
        9, 10, 11, 12,
        13, 14, 15, 16
    }};

    // identity on either side changes nothing
    CHECK_MAT4(mat4_mul(id, g), 1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16);
    CHECK_MAT4(mat4_mul(g, id), 1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16);

    // distinct numbers everywhere: any swapped index shows up
    CHECK_MAT4(mat4_mul(g, g), 90,100,110,120, 202,228,254,280, 314,356,398,440, 426,484,542,600);

    Mat4 t = {{1,0,0,10, 0,1,0,20, 0,0,1,30, 0,0,0,1}}; // translate (10,20,30)
    Mat4 s = {{2,0,0,0, 0,3,0,0, 0,0,4,0, 0,0,0,1}};    // scale (2,3,4)

    // order matters: t * s scales first, then moves. s * t moves first, then scales
    CHECK_MAT4(mat4_mul(t, s), 2,0,0,10, 0,3,0,20, 0,0,4,30, 0,0,0,1);
    CHECK_MAT4(mat4_mul(s, t), 2,0,0,20, 0,3,0,60, 0,0,4,120, 0,0,0,1);

    // two 90 degree turns about z make a 180 degree turn
    Mat4 r = {{0,-1,0,0, 1,0,0,0, 0,0,1,0, 0,0,0,1}};
    CHECK_MAT4(mat4_mul(r, r), -1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,0,0,1);

    // the product acts like applying both: (a * b) * v == a * (b * v)
    Vec4 v = vec4(1, 1, 1, 1);
    CHECK_VEC4(mat4_mul_vec4(mat4_mul(t, s), v), 12, 23, 34, 1);  // (2,3,4), then +(10,20,30)
    CHECK_VEC4(mat4_mul_vec4(mat4_mul(s, t), v), 22, 63, 124, 1); // +(10,20,30), then *(2,3,4)
}

static void check_mat4_translate(void)
{
    // the offsets land in the last column
    CHECK_MAT4(mat4_translate(10, 20, 30), 1,0,0,10, 0,1,0,20, 0,0,1,30, 0,0,0,1);

    // no offset is the identity
    CHECK_MAT4(mat4_translate(0, 0, 0), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // a point moves, a direction does not
    CHECK_VEC4(mat4_mul_vec4(mat4_translate(10, 20, 30), vec4(1, 2, 3, 1)), 11, 22, 33, 1);
    CHECK_VEC4(mat4_mul_vec4(mat4_translate(10, 20, 30), vec4(1, 2, 3, 0)), 1, 2, 3, 0);

    // negative offsets
    CHECK_VEC4(mat4_mul_vec4(mat4_translate(-5, 0, 2), vec4(5, 5, 5, 1)), 0, 5, 7, 1);

    // two translation add up, in either order
    Mat4 a = mat4_translate(1, 2, 3);
    Mat4 b = mat4_translate(10, 20, 30);
    CHECK_MAT4(mat4_mul(a, b), 1,0,0,11, 0,1,0,22, 0,0,1,33, 0,0,0,1);
    CHECK_MAT4(mat4_mul(b, a), 1,0,0,11, 0,1,0,22, 0,0,1,33, 0,0,0,1);

    // the opposite offset undoes it
    CHECK_MAT4(mat4_mul(mat4_translate(-10, -20, -30), b), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
}

static void check_mat4_scale(void)
{
    // the factors land on the diagonal
    CHECK_MAT4(mat4_scale(2, 3, 4), 2,0,0,0, 0,3,0,0, 0,0,4,0, 0,0,0,1);

    // a factor of 1 on every axis is the identity
    CHECK_MAT4(mat4_scale(1, 1, 1), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // points and directions both scale
    CHECK_VEC4(mat4_mul_vec4(mat4_scale(2, 3, 4), vec4(1, 1, 1, 1)), 2, 3, 4, 1);
    CHECK_VEC4(mat4_mul_vec4(mat4_scale(2, 3, 4), vec4(1, 1, 1, 0)), 2, 3, 4, 0);

    // a negative factor mirrors that axis
    CHECK_VEC4(mat4_mul_vec4(mat4_scale(-1, 1, 1), vec4(5, 6, 7, 1)), -5, 6, 7, 1);

    // scale is around the origin: a point not at
    // the origin also moves away from it
    CHECK_VEC4(mat4_mul_vec4(mat4_scale(2, 2, 2), vec4(3, 4, 5, 1)), 6, 8, 10, 1);

    // scale then translate differs from translate then scale
    Mat4 s = mat4_scale(2, 3, 4);
    Mat4 t = mat4_translate(10, 20, 30);
    CHECK_MAT4(mat4_mul(t, s), 2,0,0,10, 0,3,0,20, 0,0,4,30, 0,0,0,1);
    CHECK_MAT4(mat4_mul(s, t), 2,0,0,20, 0,3,0,60, 0,0,4,120, 0,0,0,1);

    // scalling by the reciprocals undoes it
    CHECK_MAT4(mat4_mul(mat4_scale(0.5f, 1.0f / 3.0f, 0.25f), s), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
}

static void check_mat4_rotate_z_cs(void)
{
    // exact cosine and sine of 0, 90 and 180 degrees
    CHECK_MAT4(mat4_rotate_z_cs(1, 0), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_z_cs(0, 1), 0,-1,0,0, 1,0,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_z_cs(-1, 0), -1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,0,0,1);

    // a 3-4-5 rotation: c = 0.6, s = 0.8 is a real angle (about 53 degrees), with no trig call needed
    Mat4 r = mat4_rotate_z_cs(0.6f, 0.8f);
    CHECK_MAT4(r, 0.6f,-0.8f,0,0, 0.8f,0.6f,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 1)), 0.6f, 0.8f, 0, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 1, 0, 1)), -0.8f, 0.6f, 0, 1);

    // applying it twice doubles the angle: cos(2a) = c*c - s*s, sin(2a) = 2*c*s
    CHECK_MAT4(mat4_mul(r, r), -0.28f,-0.96f,0,0, 0.96f,-0.28f,0,0, 0,0,1,0, 0,0,0,1);

    // it matches the angle version element for element
    Mat4 a = mat4_rotate_z(0.7f);
    Mat4 b = mat4_rotate_z_cs(cosf(0.7f), sinf(0.7f));
    for (int i = 0; i < 16; i++) CHECK_NEAR(a.m[i], b.m[i]);
}

static void check_mat4_rotate_z(void)
{
    // no turn is the identity
    CHECK_MAT4(mat4_rotate_z(0.0f), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // quarter and half turns
    CHECK_MAT4(mat4_rotate_z(BL_HALFPI), 0,-1,0,0, 1,0,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_z(BL_PI), -1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,0,0,1);

    // x turns into y, y turns into -x, z does not move
    Mat4 r = mat4_rotate_z(BL_HALFPI);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 1)), 0, 1, 0, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 1, 0, 1)), -1, 0, 0, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 5, 1)), 0, 0, 5, 1);

    // directions rotate too (w = 0)
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 0)), 0, 1, 0, 0);

    // 45 degrees: x lands halfway between x and y
    Mat4 r45 = mat4_rotate_z(BL_PI / 4.0f);
    CHECK_VEC4(mat4_mul_vec4(r45, vec4(1, 0, 0, 1)), 0.70710678f, 0.70710678f, 0, 1);

    // two quarter turns make a half turn
    CHECK_MAT4(mat4_mul(r, r), -1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,0,0,1);

    // the opposite angle undoes it
    CHECK_MAT4(mat4_mul(mat4_rotate_z(-0.7f), mat4_rotate_z(0.7f)), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // a rotation keeps lengths: (3,4,0) stays 5 from the origin
    Vec4 p = mat4_mul_vec4(mat4_rotate_z(1.0f), vec4(3, 4, 0, 1));
    CHECK_NEAR(vec3_len(vec3(p.x, p.y, p.z)), 5.0f);
}

static void check_mat4_rotate_x_cs(void)
{
    // exact cosine and sine of 0, 90 and 180 degrees
    CHECK_MAT4(mat4_rotate_x_cs(1, 0), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_x_cs(0, 1), 1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_x_cs(-1, 0), 1,0,0,0, 0,-1,0,0, 0,0,-1,0, 0,0,0,1);

    // c = 0.6, s = 0.8: a real angle (about 53 degrees) with no trig call
    Mat4 r = mat4_rotate_x_cs(0.6f, 0.8f);
    CHECK_MAT4(r, 1,0,0,0, 0,0.6f,-0.8f,0, 0,0.8f,0.6f,0, 0,0,0,1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 1, 0, 1)), 0, 0.6f, 0.8f, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 1, 1)), 0, -0.8f, 0.6f, 1);

    // applying it twice doubles the angle: cos(2a) = -0.28, sin(2a) = 0.96
    CHECK_MAT4(mat4_mul(r, r), 1,0,0,0, 0,-0.28f,-0.96f,0, 0,0.96f,-0.28f,0, 0,0,0,1);

    // it matches the angle version element for element
    Mat4 a = mat4_rotate_x(0.7f);
    Mat4 b = mat4_rotate_x_cs(cosf(0.7f), sinf(0.7f));
    for (int i = 0; i < 16; i++) CHECK_NEAR(a.m[i], b.m[i]);
}

static void check_mat4_rotate_x(void)
{
    // no turns is the identity
    CHECK_MAT4(mat4_rotate_x(0.0f), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // quarter and half turns
    CHECK_MAT4(mat4_rotate_x(BL_HALFPI), 1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_x(BL_PI), 1,0,0,0, 0,-1,0,0, 0,0,-1,0, 0,0,0,1);

    // y turns into z, z turns into -y, x does not move
    Mat4 r = mat4_rotate_x(BL_HALFPI);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 1, 0, 1)), 0, 0, 1, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 1, 1)), 0, -1, 0, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(5, 0, 0, 1)), 5, 0, 0, 1);

    // directions rotate too (w = 0)
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 1, 0, 0)), 0, 0, 1, 0);

    // 45 degrees: y lands halfway between y and z
    Mat4 r45 = mat4_rotate_x(BL_PI / 4.0f);
    CHECK_VEC4(mat4_mul_vec4(r45, vec4(0, 1, 0, 1)), 0, 0.70710678f, 0.70710678f, 1);

    // two quarter turns make a half turn
    CHECK_MAT4(mat4_mul(r, r), 1,0,0,0, 0,-1,0,0, 0,0,-1,0, 0,0,0,1);

    // the opposite angle undoes it
    CHECK_MAT4(mat4_mul(mat4_rotate_x(-0.7f), mat4_rotate_x(0.7f)), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // a rotation keeps length: (0,3,4) stays 5 from the origin
    Vec4 p = mat4_mul_vec4(mat4_rotate_x(1.0f), vec4(0, 3, 4, 1));
    CHECK_NEAR(vec3_len(vec3(p.x, p.y, p.z)), 5.0f);
}

static void check_mat4_rotate_y_cs(void)
{
    // exact cosine and sine of 0, 90 and 180 degrees
    CHECK_MAT4(mat4_rotate_y_cs(1, 0), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_y_cs(0, 1), 0,0,1,0, 0,1,0,0, -1,0,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_y_cs(-1, 0), -1,0,0,0, 0,1,0,0, 0,0,-1,0, 0,0,0,1);

    // c = 0.6, s = 0.8: a real angle (about 53 degrees) with no trig call
    Mat4 r = mat4_rotate_y_cs(0.6f, 0.8f);
    CHECK_MAT4(r, 0.6f,0,0.8f,0, 0,1,0,0, -0.8f,0,0.6f,0, 0,0,0,1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 1, 1)), 0.8f, 0, 0.6f, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 1)), 0.6f, 0, -0.8f, 1);

    // applying it twice doubles the angle: cos(2a) = -0.28, sin(2a) = 0.96
    CHECK_MAT4(mat4_mul(r, r), -0.28f,0,0.96f,0, 0,1,0,0, -0.96f,0,-0.28f,0, 0,0,0,1);

    // it matches the angle version element for element
    Mat4 a = mat4_rotate_y(0.7f);
    Mat4 b = mat4_rotate_y_cs(cosf(0.7f), sinf(0.7f));
    for (int i = 0; i < 16; i++) CHECK_NEAR(a.m[i], b.m[i]);
}

static void check_mat4_rotate_y(void)
{
    // no turns is the identity
    CHECK_MAT4(mat4_rotate_y(0.0f), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // quarter and half turns
    CHECK_MAT4(mat4_rotate_y(BL_HALFPI), 0,0,1,0, 0,1,0,0, -1,0,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_rotate_y(BL_PI), -1,0,0,0, 0,1,0,0, 0,0,-1,0, 0,0,0,1);

    // z turns into x, x turns into -z, y does not move
    Mat4 r = mat4_rotate_y(BL_HALFPI);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 1, 1)), 1, 0, 0, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(1, 0, 0, 1)), 0, 0, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 5, 0, 1)), 0, 5, 0, 1);

    // directions rotate too (w = 0)
    CHECK_VEC4(mat4_mul_vec4(r, vec4(0, 0, 1, 0)), 1, 0, 0, 0);

    // 45 degrees: z lands halfway between x and z
    Mat4 r45 = mat4_rotate_y(BL_PI / 4.0f);
    CHECK_VEC4(mat4_mul_vec4(r45, vec4(0, 0, 1, 1)), 0.70710678f, 0, 0.70710678f, 1);

    // two quarter turns make a half turn
    CHECK_MAT4(mat4_mul(r, r), -1,0,0,0, 0,1,0,0, 0,0,-1,0, 0,0,0,1);

    // the opposite angle undoes it
    CHECK_MAT4(mat4_mul(mat4_rotate_y(-0.7f), mat4_rotate_y(0.7f)), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // a rotation keeps length: (3,0,4) stays 5 from the origin
    Vec4 p = mat4_mul_vec4(mat4_rotate_y(1.0f), vec4(3, 0, 4, 1));
    CHECK_NEAR(vec3_len(vec3(p.x, p.y, p.z)), 5.0f);
}

static void check_mat4_trs(void)
{
    Vec3 zero = vec3(0, 0, 0);
    Vec3 one  = vec3(1, 1, 1);

    // identity: pos=(0,0,0), rot=(0,0,0), scale=(1,1,1)
    CHECK_MAT4(mat4_trs(zero, zero, one), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // isolated translation
    CHECK_MAT4(mat4_trs(vec3(3, -4, 5), zero, one),
    1,0,0,3, 0,1,0,-4, 0,0,1,5, 0,0,0,1);

    // isolated scale
    CHECK_MAT4(mat4_trs(zero, zero, vec3(2, 3, 4)),
    2,0,0,0, 0,3,0,0, 0,0,4,0, 0,0,0,1);

    // isolated rotations match single-axis helpers
    CHECK_MAT4(mat4_trs(zero, vec3(BL_HALFPI, 0, 0), one),
    1,0,0,0, 0,0,-1,0, 0,1,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_trs(zero, vec3(0, BL_HALFPI, 0), one),
    0,0,1,0, 0,1,0,0, -1,0,0,0, 0,0,0,1);
    CHECK_MAT4(mat4_trs(zero, vec3(0, 0, BL_HALFPI), one),
    0,-1,0,0, 1,0,0,0, 0,0,1,0, 0,0,0,1);

    // order check (Scale -> Rotate -> Translate)
    // point (1, 0, 0)
    // 1. scale by (2, 3, 4)      -> (2, 0, 0)
    // 2. rotate Y by +90 deg     -> (0, 0, -2)  (+X turns toward -Z)
    // 3. translate by (10, 20, 30) -> (10, 20, 28)
    Mat4 m = mat4_trs(vec3(10, 20, 30), vec3(0, BL_HALFPI, 0), vec3(2, 3, 4));
    CHECK_VEC4(mat4_mul_vec4(m, vec4(1, 0, 0, 1)), 10, 20, 28, 1);

    // origin (0, 0, 0) only moves by translation (proves rotation/scale happen locally)
    CHECK_VEC4(mat4_mul_vec4(m, vec4(0, 0, 0, 1)), 10, 20, 30, 1);

    // direction vector (w = 0) ignores translation, keeps scale + rotation
    CHECK_VEC4(mat4_mul_vec4(m, vec4(1, 0, 0, 0)), 0, 0, -2, 0);

    // euler order check (YXZ: roll Z first, then pitch X, then yaw Y)
    // point (0, 1, 0)
    // 1. roll Z +90 deg  -> (-1, 0, 0)
    // 2. pitch X +90 deg -> (-1, 0, 0) (X is unchanged by rotate_x)
    // 3. yaw Y +90 deg   -> (0, 0, 1)  (-X turns toward +Z)
    Mat4 r_yxz = mat4_trs(zero, vec3(BL_HALFPI, BL_HALFPI, BL_HALFPI), one);
    CHECK_VEC4(mat4_mul_vec4(r_yxz, vec4(0, 1, 0, 1)), 0, 0, 1, 1);
    CHECK_VEC4(mat4_mul_vec4(r_yxz, vec4(1, 0, 0, 1)), 1, 0, 0, 1);
}

static void check_mat4_look_at(void)
{
    Vec3 up = vec3(0, 1, 0);

    // at the origin look down -z is the default view: identity
    CHECK_MAT4(mat4_look_at(vec3(0,0,0), vec3(0,0,-1), up), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // backed up to z = 5 looking at the origin: the world moves 5 away
    CHECK_MAT4(mat4_look_at(vec3(0,0,5), vec3(0,0,0), up), 1,0,0,0, 0,1,0,0, 0,0,1,-5, 0,0,0,1);

    // looking down -z from an off-center position is a pure translation
    Mat4 m = mat4_look_at(vec3(1,2,3), vec3(1,2,2), up);
    CHECK_MAT4(m, 1,0,0,-1, 0,1,0,-2, 0,0,1,-3, 0,0,0,1);
    CHECK_VEC4(mat4_mul_vec4(m, vec4(1,2,3,1)), 0,0,0,1);  // the eye ends at the origin
    CHECK_VEC4(mat4_mul_vec4(m, vec4(1,2,2,1)), 0,0,-1,1); // the target is 1 in front

    // looking down +x matches a quarter turn about y
    CHECK_MAT4(mat4_look_at(vec3(0,0,0), vec3(1,0,0), up), 0,0,1,0, 0,1,0,0, -1,0,0,0, 0,0,0,1);

    // a general direction: eye (1,2,3), target(4,6,3), distance 5
    Mat4 g = mat4_look_at(vec3(1,2,3), vec3(4,6,3), up);
    CHECK_VEC4(mat4_mul_vec4(g, vec4(1,2,3,1)), 0,0,0,1);  // the eye ends at the origin
    CHECK_VEC4(mat4_mul_vec4(g, vec4(4,6,3,1)), 0,0,-5,1); // the target is straight ahead, 5 away
}

static void check_mat4_perspective(void)
{
    // 90 degree fov (so f = 1), aspect 1, near 1, far 3
    Mat4 p = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 3.0f);
    CHECK_MAT4(p, 1,0,0,0, 0,1,0,0, 0,0,-2,-3, 0,0,-1,0);

    // near plane ends at z = -1 and far plane at z = +1 after the divide (z / w)
    CHECK_VEC4(mat4_mul_vec4(p, vec4(0, 0, -1, 1)), 0, 0, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(p, vec4(0, 0, -3, 1)), 0, 0, 3, 3);

    // w becomes the distance in front of the camera: this is the divisor
    CHECK_VEC4(mat4_mul_vec4(p, vec4(0, 0, -2, 1)), 0, 0, 1, 2);

    // half-angle of 45 degrees: the view edge at the near plane lands at +1
    CHECK_VEC4(mat4_mul_vec4(p, vec4(1, 1, -1, 1)), 1, 1, -1, 1);

    // the same x, twice as far away: x / w is half as big
    CHECK_VEC4(mat4_mul_vec4(p, vec4(1, 0, -2, 1)), 1, 0, 1, 2);

    // aspect 2 halves the x scale, so the edge of the view is twice as wide
    Mat4 wide = mat4_perspective(BL_HALFPI, 2.0f, 1.0f, 3.0f);
    CHECK_MAT4(wide, 0.5f,0,0,0, 0,1,0,0, 0,0,-2,-3, 0,0,-1,0);
    CHECK_VEC4(mat4_mul_vec4(wide, vec4(2, 0, -1, 1)), 1, 0, -1, 1);

    // 60 degrees: f = 1 / tan(30 degrees) = sqrt(3)
    Mat4 q = mat4_perspective(BL_PI / 3.0f, 1.0f, 1.0f, 3.0f);
    CHECK_NEAR(q.m[0], sqrtf(3.0f));
    CHECK_NEAR(q.m[5], sqrtf(3.0f));
}

static void check_mat4_orthographic(void)
{
    // symmetric box: x -2..2, y -1..1 near 1, far 3
    Mat4 a = mat4_orthographic(-2, 2, -1, 1, 1, 3);
    CHECK_MAT4(a, 0.5f,0,0,0, 0,1,0,0, 0,0,-1,-2, 0,0,0,1);

    // the near plane maps to z = -1 and the far plane to z = +1
    CHECK_VEC4(mat4_mul_vec4(a, vec4(0, 0, -1, 1)), 0, 0, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(a, vec4(0, 0, -3, 1)), 0, 0, 1, 1);

    // the box corners map to the cube corners
    CHECK_VEC4(mat4_mul_vec4(a, vec4(2, 1, -1, 1)), 1, 1, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(a, vec4(-2, -1, -3, 1)), -1, -1, 1, 1);

    // no foreshortening: the same x and y at two distances land in the same place
    CHECK_VEC4(mat4_mul_vec4(a, vec4(1, 0, -1, 1)), 0.5f, 0, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(a, vec4(1, 0, -3, 1)), 0.5f, 0, 1, 1);

    // off-center box: x and y 0..10, near 1, far 3
    Mat4 b = mat4_orthographic(0, 10, 0, 10, 1, 3);
    CHECK_MAT4(b, 0.2f,0,0,-1, 0,0.2f,0,-1, 0,0,-1,-2, 0,0,0,1);
    CHECK_VEC4(mat4_mul_vec4(b, vec4(0, 0, -1, 1)), -1, -1, -1, 1);
    CHECK_VEC4(mat4_mul_vec4(b, vec4(10, 10, -3, 1)), 1, 1, 1, 1);
    CHECK_VEC4(mat4_mul_vec4(b, vec4(5, 5, -2, 1)), 0, 0, 0, 1);

    // a direction (w = 0) is scaled but not moved
    CHECK_VEC4(mat4_mul_vec4(b, vec4(10, 0, 0, 0)), 2, 0, 0, 0);
}

static void check_mat4_transpose(void)
{
    Mat4 g = {{
        1,  2,  3,  4,
        5,  6,  7,  8,
        9,  10, 11, 12,
        13, 14, 15, 16
    }};

    // the identity is its own transpose
    CHECK_MAT4(mat4_transpose(mat4_identity()), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // distinct numbers everywhere: rows become columns
    CHECK_MAT4(mat4_transpose(g), 1,5,9,13, 2,6,10,14, 3,7,11,15, 4,8,12,16);

    // transposing twice gets the original back
    CHECK_MAT4(mat4_transpose(mat4_transpose(g)), 1,2,3,4, 5,6,7,8, 9,10,11,12, 13,14,15,16);

    // translation moves from the last column to the last row
    CHECK_MAT4(mat4_transpose(mat4_translate(10, 20, 30)), 1,0,0,0, 0,1,0,0, 0,0,1,0, 10,20,30,1);

    // for a pure rotation the transpose is the inverse: transpose(R) * R = identity
    Mat4 rz = mat4_rotate_z(0.7f);
    CHECK_MAT4(mat4_mul(mat4_transpose(rz), rz), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    Vec3 zero = vec3(0, 0, 0);
    Vec3 one = vec3(1, 1, 1);
    Mat4 r = mat4_trs(zero, vec3(0.3f, 0.5f, 0.7f), one);       // all three axes at once
    CHECK_MAT4(mat4_mul(mat4_transpose(r), r), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // the order of a product flips: transpose(a * b) == transpose(b) * transpose(a)
    Mat4 a = mat4_translate(1, 2, 3);
    Mat4 b = mat4_scale(2, 3, 4);
    CHECK_MAT4(mat4_transpose(mat4_mul(a, b)), 2,0,0,0, 0,3,0,0, 0,0,4,0, 1,2,3,1);
    CHECK_MAT4(mat4_mul(mat4_transpose(b), mat4_transpose(a)), 2,0,0,0, 0,3,0,0, 0,0,4,0, 1,2,3,1);
}

static void check_mat4_mul_point(void)
{
    // the identity returns the point unchanged
    CHECK_VEC3(mat4_mul_point(mat4_identity(), vec3(5, 7, 9)), 5, 7, 9);

    // distinct numbers in every slot: row . (1,2,3) plus the last-column entry
    Mat4 g = {{
        1,  2,  3,  4,
        5,  6,  7,  8,
        9,  10, 11, 12,
        13, 14, 15, 16
    }};
    Vec3 gp = mat4_mul_point(g, vec3(1, 2, 3));
    CHECK_VEC3(gp, 18, 46, 74);

    // it agrees with mat4_mul_vec4 at w = 1
    Vec4 v4 = mat4_mul_vec4(g, vec4(1, 2, 3, 1));
    CHECK_NEAR(gp.x, v4.x);
    CHECK_NEAR(gp.y, v4.y);
    CHECK_NEAR(gp.z, v4.z);

    // the builders
    CHECK_VEC3(mat4_mul_point(mat4_translate(10, 20, 30), vec3(1, 2, 3)), 11, 22, 33);
    CHECK_VEC3(mat4_mul_point(mat4_scale(2, 3, 4), vec3(1, 1, 1)), 2, 3, 4);
    CHECK_VEC3(mat4_mul_point(mat4_rotate_z(BL_HALFPI), vec3(1, 0, 0)), 0, 1, 0);

    // a full transform: scale, then rotate, then translate
    Mat4 m = mat4_trs(vec3(10, 20, 30), vec3(0, BL_HALFPI, 0), vec3(2, 3, 4));
    CHECK_VEC3(mat4_mul_point(m, vec3(1, 0, 0)), 10, 20, 28);
    CHECK_VEC3(mat4_mul_point(m, vec3(0, 0, 0)), 10, 20, 30);

    // a view matrix puts the eye at the origin and the target straight ahead
    Mat4 view = mat4_look_at(vec3(1, 2, 3), vec3(1, 2, 2), vec3(0, 1, 0));
    CHECK_VEC3(mat4_mul_point(view, vec3(1, 2, 3)), 0, 0, 0);
    CHECK_VEC3(mat4_mul_point(view, vec3(1, 2, 2)), 0, 0, -1);

    // the documented limit: a projection comes out undivided (w = 2 here is thrown away)
    Mat4 p = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 3.0f);
    CHECK_VEC3(mat4_mul_point(p, vec3(1, 2, -2)), 1, 2, 1);
}

static void check_mat4_mul_dir(void)
{
    // the identity returns the direction unchanged
    CHECK_VEC3(mat4_mul_dir(mat4_identity(), vec3(5, 7, 9)), 5, 7, 9);

    // distinct numbers in every slot: row . (1,2,3), with no last-column term
    Mat4 g = {{
        1,  2,  3,  4,
        5,  6,  7,  8,
        9,  10, 11, 12,
        13, 14, 15, 16
    }};
    CHECK_VEC3(mat4_mul_dir(g, vec3(1, 2, 3)), 14, 38, 62);

    // the point and direction versions differ by exactly the last column: (4, 8, 12)
    CHECK_VEC3(vec3_sub(mat4_mul_point(g, vec3(1, 2, 3)), mat4_mul_dir(g, vec3(1, 2, 3))), 4, 8, 12);

    // it agrees with mat4_mul_vec4 at w = 0
    Vec3 gd = mat4_mul_dir(g, vec3(1, 2, 3));
    Vec4 v4 = mat4_mul_vec4(g, vec4(1, 2, 3, 0));
    CHECK_NEAR(gd.x, v4.x);
    CHECK_NEAR(gd.y, v4.y);
    CHECK_NEAR(gd.z, v4.z);

    // the builders: translation does nothing to a direction, scale and rotation do
    CHECK_VEC3(mat4_mul_dir(mat4_translate(10, 20, 30), vec3(1, 2, 3)), 1, 2, 3);
    CHECK_VEC3(mat4_mul_dir(mat4_scale(2, 3, 4), vec3(1, 1, 1)), 2, 3, 4);
    CHECK_VEC3(mat4_mul_dir(mat4_rotate_z(BL_HALFPI), vec3(1, 0, 0)), 0, 1, 0);

    // a full transform: the direction is scaled and rotated, but not moved
    Mat4 m = mat4_trs(vec3(10, 20, 30), vec3(0, BL_HALFPI, 0), vec3(2, 3, 4));
    CHECK_VEC3(mat4_mul_dir(m, vec3(1, 0, 0)), 0, 0, -2);
    CHECK_VEC3(mat4_mul_dir(m, vec3(0, 0, 0)), 0, 0, 0);       // unlike a point, the origin stays put

    // a view matrix only turns directions: this one is a pure translation, so nothing changes
    Mat4 view = mat4_look_at(vec3(1, 2, 3), vec3(1, 2, 2), vec3(0, 1, 0));
    CHECK_VEC3(mat4_mul_dir(view, vec3(0, 0, -1)), 0, 0, -1);

    // a rotation keeps lengths: (3,4,0) stays 5 long
    CHECK_NEAR(vec3_len(mat4_mul_dir(mat4_rotate_z(1.0f), vec3(3, 4, 0))), 5.0f);

    // the transpose of a pure rotation undoes it
    Mat4 r = mat4_trs(vec3(0, 0, 0), vec3(0.3f, 0.5f, 0.7f), vec3(1, 1, 1));
    CHECK_VEC3(mat4_mul_dir(mat4_transpose(r), mat4_mul_dir(r, vec3(1, 2, 3))), 1, 2, 3);
}
