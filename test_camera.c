#include <stdio.h>

#include "bl_test.h"
#include "bl_camera.h"
#include "bl_camera_rig.h"


static void check_camera(void);
static void check_camera_orbit_eye(void);

static BlCameraInput input(float yaw, float ptich, float zoom);
static void check_camera_rig(void);
static void check_camera_basis(void);
static void check_camera_true_up(void);

static BlCameraInput pan_in(float x, float y);
static BlCameraRig fresh_rig(BlCamera *cam);
static void check_camera_pan(void);

static void check_camera_fly_dir(void);
static void check_camera_rig_fly_from(void);

static BlCameraInput fly_in(float yaw, float pitch, float forward, float right);
static BlCameraRig fresh_fly(BlCamera *cam);
static void check_camera_fly(void);

static void check_camera_set_mode(void);
static void check_camera_turn_signs(void);

static void check_camera_input_look(void);

int main(void)
{
    check_camera();
    check_camera_orbit_eye();
    check_camera_rig();
    check_camera_basis();
    check_camera_true_up();
    check_camera_pan();
    check_camera_fly_dir();
    check_camera_rig_fly_from();
    check_camera_fly();
    check_camera_set_mode();
    check_camera_turn_signs();
    check_camera_input_look();

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}

static void check_camera(void)
{
    // a camera 5 back from the origin, 90 degree fov, near 1, far 3
    BlCamera c = { vec3(0,0,5), vec3(0,0,0), vec3(0,1,0), BL_HALFPI, 1.0f, 3.0f };

    // placement: the world moves 5 away from the camera
    CHECK_MAT4(camera_view(c), 1,0,0,0, 0,1,0,0, 0,0,1,-5, 0,0,0,1);

    // lens: aspect is an argument, and a wider screen halves the x scale
    CHECK_MAT4(camera_proj(c, 1.0f), 1,0,0,0, 0,1,0,0, 0,0,-2,-3, 0,0,-1,0);
    CHECK_MAT4(camera_proj(c, 2.0f), 0.5f,0,0,0, 0,1,0,0, 0,0,-2,-3, 0,0,-1,0);

    // moving the camera changes the view and leaves the lens alone
    BlCamera d = c;
    d.eye = vec3(1,2,3);
    d.target = vec3(1,2,2);
    CHECK_MAT4(camera_view(d), 1,0,0,-1, 0,1,0,-2, 0,0,1,-3, 0,0,0,1);
    CHECK_MAT4(camera_proj(d, 1.0f), 1,0,0,0, 0,1,0,0, 0,0,-2,-3, 0,0,-1,0);

    // near and far feed the depth rows: far 5 gives (5 + 1) / (1 - 5) and 2 * 5 * 1 / (1 - 5)
    BlCamera e = c;
    e.far = 5.0f;
    CHECK_MAT4(camera_proj(e, 1.0f), 1,0,0,0, 0,1,0,0, 0,0,-1.5f,-2.5f, 0,0,-1,0);

    // a narrower 60 degree lens zooms in: f = 1 / tan(30 degrees) = sqrt(3)
    BlCamera f = c;
    f.fov_y = BL_PI / 3.0f;
    CHECK_NEAR(camera_proj(f, 1.0f).m[0], sqrtf(3.0f));
    CHECK_NEAR(camera_proj(f, 1.0f).m[5], sqrtf(3.0f));

    // the camera functions are the builders with the fields filled in
    Mat4 v1 = camera_view(c);
    Mat4 v2 = mat4_look_at(c.eye, c.target, c.up);
    Mat4 p1 = camera_proj(c, 1.5f);
    Mat4 p2 = mat4_perspective(c.fov_y, 1.5f, c.near, c.far);
    for (int i = 0; i < 16; i++) CHECK_NEAR(v1.m[i], v2.m[i]);
    for (int i = 0; i < 16; i++) CHECK_NEAR(p1.m[i], p2.m[i]);
}

