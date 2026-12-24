#ifndef BLIP_CAMERA_RIG_H
#define BLIP_CAMERA_RIG_H

// camera_rig

#include "bl_vec.h"
#include "bl_camera.h"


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


static inline void camera_input_look(BlCameraInput *in, BlCameraMode mode, float right, float up)
{
    // adds a look request to in: turn the view right by 'right' radians
    // and up by 'up' radians (negative means left and down). fly and orbit
    // angles are negated copies of each other, so in orbit mode the same
    // request swings the eye the other way around the target, and the sign
    // flips here. it adds to in.yaw and in.pitch and touches nothing else,
    // so several sources (keys, mouse, the auto-orbit) can stack.

    float s = (mode == BL_CAMERA_ORBIT) ? -1.0f : 1.0f;
    in->yaw += s * right;
    in->pitch += s * up;
}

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

#endif // BLIP_CAMERA_RIG_H
