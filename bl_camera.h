#ifndef BLIP_CAMERA_H
#define BLIP_CAMERA_H

// camera

#include "bl_common.h"
#include "bl_math3d.h"


// ++++ camera ++++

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


// pitch is clamped to just under straight up or down (~89 degrees),
// because looking exactly along the up vector makes mat4_look_at
// degenerate
#define CAMERA_MAX_PITCH 1.55f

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

// ++++ camera state ++++

// the closest and orbit camera may get to its target.
// radius 0 would put the eye on the target
#define CAMERA_MIN_RADIUS 0.5f

typedef enum {
    BL_CAMERA_ORBIT,
    BL_CAMERA_FLY
} BlCameraMode;

// camera input for this frame, already scaled by speed and dt.
// fly mode will use forward and right, orbit mode uses yaw, pitch and zoom.
// orbit: slide along the screen's right and up, in world units
typedef struct {
    float yaw, pitch;
    float forward, right;
    float zoom;
    float pan_x, pan_y;
} BlCameraInput;

// the state behind a camera. orbit mode drives eye from target,
// radius, yaw and pitch, so eye is a copy for a later switch
// of mode. only the fields a mode owns are use by it.
typedef struct {
    BlCameraMode mode;
    Vec3 target;
    Vec3 eye;
    float radius, yaw, pitch;
} BlCameraRig;


// an orbit rig that produces cam. the radius is raised to CAMERA_MIN_RADIUS
// and the  pitch is clamped  to CAMERA_MAX_PITCH, so a camera outside those
// limits comes back slightly adjusted.
BlCameraRig camera_rig_orbit_from(BlCamera cam);

// a fly rig that reproduces cam: the eye is the position, and yaw
// and pitch are the look direction.
// looking straight up or down, the pitch stops at the limit and the yaw
// is arbitrary.
// radius (the eye-to-target distance) is kept for a later switch back
// to orbit mode.
BlCameraRig camera_rig_fly_from(BlCamera cam);

// apply one frame of input to the rig and writes the resulting eye and
// target into cam. the up vector and the lens (fov_y, near, far) of cam
// are left alone.
void camera_rig_apply(BlCameraRig *r, BlCameraInput in, BlCamera *cam);


// switches the rig to another mode without moving the camera: the eye
// stays put and the view direction stays the same. orbit angles say
// where the eye sits relative to the target, and fly angles say where
// you look from the eye. those are opposite ends of the same line, so
// both angles change sign. the radius carries over. switching to the
// mode the rig is already in does nothing.
void camera_rig_set_mode(BlCameraRig *r, BlCameraMode mode);

#endif // BLIP_CAMERA_H