static void check_camera_orbit_eye(void)
{
    Vec3 t0 = vec3(0, 0, 0);

    // the four sides, level with the target
    CHECK_VEC3(camera_orbit_eye(t0, 5, 0.0f, 0.0f), 0, 0, 5);
    CHECK_VEC3(camera_orbit_eye(t0, 5, BL_HALFPI, 0.0f), 5, 0, 0);
    CHECK_VEC3(camera_orbit_eye(t0, 5, BL_PI, 0.0f), 0, 0, -5);
    CHECK_VEC3(camera_orbit_eye(t0, 5, 3.0f * BL_HALFPI, 0.0f), -5, 0, 0);

    // halfway between two sides: 5 * cos(45) = 5 * sin(45)
    CHECK_VEC3(camera_orbit_eye(t0, 5, BL_PI / 4.0f, 0.0f), 3.5355339f, 0, 3.5355339f);

    // lifted and sunk by 30 degrees: height 5 * sin(30) = 2.5, and the ground distance is 5 * cos(30)
    CHECK_VEC3(camera_orbit_eye(t0, 5, 0.0f, BL_PI / 6.0f), 0, 2.5f, 4.330127f);
    CHECK_VEC3(camera_orbit_eye(t0, 5, 0.0f, -BL_PI / 6.0f), 0, -2.5f, 4.330127f);

    // the target is the center of the sphere
    CHECK_VEC3(camera_orbit_eye(vec3(1, 2, 3), 5, 0.0f, 0.0f), 1, 2, 8);

    // radius 0 puts the eye on the target
    CHECK_VEC3(camera_orbit_eye(vec3(1, 2, 3), 0, 1.2f, 0.4f), 1, 2, 3);

    // the eye your demo starts from, (-2, -2, 5), recovered from its own angles
    Vec3 e = vec3(-2, -2, 5);
    float r = vec3_len(e);
    CHECK_VEC3(camera_orbit_eye(t0, r, atan2f(e.x, e.z), asinf(e.y / r)), -2, -2, 5);

    // whatever the angles, the eye stays exactly one radius from the target
    float yaws[4] = { 0.0f, 1.0f, 2.5f, -3.0f };
    float pitches[3] = { -1.0f, 0.3f, 1.2f };
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            CHECK_NEAR(vec3_len(camera_orbit_eye(t0, 5, yaws[i], pitches[j])), 5.0f);
        }
    }

    // pitch is clamped just short of straight up and straight down
    Vec3 up_eye = camera_orbit_eye(t0, 5, 0.7f, BL_HALFPI);
    CHECK(up_eye.y > 4.95f && up_eye.y < 5.0f);
    CHECK_NEAR(vec3_len(up_eye), 5.0f);
    Vec3 dn_eye = camera_orbit_eye(t0, 5, 0.7f, -BL_HALFPI);
    CHECK(dn_eye.y < -4.95f && dn_eye.y > -5.0f);
    CHECK_NEAR(vec3_len(dn_eye), 5.0f);

    // a pitch past the limit gives the same eye as the limit itself
    Vec3 far_eye = camera_orbit_eye(t0, 5, 0.7f, 10.0f);
    Vec3 lim_eye = camera_orbit_eye(t0, 5, 0.7f, CAMERA_MAX_PITCH);
    CHECK_VEC3(far_eye, lim_eye.x, lim_eye.y, lim_eye.z);

    // the view from the clamped eye is still a valid rotation: its first row, the camera's right vector, is unit length
    BlCamera c = { up_eye, t0, vec3(0, 1, 0), BL_HALFPI, 1.0f, 10.0f };
    Mat4 v = camera_view(c);
    CHECK_NEAR(v.m[0] * v.m[0] + v.m[1] * v.m[1] + v.m[2] * v.m[2], 1.0f);
}

static BlCameraInput input(float yaw, float pitch, float zoom)
{
    return (BlCameraInput){ .yaw = yaw, .pitch = pitch, .zoom = zoom };
}

