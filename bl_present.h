#ifndef BLIP_PRESENT_H
#define BLIP_PRESENT_H

#include "bl_buffer.h"


void bl_present(const BufferRgba *buf);
void bl_present_cleanup(void);

#endif // BLIP_PRESENT_H

#ifdef BLIP_PRESENT_IMPLEMENTATION

#if defined(PRESENT_RAYLIB)

#include <stdbool.h>
#include "raylib.h"

static Texture2D g_tex = {0};
static bool g_initialized = false;

void bl_present(const BufferRgba *buf)
{
    if (!buf || !buf->pixels) return;

    // create internal texture2d
    if (!g_initialized || g_tex.width != buf->width || g_tex.height != buf->height) {
        if (g_initialized) {
            UnloadTexture(g_tex);
        }

        Image img = {
            .data = buf->pixels,
            .width = buf->width,
            .height = buf->height,
            .mipmaps = 1,
            .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        };

        g_tex = LoadTextureFromImage(img);
        g_initialized = true;
    }

    UpdateTexture(g_tex, buf->pixels);
    DrawTexture(g_tex, 0, 0, WHITE);
}

void bl_present_cleanup(void)
{
    if (g_initialized) {
        UnloadTexture(g_tex);
        g_tex = (Texture2D){0};
        g_initialized = false;
    }
}

#endif

#endif // BLIP_PRESENT_IMPLEMENTATION
