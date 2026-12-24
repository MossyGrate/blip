#ifndef BLIP_CAMERA_H
#define BLIP_CAMERA_H

// camera


#include "bl_utils.h"
#include "bl_mat.h"


// pitch is clamped to just under straight up or down (~89 degrees),
// because looking exactly along the up vector makes mat4_look_at
// degenerate
#define CAMERA_MAX_PITCH 1.55f

// the closest and orbit camera may get to its target.
// radius 0 would put the eye on the target
#define CAMERA_MIN_RADIUS 0.5f

// where it looks from (placement) and what lens it has.
// the aspect ratio is not stored, because it belongs to
// the screen being drawn to.
// near and far are positive distances in front of
// the camera. fov_y is the full vertical angle, in radians.
typedef struct {
    Vec3 eye, target, up;
    float fov_y, near, far;
} BlCamera;


static inline Mat4 camera_view(BlCamera c)
{
    // the view matrix: world space -> the camera's viewpoint
    // (the camera at the origin, looking down -z).

    return mat4_look_at(c.eye, c.target, c.up);
}

static inline Mat4 camera_proj(BlCamera c, float aspect)
{
    // the projection matrix for a screen of the given
    // width / height ratio.

    return mat4_perspective(c.fov_y, aspect, c.near, c.far);
}

static inline Vec3 camera_forward(BlCamera c)
{
    // the direction the camera looks in, as a unit
    // vector in world space.
    // eye == target gives (0,0,0), since there is no
    // direction to look in.

    return vec3_normalize(vec3_sub(c.target, c.eye));
}

static inline Vec3 camera_right(BlCamera c)
{
    // the camera's right-hand diretion, as a unit vector
    // in world space.
    // it follows the up vector, so a rolled camera has a
    // rolled right.
    // (0,0,0) if the camera is looks along the up vector,
    // because there is no sideways then

    return vec3_normalize(vec3_cross(camera_forward(c), c.up));
}

static inline Vec3 camera_true_up(BlCamera c)
{
    // the direction of the top of the screen, as a unit
    // vector in world space. it is perpendicular to forward
    // and right, unlike c.up, which is only the hint for which
    // way the sky is.
    // (0,0,0) in the same degenerate cases as camera_right.

    return vec3_cross(camera_right(c), camera_forward(c));
}

static inline Vec3 camera_orbit_eye(Vec3 target, float radius, float yaw, float pitch)
{
    pitch = clampf(pitch, -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);
    float cp = cosf(pitch);

    return vec3_add(target, vec3(radius * cp * sinf(yaw),
                                 radius * sinf(pitch),
                                 radius * cp * cosf(yaw)));
}

static inline Vec3 camera_fly_dir(float yaw, float pitch)
{
    // the direction a fly camera looks in, as unit vector.
    // yaw 0, pitch 0 looks down -z (default). an increasing yaw
    // turns toward +x (to the right), and a positive ptich looks up.
    // pitch is clamped like the orbit camerea's, so the view never
    // runs along the up vector.

    pitch = clampf(pitch, -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);
    float cp = cosf(pitch);

    return vec3(cp * sinf(yaw), sinf(pitch), -cp * cosf(yaw));
}

#endif // BLIP_CAMERA_H