static void check_camera_rig(void)
{
    BlCameraInput none = { 0 };
    BlCamera cam = { vec3(0,0,5), vec3(0,0,0), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    BlCameraRig rig;

    // a rig built from a camera
    rig = camera_rig_orbit_from(cam);
    CHECK(rig.mode == BL_CAMERA_ORBIT);
    CHECK_VEC3(rig.target, 0, 0, 0);
    CHECK_VEC3(rig.eye, 0, 0, 5);
    CHECK_NEAR(rig.radius, 5.0f);
    CHECK_NEAR(rig.yaw, 0.0f);
    CHECK_NEAR(rig.pitch, 0.0f);

    // the demo's eye: the radius is the straight distance, and zero input gives the eye back
    BlCamera demo = { vec3(-2,-2,5), vec3(0,0,0), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(demo);
    CHECK_NEAR(rig.radius, sqrtf(33.0f));
    camera_rig_apply(&rig, none, &demo);
    CHECK_VEC3(demo.eye, -2, -2, 5);
    CHECK_VEC3(demo.target, 0, 0, 0);

    // the rig controls placement only: the up vector and the lens are untouched
    BlCamera c = { vec3(3,4,12), vec3(0,0,0), vec3(0,1,0), 1.0f, 0.3f, 99.0f };
    rig = camera_rig_orbit_from(c);
    CHECK_NEAR(rig.radius, 13.0f);
    camera_rig_apply(&rig, none, &c);
    CHECK_VEC3(c.eye, 3, 4, 12);
    CHECK_VEC3(c.up, 0, 1, 0);
    CHECK_NEAR(c.fov_y, 1.0f);
    CHECK_NEAR(c.near, 0.3f);
    CHECK_NEAR(c.far, 99.0f);

    // turning: a quarter turn swings the eye from +z to +x, and the next one to -z
    rig = camera_rig_orbit_from(cam);
    camera_rig_apply(&rig, input(BL_HALFPI, 0, 0), &cam);
    CHECK_VEC3(cam.eye, 5, 0, 0);
    CHECK_NEAR(rig.yaw, BL_HALFPI);
    CHECK_VEC3(rig.eye, cam.eye.x, cam.eye.y, cam.eye.z);
    camera_rig_apply(&rig, input(BL_HALFPI, 0, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, -5);

    // pitch: 30 degrees up, then the stored value stops at the limit and comes back at once
    cam.eye = vec3(0,0,5);
    rig = camera_rig_orbit_from(cam);
    camera_rig_apply(&rig, input(0, BL_PI / 6.0f, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 2.5f, 4.330127f);
    camera_rig_apply(&rig, input(0, 10.0f, 0), &cam);
    CHECK_NEAR(rig.pitch, CAMERA_MAX_PITCH);
    camera_rig_apply(&rig, input(0, -0.1f, 0), &cam);
    CHECK_NEAR(rig.pitch, CAMERA_MAX_PITCH - 0.1f);
    camera_rig_apply(&rig, input(0, -10.0f, 0), &cam);
    CHECK_NEAR(rig.pitch, -CAMERA_MAX_PITCH);

    // zoom: closer, then stopped at the minimum radius, and it responds again straight away
    cam.eye = vec3(0,0,5);
    rig = camera_rig_orbit_from(cam);
    camera_rig_apply(&rig, input(0, 0, -2.0f), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 3);
    CHECK_NEAR(rig.radius, 3.0f);
    camera_rig_apply(&rig, input(0, 0, -100.0f), &cam);
    CHECK_NEAR(rig.radius, CAMERA_MIN_RADIUS);
    CHECK_VEC3(cam.eye, 0, 0, 0.5f);
    camera_rig_apply(&rig, input(0, 0, 1.0f), &cam);
    CHECK_NEAR(rig.radius, 1.5f);

    // the target is the center, and it is written to the camera
    BlCamera off = { vec3(1,2,8), vec3(1,2,3), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(off);
    camera_rig_apply(&rig, input(BL_HALFPI, 0, 0), &off);
    CHECK_VEC3(off.eye, 6, 2, 3);
    CHECK_VEC3(off.target, 1, 2, 3);

    // ten small turns make one big turn
    cam.eye = vec3(0,0,5);
    BlCamera cam2 = cam;
    BlCameraRig rig1 = camera_rig_orbit_from(cam);
    BlCameraRig rig2 = camera_rig_orbit_from(cam2);
    for (int i = 0; i < 10; i++) camera_rig_apply(&rig1, input(0.1f, 0, 0), &cam);
    camera_rig_apply(&rig2, input(1.0f, 0, 0), &cam2);
    CHECK_VEC3(cam.eye, cam2.eye.x, cam2.eye.y, cam2.eye.z);
}

static void check_camera_basis(void)
{
    BlCamera c;
    Vec3 up = vec3(0, 1, 0);

    // the default: looking down -z, forward is -z and right is +x
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_forward(c), 0, 0, -1);
    CHECK_VEC3(camera_right(c), 1, 0, 0);

    // turned a quarter at a time: the right vector turns with it
    c = (BlCamera){ vec3(0,0,0), vec3(1,0,0), up, BL_HALFPI, 1.0f, 10.0f };      // looking down +x
    CHECK_VEC3(camera_forward(c), 1, 0, 0);
    CHECK_VEC3(camera_right(c), 0, 0, 1);

    c = (BlCamera){ vec3(0,0,0), vec3(-1,0,0), up, BL_HALFPI, 1.0f, 10.0f };     // looking down -x
    CHECK_VEC3(camera_forward(c), -1, 0, 0);
    CHECK_VEC3(camera_right(c), 0, 0, -1);

    c = (BlCamera){ vec3(0,0,0), vec3(0,0,1), up, BL_HALFPI, 1.0f, 10.0f };      // looking down +z
    CHECK_VEC3(camera_forward(c), 0, 0, 1);
    CHECK_VEC3(camera_right(c), -1, 0, 0);

    // a tilted view: offset (3,4,0) has length 5, so the forward is (0.6, 0.8, 0), and right stays level
    c = (BlCamera){ vec3(1,2,3), vec3(4,6,3), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_forward(c), 0.6f, 0.8f, 0);
    CHECK_VEC3(camera_right(c), 0, 0, 1);

    // an arbitrary camera: both are unit length, perpendicular, and right is level when up is +y
    c = (BlCamera){ vec3(1,2,3), vec3(-2,5,1), up, BL_HALFPI, 1.0f, 10.0f };
    Vec3 f = camera_forward(c);
    Vec3 r = camera_right(c);
    CHECK_NEAR(vec3_len(f), 1.0f);
    CHECK_NEAR(vec3_len(r), 1.0f);
    CHECK_NEAR(vec3_dot(f, r), 0.0f);
    CHECK_NEAR(r.y, 0.0f);

    // they are the rows of the view matrix: row 0 is right, row 2 is minus forward
    Mat4 v = camera_view(c);
    CHECK_VEC3(r, v.m[0], v.m[1], v.m[2]);
    CHECK_VEC3(vec3_scale(f, -1.0f), v.m[8], v.m[9], v.m[10]);

    // no direction to look in: eye on the target
    c = (BlCamera){ vec3(2,2,2), vec3(2,2,2), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_forward(c), 0, 0, 0);
    CHECK_VEC3(camera_right(c), 0, 0, 0);

    // looking along the up vector: forward is fine, there is no sideways
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(0,0,1), BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_forward(c), 0, 0, -1);
    CHECK_VEC3(camera_right(c), 0, 0, 0);

    // a rolled camera (up is +x) looking down -z: right is -y
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(1,0,0), BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_forward(c), 0, 0, -1);
    CHECK_VEC3(camera_right(c), 0, -1, 0);
}

static void check_camera_true_up(void)
{
    BlCamera c;
    Vec3 up = vec3(0, 1, 0);

    // level views: the true up is the world up, whichever way the camera faces
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 1, 0);
    c = (BlCamera){ vec3(0,0,0), vec3(1,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 1, 0);
    c = (BlCamera){ vec3(0,0,0), vec3(-1,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 1, 0);
    c = (BlCamera){ vec3(0,0,0), vec3(0,0,1), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 1, 0);

    // a tilted view: forward (0.6, 0.8, 0), so the top of the screen leans back to (-0.8, 0.6, 0)
    c = (BlCamera){ vec3(1,2,3), vec3(4,6,3), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), -0.8f, 0.6f, 0);

    // an arbitrary camera: unit length, perpendicular to forward and right, and pointing upward
    c = (BlCamera){ vec3(1,2,3), vec3(-2,5,1), up, BL_HALFPI, 1.0f, 10.0f };
    Vec3 f = camera_forward(c);
    Vec3 r = camera_right(c);
    Vec3 u = camera_true_up(c);
    CHECK_NEAR(vec3_len(u), 1.0f);
    CHECK_NEAR(vec3_dot(u, f), 0.0f);
    CHECK_NEAR(vec3_dot(u, r), 0.0f);
    CHECK(u.y > 0.0f);

    // it is the second row of the view matrix
    Mat4 v = camera_view(c);
    CHECK_VEC3(u, v.m[4], v.m[5], v.m[6]);

    // the three axes are right-handed: right x up points backward, opposite to forward
    CHECK_VEC3(vec3_cross(r, u), -f.x, -f.y, -f.z);

    // no direction to look in: eye on the target
    c = (BlCamera){ vec3(2,2,2), vec3(2,2,2), up, BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 0, 0);

    // looking along the up vector: no sideways, so no true up either
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(0,0,1), BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 0, 0, 0);

    // a rolled camera (up hint +x) looking down -z: the top of the screen is +x
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(1,0,0), BL_HALFPI, 1.0f, 10.0f };
    CHECK_VEC3(camera_true_up(c), 1, 0, 0);
}

