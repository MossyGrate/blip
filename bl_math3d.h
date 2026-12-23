#ifndef BLIP_MATH3D_H
#define BLIP_MATH3D_H

// 3D math
//
//   handedness:  right-handed. +X right, +Y up, +Z toward the viewer,
//                so the camera looks down -Z.
//   vectors:     column vectors, transformed as M * v.
//                a chain reads right to left: P * V * M * v.
//   matrices:    row-major, float m[16], element (row, col) is m[row * 4 + col].
//   winding:     counter-clockwise (as seen in a y-up view) is the front face.
//
// The screen is y-down, so the front-face test flips sign after the viewport
// transform. That is handled in the render layer, not here.

#include "bl_common.h"
#include "bl_math.h"


// ++++ vec3 ++++

static inline Vec3 vec3_add(Vec3 a, Vec3 b)
{
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline Vec3 vec3_sub(Vec3 a, Vec3 b)
{
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline Vec3 vec3_scale(Vec3 a, float s)
{
    return vec3(a.x * s, a.y * s, a.z * s);
}

static inline float vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    return vec3(
    a.y * b.z - a.z * b.y,
    a.z * b.x - a.x * b.z,
    a.x * b.y - a.y * b.x
    );
}

static inline float vec3_len_sq(Vec3 v)
{
    return vec3_dot(v, v);
}

static inline float vec3_len(Vec3 v)
{
    return sqrtf(vec3_len_sq(v));
}

static inline Vec3 vec3_normalize(Vec3 v)
{
    // returns v scaled to length 1.
    // a zero vector has no direction, so it returns (0,0,0)
    float len = vec3_len(v);
    return (len > 0.0f) ? vec3_scale(v, 1.0f / len) : vec3(0.0f, 0.0f, 0.0f);
}

static inline Vec3 vec3_lerp(Vec3 a, Vec3 b, float t)
{
    // a + t * (b - a): t = 0 gives a, t = 1 gives b,
    // anything in between is the point that far along.
    // t outside 0..1 extrapolates past either end.
    // same form as vec2_lerp.
    return vec3_add(a, vec3_scale(vec3_sub(b, a), t));
}


// ++++ vec4 ++++

static inline Vec4 vec4_lerp(Vec4 a, Vec4 b, float t)
{
    return (Vec4){
        .x = lerpf(a.x, b.x, t),
        .y = lerpf(a.y, b.y, t),
        .z = lerpf(a.z, b.z, t),
        .w = lerpf(a.w, b.w, t),
    };
}


// ++++ mat4 ++++

static inline Mat4 mat4_identity(void)
{
    return (Mat4){{
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    }};
}

static inline Vec4 mat4_mul_vec4(Mat4 a, Vec4 v)
{
    // column-vector convention: result = M * v
    return vec4(
        a.m[0]  * v.x + a.m[1]  * v.y + a.m[2]  * v.z + a.m[3]  * v.w,
        a.m[4]  * v.x + a.m[5]  * v.y + a.m[6]  * v.z + a.m[7]  * v.w,
        a.m[8]  * v.x + a.m[9]  * v.y + a.m[10] * v.z + a.m[11] * v.w,
        a.m[12] * v.x + a.m[13] * v.y + a.m[14] * v.z + a.m[15] * v.w
    );
}

static inline Mat4 mat4_mul(Mat4 a, Mat4 b)
{
    // column-vector convention
    // (a * b) * v == a * (b * v), so b is applied first
    Mat4 out;

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            float sum = 0.0f;
            for (int k = 0; k < 4; k++) {
                sum += a.m[row * 4 + k] * b.m[k * 4 + col];
            }
            out.m[row * 4 + col] = sum;
        }
    }

    return out;
}

static inline Mat4 mat4_translate(float x, float y, float z)
{
    // moves points by (x, y, z)
    // directions (w = 0) are not affected
    return (Mat4){{
        1, 0, 0, x,
        0, 1, 0, y,
        0, 0, 1, z,
        0, 0, 0, 1
    }};
}

static inline Mat4 mat4_scale(float x, float y, float z)
{
    // scale points and directions by (x, y, z)
    // around the origin
    return (Mat4){{
        x, 0, 0, 0,
        0, y, 0, 0,
        0, 0, z, 0,
        0, 0, 0, 1
    }};
}

static inline Mat4 mat4_rotate_z_cs(float c, float s)
{
    // rotation about z from a precomputed cosine and sine
    // c and s must satisfy c*c + s*s = 1, or the result
    // also scales.
    // right-handed: a positive angle turns +x toward +y
    return (Mat4){{
        c, -s, 0, 0,
        s,  c, 0, 0,
        0,  0, 1, 0,
        0,  0, 0, 1
    }};
}

static inline Mat4 mat4_rotate_z(float angle)
{
    // rotates about z axis by angle (radians).
    // right-handed: a positive angle turns +x toward +y
    return mat4_rotate_z_cs(cosf(angle), sinf(angle));
}

static inline Mat4 mat4_rotate_x_cs(float c, float s)
{
    // rotates about the x axis by angle (radians).
    // right-handed: a positive angle turns +y toward +z
    return (Mat4){{
        1, 0,  0, 0,
        0, c, -s, 0,
        0, s,  c, 0,
        0, 0,  0, 1
    }};
}

static inline Mat4 mat4_rotate_x(float angle)
{
    return mat4_rotate_x_cs(cosf(angle), sinf(angle));
}

