#include <stdio.h>
#include <math.h>

#include "raylib.h"
#include "bl_raster.h"
#include "bl_math.h"
#include "bl_geom.h"
#include "bl_render.h"


#define SCR_W 640
#define SCR_H 480
#define BL_BG      ((ColorRgba){100, 100, 100, 255})

int window = 1;
int draw_fps = 1;

static int draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj,
const Triangle3 cube[12], const ColorRgba face_color[6]);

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
        Mat4 proj = mat4_perspective(BL_HALFPI, (float)SCR_W/(float)SCR_H, 0.1f, 10.0f);
        Mat4 view = mat4_look_at(vec3(0, 0, 3.5f), vec3(0, 0, 0), vec3(0, 1, 0));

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

        // window
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();

            // clear
            bl_clear_framebuffer(fb, color_bg);

            // drawings
            spin += dt;

            Mat4 model_a = mat4_trs(vec3(0, 0, 0), vec3(spin * 0.7f, spin, 0), vec3(1, 1, 1));
            Mat4 model_b = mat4_trs(vec3(0.8f, 0.4f, 1.5f), vec3(0, -spin, -spin), vec3(0.5f, 0.5f, 0.5f));

            int drawn = draw_cube(fb, mat4_mul(view, model_a), proj, cube, face_color);
            drawn += draw_cube(fb, mat4_mul(view, model_b), proj, cube, face_color);

            // ++++++++++++++++++++++++++++++++
            // begin draw
            UpdateTexture(tex, buf->pixels);
            BeginDrawing();
            // ClearBackground(BLACK);
            DrawTexture(tex, 0, 0, WHITE);

            // stats
            if (draw_fps) {
                DrawText(TextFormat("%2i FPS", GetFPS()), 10, 10, 13, WHITE);
                DrawText(TextFormat("Tris: %2i", drawn), 10, 30, 13, WHITE);
            };

            EndDrawing();
        }

        UnloadTexture(tex);
        CloseWindow();
    }

    bl_destroy_framebuffer(fb);
    return 0;
}

static int draw_cube(Framebuffer *fb, Mat4 modelview, Mat4 proj,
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
        drawn += bl_render_tri(fb, modelview, proj, 1.0f, t);
    }

    return drawn;
}