static BlCameraInput pan_in(float x, float y)
{
    return (BlCameraInput){ .pan_x = x, .pan_y = y };
}

// a camera 5 back from the origin, looking down -z, and a rig that reproduces it
static BlCameraRig fresh_rig(BlCamera *cam)
{
    *cam = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    return camera_rig_orbit_from(*cam);
}

static void check_camera_pan(void)
{
    BlCamera cam;
    BlCameraRig rig;

    // sideways on the screen is +x here: target and eye slide together, and nothing else changes
    rig = fresh_rig(&cam);
    camera_rig_apply(&rig, pan_in(2, 0), &cam);
    CHECK_VEC3(cam.eye, 2, 0, 5);
    CHECK_VEC3(cam.target, 2, 0, 0);
    CHECK_VEC3(rig.target, 2, 0, 0);
    CHECK_NEAR(rig.radius, 5.0f);
    CHECK_NEAR(rig.yaw, 0.0f);
    CHECK_NEAR(rig.pitch, 0.0f);

    // up on the screen is +y
    rig = fresh_rig(&cam);
    camera_rig_apply(&rig, pan_in(0, 3), &cam);
    CHECK_VEC3(cam.eye, 0, 3, 5);
    CHECK_VEC3(cam.target, 0, 3, 0);

    // both at once
    rig = fresh_rig(&cam);
    camera_rig_apply(&rig, pan_in(2, 3), &cam);
    CHECK_VEC3(cam.eye, 2, 3, 5);
    CHECK_VEC3(cam.target, 2, 3, 0);

    // the pan follows the view: after a quarter turn the camera looks down -x, and screen-right is -z
    rig = fresh_rig(&cam);
    BlCameraInput turn_pan = { .yaw = BL_HALFPI, .pan_x = 2 };
    camera_rig_apply(&rig, turn_pan, &cam);
    CHECK_VEC3(cam.eye, 5, 0, -2);
    CHECK_VEC3(cam.target, 0, 0, -2);

    // tilted 30 degrees: screen-up leans to (0, 0.866, -0.5), so a pan of 2 moves (0, 1.732, -1)
    rig = fresh_rig(&cam);
    BlCameraInput tilt_pan = { .pitch = BL_PI / 6.0f, .pan_y = 2 };
    camera_rig_apply(&rig, tilt_pan, &cam);
    CHECK_VEC3(cam.target, 0, 1.7320508f, -1);
    CHECK_VEC3(cam.eye, 0, 4.2320508f, 3.330127f);

    // another pan in that tilted pose: the view direction and the distance do not change
    Vec3 f = camera_forward(cam);
    camera_rig_apply(&rig, pan_in(1.5f, -0.7f), &cam);
    CHECK_VEC3(camera_forward(cam), f.x, f.y, f.z);
    CHECK_NEAR(vec3_len(vec3_sub(cam.eye, cam.target)), 5.0f);

    // two pans of (1, 0.5) are one pan of (2, 1), at any angle
    BlCamera ca;
    BlCamera cb;
    BlCameraRig ra = fresh_rig(&ca);
    BlCameraRig rb = fresh_rig(&cb);
    BlCameraInput turn = { .yaw = 0.7f, .pitch = 0.3f };
    camera_rig_apply(&ra, turn, &ca);
    camera_rig_apply(&rb, turn, &cb);
    camera_rig_apply(&ra, pan_in(1, 0.5f), &ca);
    camera_rig_apply(&ra, pan_in(1, 0.5f), &ca);
    camera_rig_apply(&rb, pan_in(2, 1.0f), &cb);
    CHECK_VEC3(ca.eye, cb.eye.x, cb.eye.y, cb.eye.z);
    CHECK_VEC3(ca.target, cb.target.x, cb.target.y, cb.target.z);

    // the target need not be the origin
    BlCamera off = { vec3(1,2,8), vec3(1,2,3), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(off);
    camera_rig_apply(&rig, pan_in(1, 0), &off);
    CHECK_VEC3(off.eye, 2, 2, 8);
    CHECK_VEC3(off.target, 2, 2, 3);
}

static void check_camera_fly_dir(void)
{
    Vec3 d;

    // the four level directions
    CHECK_VEC3(camera_fly_dir(0.0f, 0.0f), 0, 0, -1);
    CHECK_VEC3(camera_fly_dir(BL_HALFPI, 0.0f), 1, 0, 0);
    CHECK_VEC3(camera_fly_dir(BL_PI, 0.0f), 0, 0, 1);
    CHECK_VEC3(camera_fly_dir(-BL_HALFPI, 0.0f), -1, 0, 0);

    // pitched up 30 degrees: sin = 0.5 and cos = 0.866
    CHECK_VEC3(camera_fly_dir(0.0f, BL_PI / 6.0f), 0, 0.5f, -0.8660254f);
    CHECK_VEC3(camera_fly_dir(BL_HALFPI, BL_PI / 6.0f), 0.8660254f, 0.5f, 0);

    // straight up and down stop just short
    d = camera_fly_dir(0.7f, BL_HALFPI);
    CHECK(d.y > 0.999f && d.y < 1.0f);
    CHECK_NEAR(vec3_len(d), 1.0f);
    d = camera_fly_dir(0.7f, -BL_HALFPI);
    CHECK(d.y < -0.999f && d.y > -1.0f);

    // a pitch past the limit gives the same direction as the limit itself
    Vec3 far_d = camera_fly_dir(0.7f, 10.0f);
    Vec3 lim_d = camera_fly_dir(0.7f, CAMERA_MAX_PITCH);
    CHECK_VEC3(far_d, lim_d.x, lim_d.y, lim_d.z);

    // always unit length
    float yaws[4] = { 0.0f, 1.0f, 2.5f, -3.0f };
    float pitches[3] = { -1.0f, 0.3f, 1.2f };
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            CHECK_NEAR(vec3_len(camera_fly_dir(yaws[i], pitches[j])), 1.0f);
        }
    }

    // yaw 0, pitch 0 is the default view: a camera at the origin looking along it has an identity view matrix
    BlCamera c = { vec3(0,0,0), camera_fly_dir(0.0f, 0.0f), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    CHECK_MAT4(camera_view(c), 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1);

    // the orbit camera's angles, negated, are the fly camera's: looking at the target from an orbit eye
    Vec3 e = camera_orbit_eye(vec3(0,0,0), 5.0f, 0.7f, 0.3f);
    CHECK_VEC3(camera_fly_dir(-0.7f, -0.3f), -e.x / 5.0f, -e.y / 5.0f, -e.z / 5.0f);
}

