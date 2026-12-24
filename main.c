#include <stdio.h>
#include <math.h>

#include "raylib.h"
#include "bl_raster.h"
#include "bl_geom.h"
#include "bl_camera.h"
#include "bl_camera_rig.h"
#include "bl_render.h"


#define SCR_W 640
#define SCR_H 480
#define BL_BG      ((ColorRgba){100, 100, 100, 255})

bool window = 1;
bool draw_stats = 1;
bool draw_fps = 1;


static int draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist,
                     const Triangle3 cube[12], const ColorRgba face_color[6]);

static inline ColorRgba dim_color(ColorRgba c, float f)
{
    return (ColorRgba){
        .r = (uint8_t)(c.r * f),
        .g = (uint8_t)(c.g * f),
        .b = (uint8_t)(c.b * f),
        .a = c.a
    };
}

static void draw_line3(BufferRgba *buf, Vec3 a, Vec3 b, Mat4 view, Mat4 proj,
float near_z, ColorRgba color);

static void draw_grid(BufferRgba *buf, Mat4 view, Mat4 proj,
float near_z, float half_extent, float step,
ColorRgba g_color, ColorRgba x_color, ColorRgba z_color);


static BlCamera cam;

int main(void)
{
    // // scracth

    // framebuffer
    Framebuffer *fb = bl_create_framebuffer(SCR_W, SCR_H);
    if (!fb) return -1;

    BufferRgba *buf = fb->color;

    // window
    if (window) {
        InitWindow(SCR_W, SCR_H, "Blip");

        // img
        Image img = {
            .data = buf->pixels,
            .width = SCR_W,
            .height = SCR_H,
            .mipmaps = 1,
            .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        };

        // tex
        Texture2D tex = LoadTextureFromImage(img);

        // colors
        ColorRgba color_bg = rgb(100, 100, 100);

        // camera
        cam.eye = vec3(0, 2, 5);
        cam.target = vec3(0, 0, 0);
        cam.up = vec3(0, 1, 0);
        cam.fov_y = BL_PI / 2.5f;
        cam.near = 1.0f;
        cam.far = 50.0f;

        Mat4 view = camera_view(cam);
        Mat4 proj = camera_proj(cam, (float)SCR_W / SCR_H);

        BlCameraRig rig = camera_rig_fly_from(cam);

        bool auto_orbit = true;
        float mouse_sens = 0.0025f;

        // model
        float spin = 0.0f;

        Triangle3 cube[12];
        cube3_tris(2.0f, cube);

        ColorRgba face_color[6] = {
            BL_RED,
            BL_GREEN,
            BL_BLUE,
            rgb(255, 255, 0),
            rgb(0, 255, 255),
            rgb(255, 0, 255)
        };

        ColorRgba face_color1[6];
        for (int i = 0; i < 6; i++) {
            face_color1[i] = dim_color(face_color[i], 0.8f);
        }

        // window
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();

            // key
            if (IsKeyPressed(KEY_F10)) draw_fps = !draw_fps;
            if (IsKeyPressed(KEY_F11)) draw_stats = !draw_stats;


            // camera
            // rig.mode
            if (IsKeyPressed(KEY_TAB)) {
                camera_rig_set_mode(&rig, rig.mode == BL_CAMERA_ORBIT ? BL_CAMERA_FLY : BL_CAMERA_ORBIT);
            }
            if (IsKeyPressed(KEY_SPACE)) auto_orbit = !auto_orbit;

            BlCameraInput in = {0};

            // arrow keys: a held key is a turn rate, so it is scaled by dt
            float turn = 1.5f * dt;
            if (IsKeyDown(KEY_RIGHT)) camera_input_look(&in, rig.mode, turn, 0.0f);
            if (IsKeyDown(KEY_LEFT))  camera_input_look(&in, rig.mode, -turn, 0.0f);
            if (IsKeyDown(KEY_UP))    camera_input_look(&in, rig.mode, 0.0f, turn);
            if (IsKeyDown(KEY_DOWN))  camera_input_look(&in, rig.mode, 0.0f, -turn);

            // mouse look: right button and drag. the delta is a distance, so it is not
            // scaled by dt. mouse up is a negative y delta, and up should be a
            // positive look request
            bool dragging = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
            if (dragging) {
                Vector2 d = GetMouseDelta();
                // float grab = (rig.mode == BL_CAMERA_ORBIT) ? -1.0f : 1.0f;
                camera_input_look(&in, rig.mode, d.x * mouse_sens, -d.y * mouse_sens);
            }

            // the slow automatic orbit: an orbit-angle change, not a "turn the view"
            // request
            if (auto_orbit && rig.mode == BL_CAMERA_ORBIT && !dragging) in.yaw += dt * 0.5f;

            // moving: the same keys do different things in each mode
            float step = (rig.mode == BL_CAMERA_FLY ? 4.0f : rig.radius * 0.5f) * dt;
            float dx = (IsKeyDown(KEY_D) ? 1.0f : 0.0f) - (IsKeyDown(KEY_A) ? 1.0f : 0.0f);
            float dy = (IsKeyDown(KEY_W) ? 1.0f : 0.0f) - (IsKeyDown(KEY_S) ? 1.0f : 0.0f);
            if (rig.mode == BL_CAMERA_FLY) {
                in.right = dx * step;
                in.forward = dy * step;
            } else {
                in.pan_x = dx * step;
                in.pan_y = dy * step;
            }

            camera_rig_apply(&rig, in, &cam);
            view = camera_view(cam);

            // clear
            bl_clear_framebuffer(fb, color_bg);

            draw_grid(buf, view, proj, cam.near,
            10.0f, 1.0f,
            rgb(130, 130, 130), rgb(220, 80, 80), rgb(80, 120, 220));

            // drawings
            spin += dt;


            Mat4 model_a = mat4_trs(vec3(0, 0, 0), vec3(spin * 0.7f, spin, 0), vec3(1, 1, 1));
            Mat4 model_b = mat4_trs(vec3(0.8f, 0.4f, 1.5f), vec3(0, -spin, -spin), vec3(0.5f, 0.5f, 0.5f));


            int drawn = draw_cube(fb, mat4_mul(view, model_a), proj, cam.near, cube, face_color);
            drawn += draw_cube(fb, mat4_mul(view, model_b), proj, cam.near, cube, face_color1);

            // ++++++++++++++++++++++++++++++++
            // begin draw
            UpdateTexture(tex, buf->pixels);
            BeginDrawing();
            // ClearBackground(BLACK);
            DrawTexture(tex, 0, 0, WHITE);

            // stats
            if (draw_stats) {
                if (draw_fps) DrawText(TextFormat("%2i FPS", GetFPS()), 10, 10, 13, WHITE);

                DrawText(TextFormat("Tris: %2i", drawn), 10, 30, 13, WHITE);

                DrawText(TextFormat("Eye: (%.2f, %.2f, %.2f)",
                cam.eye.x, cam.eye.y, cam.eye.z), 10, 50, 13, WHITE);

                DrawText(TextFormat("Mode: %s",
                rig.mode == BL_CAMERA_FLY ?
                "Fly" : (auto_orbit ? "Orbit (auto)" : "Orbit")), 10, 70, 13, WHITE);
            };

            EndDrawing();
        }

        UnloadTexture(tex);
        CloseWindow();
    }

    bl_destroy_framebuffer(fb);
    return 0;
}