static inline Mat4 mat4_rotate_y_cs(float c, float s)
{
    // rotate about the y axis by angle (radians).
    // right-handed: a positive angle turns +z toward +x
    return (Mat4){{
         c, 0, s, 0,
         0, 1, 0, 0,
        -s, 0, c, 0,
         0, 0, 0, 1
    }};
}

static inline Mat4 mat4_rotate_y(float angle)
{
    return mat4_rotate_y_cs(cosf(angle), sinf(angle));
}

static inline Mat4 mat4_trs(Vec3 pos, Vec3 rot, Vec3 scale)
{
    // translate
    Mat4 T = mat4_translate(pos.x, pos.y, pos.z);

    // angle: pitch, yaw, roll
    Mat4 Rx = mat4_rotate_x(rot.x);
    Mat4 Ry = mat4_rotate_y(rot.y);
    Mat4 Rz = mat4_rotate_z(rot.z);
    Mat4 R = mat4_mul(Ry, mat4_mul(Rx, Rz));

    // scale
    Mat4 S = mat4_scale(scale.x, scale.y, scale.z);

    // column-vector order: scale -> rotate -> translate
    return mat4_mul(T, mat4_mul(R, S));
}

static inline Mat4 mat4_look_at(Vec3 eye, Vec3 target, Vec3 up)
{
    // view matrix for a camera at eye looking at target
    // right-handed: the camera looks down -z,
    // so a point in front of camera ends up with a negative z.
    // up most not be parallel to the view direction,
    // or the result is garbage
    Vec3 f = vec3_normalize(vec3_sub(target, eye));  // forward (-z in view space)
    Vec3 s = vec3_normalize(vec3_cross(f, up));      // right (+x in view space)
    Vec3 u = vec3_cross(s, f);                       // up (+y in view space)

    return (Mat4){{
        s.x,   s.y,  s.z, -vec3_dot(s, eye),
        u.x,   u.y,  u.z, -vec3_dot(u, eye),
        -f.x, -f.y, -f.z,  vec3_dot(f, eye),
        0,     0,    0,    1
    }};
}

static inline Mat4 mat4_perspective(float fov_y, float aspect, float near, float far)
{
    // perspective projection. fov_y is the full
    // vertical field of view in radians,
    // aspect is width / height, near and far
    // are positive distances in front of the camera.
    // right-handed, the camera looks down -z.
    // depth mpats near -> -1 and far -> +1 after
    // the divide by w (opengl-style). the divide itself
    // is not done here.
    // near must be > 0, far > near, aspect > 0, 0 < fov_y < pi,
    // or the result is garbage.
    float f = 1.0f / tanf(fov_y * 0.5f);
    float d = near - far;

    return (Mat4){{
        f / aspect, 0, 0,                0,
        0,          f, 0,                0,
        0,          0, (far + near) / d, 2.0f * far * near / d,
        0,          0, -1,               0
    }};
}

static inline Mat4 mat4_orthographic(float left, float right, float bottom, float top, float near, float far)
{
    // orthographic projection of the box left..right,
    // bottom..top, and near..far in front of the camera.
    // near and far are positive distances. right-handed,
    // the camera looks down -z.
    // same depth range as mat4_perspective: near -> -1, far -> +1.
    // w statys 1, so there is no foreshortening.
    // right != left, top != bottom, far != near, or
    // the result is garbage
    float w = right - left;
    float h = top - bottom;
    float d = far - near;

    return (Mat4){{
        2.0f / w, 0,         0,        -(right + left) / w,
        0,        2.0f / h,  0,        -(top + bottom) / h,
        0,        0,        -2.0f / d, -(far + near) / d,
        0,        0,         0,         1
    }};
}

static inline Mat4 mat4_transpose(Mat4 a)
{
    // swaps rows and columns: out(row, col) = a(col, row)
    Mat4 out;

    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            out.m[col * 4 + row] = a.m[row * 4 + col];
        }
    }

    return out;
}

static inline Vec3 mat4_mul_point(Mat4 a, Vec3 p)
{
    // transforms a point: M * (x, y, z, 1), returns x, y, z
    // for affine matrices, where the result's w stays 1.
    // it does not divide by w. for a projection matrix
    // use mat4_mul_vec4, keep the w, and go through clip_to_screen,
    // because the divide is a real step there (and w <= 0
    // has to be rejected first)
    return vec3(
        a.m[0] * p.x + a.m[1] * p.y + a.m[2]  * p.z + a.m[3],
        a.m[4] * p.x + a.m[5] * p.y + a.m[6]  * p.z + a.m[7],
        a.m[8] * p.x + a.m[9] * p.y + a.m[10] * p.z + a.m[11]
    );
}

static inline Vec3 mat4_mul_dir(Mat4 a, Vec3 d)
{
    // transforms a direction: M * (x, y, z, 0), returns x, y, z
    // directions rotate and scale but are not moved, so the translation
    // column is ignored for affine matrices.
    // one caution: surface normals are not ordinary directions under
    // a non-uniform scale.
    return vec3(
        a.m[0] * d.x + a.m[1] * d.y + a.m[2]  * d.z,
        a.m[4] * d.x + a.m[5] * d.y + a.m[6]  * d.z,
        a.m[8] * d.x + a.m[9] * d.y + a.m[10] * d.z
    );
}


#endif // BLIP_MATH3D_H