static void check_camera_rig_fly_from(void)
{
    Vec3 up = vec3(0, 1, 0);
    BlCamera c;
    BlCameraRig r;

    // looking down -z from 5 back
    c = (BlCamera){ vec3(0,0,5), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK(r.mode == BL_CAMERA_FLY);
    CHECK_VEC3(r.eye, 0, 0, 5);
    CHECK_VEC3(r.target, 0, 0, 0);
    CHECK_NEAR(r.radius, 5.0f);
    CHECK_NEAR(r.yaw, 0.0f);
    CHECK_NEAR(r.pitch, 0.0f);

    // the other level directions
    c = (BlCamera){ vec3(0,0,0), vec3(1,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.yaw, BL_HALFPI);
    CHECK_NEAR(r.pitch, 0.0f);

    c = (BlCamera){ vec3(0,0,0), vec3(-1,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.yaw, -BL_HALFPI);
    CHECK_NEAR(r.pitch, 0.0f);

    c = (BlCamera){ vec3(0,0,0), vec3(0,0,1), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.yaw, BL_PI);
    CHECK_NEAR(r.pitch, 0.0f);

    // tilted: offset (3,4,0) has length 5, so pitch = asin(0.8) and the yaw is a quarter turn
    c = (BlCamera){ vec3(1,2,3), vec3(4,6,3), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_VEC3(r.eye, 1, 2, 3);
    CHECK_VEC3(r.target, 4, 6, 3);
    CHECK_NEAR(r.radius, 5.0f);
    CHECK_NEAR(r.yaw, BL_HALFPI);
    CHECK_NEAR(r.pitch, 0.9272952f);

    // the two functions are inverses: the rig's angles give back the camera's look direction
    BlCamera cams[3] = {
        { vec3(0,0,5),       vec3(0,0,0),   up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(1,2,3),       vec3(-2,5,1),  up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(-4,0.5f,2),   vec3(3,-1,-6), up, BL_HALFPI, 1.0f, 10.0f }
    };
    for (int i = 0; i < 3; i++) {
        r = camera_rig_fly_from(cams[i]);
        Vec3 d = camera_fly_dir(r.yaw, r.pitch);
        Vec3 f = camera_forward(cams[i]);
        CHECK_VEC3(d, f.x, f.y, f.z);
    }

    // straight up and straight down: the pitch stops at the limit, and the yaw is some finite angle
    c = (BlCamera){ vec3(0,0,0), vec3(0,3,0), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.pitch, CAMERA_MAX_PITCH);
    CHECK(isfinite(r.yaw));
    c.target = vec3(0,-3,0);
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.pitch, -CAMERA_MAX_PITCH);

    // no direction to look in: eye on the target
    c = (BlCamera){ vec3(2,2,2), vec3(2,2,2), up, BL_HALFPI, 1.0f, 10.0f };
    r = camera_rig_fly_from(c);
    CHECK_NEAR(r.yaw, 0.0f);
    CHECK_NEAR(r.pitch, 0.0f);
    CHECK_NEAR(r.radius, CAMERA_MIN_RADIUS);
}

static BlCameraInput fly_in(float yaw, float pitch, float forward, float right)
{
    return (BlCameraInput){ .yaw = yaw, .pitch = pitch, .forward = forward, .right = right };
}

static BlCameraRig fresh_fly(BlCamera *cam)
{
    *cam = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(0,1,0), BL_HALFPI, 1.0f, 10.0f };
    return camera_rig_fly_from(*cam);
}

static void check_camera_fly(void)
{
    BlCamera cam;
    BlCameraRig rig;

    // no input: nothing moves
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 0, 0, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 5);
    CHECK_VEC3(cam.target, 0, 0, 0);

    // forward moves the eye along -z, and the target moves with it
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 0, 2, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 3);
    CHECK_VEC3(cam.target, 0, 0, -2);

    // backward is a negative forward
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 0, -1, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 6);
    CHECK_VEC3(cam.target, 0, 0, 1);

    // strafing right is +x here, and the angles and the distance stay the same
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 0, 0, 2), &cam);
    CHECK_VEC3(cam.eye, 2, 0, 5);
    CHECK_VEC3(cam.target, 2, 0, 0);
    CHECK_NEAR(rig.radius, 5.0f);
    CHECK_NEAR(rig.yaw, 0.0f);
    CHECK_NEAR(rig.pitch, 0.0f);

    // forward and strafe together
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 0, 2, 1), &cam);
    CHECK_VEC3(cam.eye, 1, 0, 3);
    CHECK_VEC3(cam.target, 1, 0, -2);

    // turning alone: the eye stays, and the target swings to 5 ahead along +x
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(BL_HALFPI, 0, 0, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 5);
    CHECK_VEC3(cam.target, 5, 0, 5);
    CHECK_NEAR(rig.yaw, BL_HALFPI);

    // turn and move in one frame: the move uses the new direction
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(BL_HALFPI, 0, 2, 0), &cam);
    CHECK_VEC3(cam.eye, 2, 0, 5);
    CHECK_VEC3(cam.target, 7, 0, 5);

    // turn and strafe in one frame: after the turn the camera faces +x, so its right is +z.
    // a strafe direction taken from the old view would give (2, 0, 5) instead
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(BL_HALFPI, 0, 0, 2), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 7);
    CHECK_VEC3(cam.target, 5, 0, 7);

    // pitched up 30 degrees: forward climbs along (0, 0.5, -0.866)
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, BL_PI / 6.0f, 2, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 1.0f, 3.2679492f);
    CHECK_VEC3(cam.target, 0, 3.5f, -1.0621778f);

    // pitched up, strafing stays level: the right vector has no vertical part
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, BL_PI / 6.0f, 0, 2), &cam);
    CHECK_VEC3(cam.eye, 2, 0, 5);
    CHECK_VEC3(cam.target, 2, 2.5f, 0.669873f);

    // the stored pitch is clamped, and one step back moves it off the limit at once
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0, 10.0f, 0, 0), &cam);
    CHECK_NEAR(rig.pitch, CAMERA_MAX_PITCH);
    camera_rig_apply(&rig, fly_in(0, -0.1f, 0, 0), &cam);
    CHECK_NEAR(rig.pitch, CAMERA_MAX_PITCH - 0.1f);
    camera_rig_apply(&rig, fly_in(0, -10.0f, 0, 0), &cam);
    CHECK_NEAR(rig.pitch, -CAMERA_MAX_PITCH);

    // the camera looks along the rig's direction, and the target stays one radius ahead
    rig = fresh_fly(&cam);
    camera_rig_apply(&rig, fly_in(0.7f, 0.3f, 1.0f, 0.5f), &cam);
    Vec3 d = camera_fly_dir(rig.yaw, rig.pitch);
    Vec3 f = camera_forward(cam);
    CHECK_VEC3(f, d.x, d.y, d.z);
    CHECK_NEAR(vec3_len(vec3_sub(cam.eye, cam.target)), 5.0f);

    // the up vector and the lens are not touched
    cam = (BlCamera){ vec3(0,0,5), vec3(0,0,0), vec3(0,1,0), 1.0f, 0.3f, 99.0f };
    rig = camera_rig_fly_from(cam);
    camera_rig_apply(&rig, fly_in(0.4f, 0.2f, 1.0f, 1.0f), &cam);
    CHECK_VEC3(cam.up, 0, 1, 0);
    CHECK_NEAR(cam.fov_y, 1.0f);
    CHECK_NEAR(cam.near, 0.3f);
    CHECK_NEAR(cam.far, 99.0f);

    // ten small steps are one big step, when the camera is not turning
    rig = fresh_fly(&cam);
    for (int i = 0; i < 10; i++) camera_rig_apply(&rig, fly_in(0, 0, 0.1f, 0), &cam);
    CHECK_VEC3(cam.eye, 0, 0, 4);
    CHECK_VEC3(cam.target, 0, 0, -1);
}

