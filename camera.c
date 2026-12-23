// camera.c

#include "bl_utils.h"
#include "bl_camera.h"


BlCameraRig camera_rig_orbit_from(BlCamera cam)
{
    Vec3 off = vec3_sub(cam.eye, cam.target);
    float dist = vec3_len(off);

    BlCameraRig r = {
        .mode = BL_CAMERA_ORBIT,
        .target = cam.target,
        .eye = cam.eye,
        .radius = maxf(dist, CAMERA_MIN_RADIUS),
        .yaw = 0.0f,
        .pitch = 0.0f
    };

    if (dist > 0.0f) {
        r.yaw = atan2f(off.x, off.z);
        // the inner clamp guard asinf against a ratio a rounding
        // error past +-1
        r.pitch = clampf(asinf(clampf(off.y / dist, -1.0f, 1.0f)), -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);
    }

    return r;

}

BlCameraRig camera_rig_fly_from(BlCamera cam)
{
    Vec3 look = vec3_sub(cam.target, cam.eye);
    float dist = vec3_len(look);

    BlCameraRig r = {
        .mode = BL_CAMERA_FLY,
        .target = cam.target,
        .eye = cam.eye,
        .radius = maxf(dist, CAMERA_MIN_RADIUS),
        .yaw = 0.0f,
        .pitch = 0.0f
    };

    if (dist > 0.0f) {
        Vec3 f = vec3_scale(look, 1.0f / dist);
        r.yaw = atan2f(f.x, -f.z);
        r.pitch = clampf(asinf(clampf(f.y, -1.0f, 1.0f)), -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);
    }

    return r;
}


void camera_rig_apply(BlCameraRig *r, BlCameraInput in, BlCamera *cam)
{
    switch (r->mode) {
    case BL_CAMERA_ORBIT: {
            r->yaw += in.yaw;
            // the stored pitch is clamped, so it takes one step of reverse
            // input to come back off the limit
            r->pitch = clampf(r->pitch + in.pitch, -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);
            r->radius = maxf(r->radius + in.zoom, CAMERA_MIN_RADIUS);
            r->eye = camera_orbit_eye(r->target, r->radius, r->yaw, r->pitch);

            // pan: the screen's right and up depend only on the angles,
            // so take them from the camera as it stands after this frame's turn,
            // then move target and eye by the same amount
            BlCamera look = *cam;
            look.eye = r->eye;
            look.target = r->target;
            Vec3 shift = vec3_add(vec3_scale(camera_right(look), in.pan_x),
                                  vec3_scale(camera_true_up(look), in.pan_y));

            r->target = vec3_add(r->target, shift);
            r->eye = vec3_add(r->eye, shift);

            cam->target = r->target;
            cam->eye = r->eye;
            break;
        }

    case BL_CAMERA_FLY:
        r->yaw += in.yaw;
        r->pitch = clampf(r->pitch + in.pitch, -CAMERA_MAX_PITCH, CAMERA_MAX_PITCH);

        // the look direction after this frame's turn, and the strafe
        // direction that goes with it
        Vec3 f = camera_fly_dir(r->yaw, r->pitch);
        Vec3 right = vec3_normalize(vec3_cross(f, cam->up));

        // move the eye: forward/backward along the look direction,
        // and strafe left/right
        r->eye = vec3_add(r->eye, vec3_add(vec3_scale(f, in.forward), vec3_scale(right, in.right)));

        // the target stays r->radius ahead of the eye
        r->target = vec3_add(r->eye, vec3_scale(f, r->radius));

        cam->eye = r->eye;
        cam->target = r->target;
        break;
    }
}

void camera_rig_set_mode(BlCameraRig *r, BlCameraMode mode)
{
    if (r->mode == mode) return;

    r->mode = mode;
    r->yaw = -r->yaw;
    r->pitch = -r->pitch;

    switch (mode) {
    case BL_CAMERA_FLY:
        // the target is one radius ahead of the eye, along the
        // new look direction
        r->target = vec3_add(r->eye, vec3_scale(camera_fly_dir(r->yaw, r->pitch), r->radius));
        break;

    case BL_CAMERA_ORBIT:
        // the eye is one radius out from the target, so the
        // target is that far back from the eye
        r->target = vec3_sub(r->eye, camera_orbit_eye(vec3(0, 0, 0), r->radius, r->yaw, r->pitch));
        break;
    }
}