static int draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj, float near_dist,
                     const Triangle3 cube[12], const ColorRgba face_color[6])
{

    int drawn = 0;
    for (int i = 0; i < 12; i++) {
        ColorRgba c = face_color[i / 2];
        Tri t = {
            vertex(cube[i].a, c),
            vertex(cube[i].b, c),
            vertex(cube[i].c, c)
        };
        drawn += bl_render_tri(fb, modelview, proj, near_dist, t);
    }

    return drawn;
}


static void draw_line3(BufferRgba *buf, Vec3 a, Vec3 b, Mat4 view, Mat4 proj,
float near_z, ColorRgba color)
{
    Vec4 va = mat4_mul_vec4(view, vec4(a.x, a.y, a.z, 1.0f));
    Vec4 vb = mat4_mul_vec4(view, vec4(b.x, b.y, b.z, 1.0f));

    float z_plane = -near_z;
    if (va.z > z_plane && vb.z > z_plane) return;

    if (va.z > z_plane) {
        float t = (z_plane - va.z) / (vb.z - va.z);
        va = vec4_lerp(va, vb, t);
    } else if (vb.z > z_plane) {
        float t = (z_plane - vb.z) / (va.z - vb.z);
        vb = vec4_lerp(vb, va, t);
    }

    Vec4 ca = mat4_mul_vec4(proj, va);
    Vec4 cb = mat4_mul_vec4(proj, vb);

    Vec2 sa = {
        ((ca.x / ca.w) * 0.5f + 0.5f) * (float)SCR_W,
        (1.0f - ((ca.y / ca.w) * 0.5f + 0.5f)) * (float)SCR_H
    };
    Vec2 sb = {
        ((cb.x / cb.w) * 0.5f + 0.5f) * (float)SCR_W,
        (1.0f - ((cb.y / cb.w) * 0.5f + 0.5f)) * (float)SCR_H
    };

    bl_rasterize_line(buf, sa.x, sa.y, sb.x, sb.y, color);
}

static void draw_grid(BufferRgba *buf, Mat4 view, Mat4 proj,
float near_z, float half_extent, float step,
ColorRgba g_color, ColorRgba x_color, ColorRgba z_color)
{
    int count = (int)(half_extent / step);
    for (int k = -count; k <= count; k++) {
        float pos = k * step;

        // along z
        ColorRgba cz = (k == 0) ? z_color : g_color;
        draw_line3(buf, vec3(pos, 0.0f, -half_extent), vec3(pos, 0.0f, half_extent),
        view, proj, near_z, cz);

        // along x
        ColorRgba cx = (k == 0) ? x_color : g_color;
        draw_line3(buf, vec3(-half_extent, 0.0f, pos), vec3(half_extent, 0.0f, pos),
        view, proj, near_z, cx);
    }
}