static void check_camera_set_mode(void)
{
    Vec3 up = vec3(0, 1, 0);
    BlCameraInput none = { 0 };
    BlCamera cam;
    BlCameraRig rig;

    // default view: the angles are zero either way, and the target stays 5 ahead
    cam = (BlCamera){ vec3(0,0,5), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(cam);
    camera_rig_set_mode(&rig, BL_CAMERA_FLY);
    CHECK(rig.mode == BL_CAMERA_FLY);
    CHECK_NEAR(rig.yaw, 0.0f);
    CHECK_NEAR(rig.pitch, 0.0f);
    CHECK_VEC3(rig.eye, 0, 0, 5);
    CHECK_VEC3(rig.target, 0, 0, 0);
    CHECK_NEAR(rig.radius, 5.0f);

    // the eye on the +x side: the orbit yaw is +90, and in fly mode the same view has yaw -90 (looking toward -x)
    cam = (BlCamera){ vec3(5,0,0), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(cam);
    camera_rig_set_mode(&rig, BL_CAMERA_FLY);
    CHECK_NEAR(rig.yaw, -BL_HALFPI);
    CHECK_NEAR(rig.pitch, 0.0f);
    CHECK_VEC3(rig.eye, 5, 0, 0);
    CHECK_VEC3(rig.target, 0, 0, 0);

    // the eye 30 degrees above the target: in fly mode the same view looks 30 degrees down
    cam = (BlCamera){ camera_orbit_eye(vec3(0,0,0), 5.0f, 0.0f, BL_PI / 6.0f), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(cam);
    camera_rig_set_mode(&rig, BL_CAMERA_FLY);
    CHECK_NEAR(rig.pitch, -BL_PI / 6.0f);
    CHECK_VEC3(camera_fly_dir(rig.yaw, rig.pitch), 0, -0.5f, -0.8660254f);
    CHECK_VEC3(rig.target, 0, 0, 0);

    // no jump: three different cameras, switched in both directions, give the same eye and target
    BlCamera cams[3] = {
        { vec3(0,0,5),     vec3(0,0,0),   up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(1,2,3),     vec3(-2,5,1),  up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(-4,0.5f,2), vec3(3,-1,-6), up, BL_HALFPI, 1.0f, 10.0f }
    };
    for (int i = 0; i < 3; i++) {
        BlCamera before = cams[i];
        BlCamera after = cams[i];

        rig = camera_rig_orbit_from(cams[i]);
        camera_rig_apply(&rig, none, &before);
        camera_rig_set_mode(&rig, BL_CAMERA_FLY);
        camera_rig_apply(&rig, none, &after);
        CHECK_VEC3(after.eye, before.eye.x, before.eye.y, before.eye.z);
        CHECK_VEC3(after.target, before.target.x, before.target.y, before.target.z);

        before = cams[i];
        after = cams[i];
        rig = camera_rig_fly_from(cams[i]);
        camera_rig_apply(&rig, none, &before);
        camera_rig_set_mode(&rig, BL_CAMERA_ORBIT);
        camera_rig_apply(&rig, none, &after);
        CHECK_VEC3(after.eye, before.eye.x, before.eye.y, before.eye.z);
        CHECK_VEC3(after.target, before.target.x, before.target.y, before.target.z);
    }

    // switching there and back restores every field
    rig = camera_rig_orbit_from(cams[1]);
    BlCameraRig start = rig;
    camera_rig_set_mode(&rig, BL_CAMERA_FLY);
    camera_rig_set_mode(&rig, BL_CAMERA_ORBIT);
    CHECK(rig.mode == BL_CAMERA_ORBIT);
    CHECK_NEAR(rig.yaw, start.yaw);
    CHECK_NEAR(rig.pitch, start.pitch);
    CHECK_NEAR(rig.radius, start.radius);
    CHECK_VEC3(rig.eye, start.eye.x, start.eye.y, start.eye.z);
    CHECK_VEC3(rig.target, start.target.x, start.target.y, start.target.z);

    // switching to the mode you are already in does nothing
    cam = (BlCamera){ vec3(5,0,0), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_orbit_from(cam);
    camera_rig_set_mode(&rig, BL_CAMERA_ORBIT);
    CHECK(rig.mode == BL_CAMERA_ORBIT);
    CHECK_NEAR(rig.yaw, BL_HALFPI);

    // fly somewhere, then orbit: the orbit is around the spot you flew to
    rig = camera_rig_orbit_from(cam);
    camera_rig_set_mode(&rig, BL_CAMERA_FLY);
    camera_rig_apply(&rig, fly_in(0, 0, 2, 0), &cam);
    CHECK_VEC3(cam.eye, 3, 0, 0);
    CHECK_VEC3(cam.target, -2, 0, 0);
    camera_rig_set_mode(&rig, BL_CAMERA_ORBIT);
    camera_rig_apply(&rig, none, &cam);
    CHECK_VEC3(cam.eye, 3, 0, 0);
    CHECK_VEC3(cam.target, -2, 0, 0);

    // the pitch limit carries over: a fly pitch at the limit is the opposite limit in orbit mode
    cam = (BlCamera){ vec3(0,0,5), vec3(0,0,0), up, BL_HALFPI, 1.0f, 10.0f };
    rig = camera_rig_fly_from(cam);
    camera_rig_apply(&rig, fly_in(0, 10.0f, 0, 0), &cam);
    camera_rig_set_mode(&rig, BL_CAMERA_ORBIT);
    CHECK_NEAR(rig.pitch, -CAMERA_MAX_PITCH);
}

static void check_camera_turn_signs(void)
{
    Vec3 up = vec3(0, 1, 0);
    BlCameraInput orbit_turn = { .yaw = -0.3f, .pitch = -0.2f };
    BlCameraInput fly_turn   = { .yaw =  0.3f, .pitch =  0.2f };

    BlCamera cams[3] = {
        { vec3(0,0,5),     vec3(0,0,0),   up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(1,2,3),     vec3(-2,5,1),  up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(-4,0.5f,2), vec3(3,-1,-6), up, BL_HALFPI, 1.0f, 10.0f }
    };

    for (int i = 0; i < 3; i++) {
        BlCamera co = cams[i];
        BlCamera cf = cams[i];
        BlCameraRig ro = camera_rig_orbit_from(co);
        BlCameraRig rf = camera_rig_fly_from(cf);

        camera_rig_apply(&ro, orbit_turn, &co);
        camera_rig_apply(&rf, fly_turn, &cf);

        Vec3 fo = camera_forward(co);
        Vec3 ff = camera_forward(cf);
        CHECK_VEC3(fo, ff.x, ff.y, ff.z);
    }
}

static void check_camera_input_look(void)
{
    BlCameraInput in;

    // fly mode: right and up are the yaw and pitch as they are
    in = (BlCameraInput){ 0 };
    camera_input_look(&in, BL_CAMERA_FLY, 0.3f, 0.2f);
    CHECK_NEAR(in.yaw, 0.3f);
    CHECK_NEAR(in.pitch, 0.2f);

    // orbit mode: both are negated
    in = (BlCameraInput){ 0 };
    camera_input_look(&in, BL_CAMERA_ORBIT, 0.3f, 0.2f);
    CHECK_NEAR(in.yaw, -0.3f);
    CHECK_NEAR(in.pitch, -0.2f);

    // left and down are negative requests
    in = (BlCameraInput){ 0 };
    camera_input_look(&in, BL_CAMERA_FLY, -0.5f, -0.1f);
    CHECK_NEAR(in.yaw, -0.5f);
    CHECK_NEAR(in.pitch, -0.1f);
    in = (BlCameraInput){ 0 };
    camera_input_look(&in, BL_CAMERA_ORBIT, -0.5f, -0.1f);
    CHECK_NEAR(in.yaw, 0.5f);
    CHECK_NEAR(in.pitch, 0.1f);

    // requests stack: two calls add
    in = (BlCameraInput){ 0 };
    camera_input_look(&in, BL_CAMERA_FLY, 0.1f, 0.0f);
    camera_input_look(&in, BL_CAMERA_FLY, 0.2f, 0.05f);
    CHECK_NEAR(in.yaw, 0.3f);
    CHECK_NEAR(in.pitch, 0.05f);

    // and they stack onto what is already there, such as the auto-orbit
    in = (BlCameraInput){ .yaw = 0.25f };
    camera_input_look(&in, BL_CAMERA_ORBIT, 0.1f, 0.0f);
    CHECK_NEAR(in.yaw, 0.15f);

    // nothing but yaw and pitch is touched
    in = (BlCameraInput){ .forward = 1, .right = 2, .zoom = 3, .pan_x = 4, .pan_y = 5 };
    camera_input_look(&in, BL_CAMERA_FLY, 0.1f, 0.1f);
    CHECK_NEAR(in.forward, 1.0f);
    CHECK_NEAR(in.right, 2.0f);
    CHECK_NEAR(in.zoom, 3.0f);
    CHECK_NEAR(in.pan_x, 4.0f);
    CHECK_NEAR(in.pan_y, 5.0f);

    // a zero request changes nothing, in either mode
    in = (BlCameraInput){ .yaw = 0.4f, .pitch = 0.5f };
    camera_input_look(&in, BL_CAMERA_FLY, 0.0f, 0.0f);
    CHECK_NEAR(in.yaw, 0.4f);
    CHECK_NEAR(in.pitch, 0.5f);
    camera_input_look(&in, BL_CAMERA_ORBIT, 0.0f, 0.0f);
    CHECK_NEAR(in.yaw, 0.4f);
    CHECK_NEAR(in.pitch, 0.5f);

    // the same request turns the view the same way in both modes, through the rig
    Vec3 up = vec3(0, 1, 0);
    BlCamera cams[3] = {
        { vec3(0,0,5),     vec3(0,0,0),   up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(1,2,3),     vec3(-2,5,1),  up, BL_HALFPI, 1.0f, 10.0f },
        { vec3(-4,0.5f,2), vec3(3,-1,-6), up, BL_HALFPI, 1.0f, 10.0f }
    };
    for (int i = 0; i < 3; i++) {
        BlCamera co = cams[i];
        BlCamera cf = cams[i];
        BlCameraRig ro = camera_rig_orbit_from(co);
        BlCameraRig rf = camera_rig_fly_from(cf);
        BlCameraInput io = { 0 };
        BlCameraInput iff = { 0 };

        camera_input_look(&io, BL_CAMERA_ORBIT, 0.3f, 0.2f);
        camera_input_look(&iff, BL_CAMERA_FLY, 0.3f, 0.2f);
        camera_rig_apply(&ro, io, &co);
        camera_rig_apply(&rf, iff, &cf);

        Vec3 fo = camera_forward(co);
        Vec3 ff = camera_forward(cf);
        CHECK_VEC3(fo, ff.x, ff.y, ff.z);
    }
}
