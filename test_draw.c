#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "bl_test.h"
#include "bl_buffer.h"
#include "bl_render.h"
#include "bl_raster.h"

// a pixel within 1 of the expected color
#define CHECK_PIX(x, y, er, eg, eb) do { \
    ColorRgba p_ = get_pixel(buf, x, y); \
    CHECK(abs(p_.r - (er)) <= 1); \
    CHECK(abs(p_.g - (eg)) <= 1); \
    CHECK(abs(p_.b - (eb)) <= 1); \
} while (0)

#define CHECK_BG(x, y) CHECK(same(get_pixel(buf, x, y), bg))

static int same(ColorRgba a, ColorRgba b);
static int count_changed(void);
static Tri tv(Vec3 a, ColorRgba ca, Vec3 b, ColorRgba cb, Vec3 c, ColorRgba cc);
static void check_render_tri(void);
static void check_depth_test_set(void);
static void check_overlap_result(BufferDepth *zb);
static void check_interp_result(BufferDepth *zb);
static void check_gouraud_z(void);
static void check_render_depth_result(void);
static void check_render_depth(void);
static void check_framebuffer(void);

static BufferRgba *buf;
static BufferDepth *zbuf;
static Framebuffer *fb;
static ColorRgba bg;

int main(void)
{
    fb = bl_create_framebuffer(100, 100);
    if (!fb) return 1;
    buf = fb->color;
    zbuf = fb->depth;

    bg = rgb(10, 20, 30);

    check_render_tri();
    check_depth_test_set();
    check_gouraud_z();
    check_render_depth();
    check_framebuffer();

    bl_destroy_framebuffer(fb);

    printf("\n%d run, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}

static int same(ColorRgba a, ColorRgba b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

static int count_changed(void)
{
    int n = 0;
    for (int i = 0; i < buf->width * buf->height; i++) {
        if (!same(buf->pixels[i], bg)) n++;
    }
    return n;
}

static Tri tv(Vec3 a, ColorRgba ca, Vec3 b, ColorRgba cb, Vec3 c, ColorRgba cc)
{
    return (Tri){vertex(a, ca), vertex(b, cb), vertex(c, cc)};
}

static void check_render_tri(void)
{
    ColorRgba R = rgb(255, 0, 0);
    ColorRgba G = rgb(0, 255, 0);
    ColorRgba B = rgb(0, 0, 255);
    Mat4 id = mat4_identity();
    Mat4 proj = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 10.0f);
    int drawn;

    // a triangle 2 in front of the camera lands on the screen points (25,75), (75,75), (50,25)
    bl_clear_framebuffer(fb, bg);
    drawn = bl_render_tri(fb, id, proj, 1.0f, tv(vec3(-1,-1,-2), R, vec3(1,-1,-2), G, vec3(0,1,-2), B));
    CHECK(drawn == 1);

    // inside: the blend of the three corners, red at the left, green at the right, blue at the apex
    CHECK_PIX(50, 50, 64, 64, 128);
    CHECK_PIX(35, 70, 191, 38, 26);
    CHECK_PIX(65, 70, 38, 191, 26);

    // outside: untouched
    CHECK_BG(5, 5);
    CHECK_BG(95, 95);
    CHECK_BG(50, 10);
    CHECK_BG(20, 50);
    CHECK_BG(80, 70);
    CHECK_BG(50, 80);

    // about 50 * 50 / 2 pixels, minus the edge it does not own
    int changed = count_changed();
    CHECK(changed > 1150 && changed < 1300);

    // the opposite winding is a back face: culled, nothing drawn
    bl_clear_framebuffer(fb, bg);
    drawn = bl_render_tri(fb, id, proj, 1.0f, tv(vec3(-1,-1,-2), R, vec3(0,1,-2), B, vec3(1,-1,-2), G));
    CHECK(drawn == 0);
    CHECK(count_changed() == 0);

    // entirely behind the camera: nothing drawn
    bl_clear_framebuffer(fb, bg);
    drawn = bl_render_tri(fb, id, proj, 1.0f, tv(vec3(-1,-1,2), R, vec3(1,-1,2), R, vec3(0,1,2), R));
    CHECK(drawn == 0);
    CHECK(count_changed() == 0);

    // the apex is behind the camera: the near-plane cut leaves a trapezoid, drawn as 2 triangles.
    // it is (25,75), (75,75), (88,50), (13,50) on the screen
    bl_clear_framebuffer(fb, bg);
    drawn = bl_render_tri(fb, id, proj, 1.0f, tv(vec3(-1,-1,-2), R, vec3(1,-1,-2), R, vec3(0,3,2), R));
    CHECK(drawn == 2);
    CHECK_PIX(50, 60, 255, 0, 0);
    CHECK_PIX(30, 60, 255, 0, 0);
    CHECK_PIX(80, 60, 255, 0, 0);
    CHECK_PIX(50, 70, 255, 0, 0);
    CHECK_PIX(20, 52, 255, 0, 0);
    CHECK_BG(10, 60);
    CHECK_BG(90, 60);
    CHECK_BG(50, 45);
    CHECK_BG(50, 80);

    // bigger than the screen: every pixel is covered, and nothing is written outside the buffer
    bl_clear_framebuffer(fb, bg);
    drawn = bl_render_tri(fb, id, proj, 1.0f, tv(vec3(-10,-10,-2), R, vec3(10,-10,-2), R, vec3(0,10,-2), R));
    CHECK(drawn == 1);
    CHECK(count_changed() == 100 * 100);
}

static void check_depth_test_set(void)
{
    BufferDepth *zb = bl_create_depth(4, 4);
    if (!zb) return;
    bl_clear_depth(zb, 1.0f);

    // a cleared buffer holds 1.0 everywhere
    for (int i = 0; i < 16; i++) CHECK_NEAR(zb->depth[i], 1.0f);

    // a closer value than the stored one passes, and is stored
    CHECK(depth_test_set(zb, 1, 1, 0.5f) == 1);
    CHECK_NEAR(zb->depth[1 * 4 + 1], 0.5f);

    // a farther value fails, and the stored one stays
    CHECK(depth_test_set(zb, 1, 1, 0.7f) == 0);
    CHECK_NEAR(zb->depth[1 * 4 + 1], 0.5f);

    // an equal value fails: the first one drawn wins
    CHECK(depth_test_set(zb, 1, 1, 0.5f) == 0);

    // a closer one still passes after that
    CHECK(depth_test_set(zb, 1, 1, 0.25f) == 1);
    CHECK_NEAR(zb->depth[1 * 4 + 1], 0.25f);

    // other pixels are not touched
    CHECK_NEAR(zb->depth[0], 1.0f);

    // exactly at the far plane (1.0) fails against a cleared buffer, and so does beyond it
    CHECK(depth_test_set(zb, 2, 2, 1.0f) == 0);
    CHECK_NEAR(zb->depth[2 * 4 + 2], 1.0f);
    CHECK(depth_test_set(zb, 2, 2, 1.5f) == 0);

    // nearer than the near plane (a negative depth) still passes
    CHECK(depth_test_set(zb, 3, 3, -0.25f) == 1);
    CHECK_NEAR(zb->depth[3 * 4 + 3], -0.25f);

    // clearing resets everything for the next frame
    bl_clear_depth(zb, 1.0f);
    CHECK(depth_test_set(zb, 1, 1, 0.9f) == 1);
    CHECK_NEAR(zb->depth[1 * 4 + 1], 0.9f);
    CHECK_NEAR(zb->depth[3 * 4 + 3], 1.0f);

    bl_destroy_depth(zb);
}

// the overlap scene: a far red triangle (depth 0.5) and a near blue one (depth 0.2) that partly covers it
static void check_overlap_result(BufferDepth *zb)
{
    CHECK_PIX(20, 20, 255, 0, 0);     // only the far triangle
    CHECK_PIX(15, 80, 255, 0, 0);
    CHECK_PIX(60, 12, 255, 0, 0);
    CHECK_PIX(70, 38, 0, 0, 255);     // only the near triangle
    CHECK_PIX(40, 40, 0, 0, 255);     // both: the near one wins
    CHECK_BG(85, 85);
    CHECK_NEAR(zb->depth[40 * 100 + 40], 0.2f);
    CHECK_NEAR(zb->depth[20 * 100 + 20], 0.5f);
    CHECK_NEAR(zb->depth[85 * 100 + 85], 1.0f);
}

// one triangle with corner depths 0.0, 0.8 and 0.4: the weights give the depth at any pixel
static void check_interp_result(BufferDepth *zb)
{
    CHECK_NEAR(zb->depth[30 * 100 + 30], 0.3f);      // weights 0.5, 0.25, 0.25
    CHECK_NEAR(zb->depth[20 * 100 + 50], 0.45f);     // weights 0.375, 0.5, 0.125
    CHECK_PIX(30, 30, 128, 64, 64);
    CHECK_BG(80, 80);
    CHECK_NEAR(zb->depth[80 * 100 + 80], 1.0f);
}

static void check_gouraud_z(void)
{
    BufferDepth *zb = bl_create_depth(100, 100);
    if (!zb) return;

    ColorRgba R = rgb(255, 0, 0);
    ColorRgba G = rgb(0, 255, 0);
    ColorRgba B = rgb(0, 0, 255);

    Vec3 a0 = vec3(10, 10, 0.5f), a1 = vec3(90, 10, 0.5f), a2 = vec3(10, 90, 0.5f);   // far, red
    Vec3 b0 = vec3(30, 30, 0.2f), b1 = vec3(80, 30, 0.2f), b2 = vec3(30, 80, 0.2f);   // near, blue

    // far first, then near
    bl_clear_buffer(buf, bg);
    bl_clear_depth(zb, 1.0f);
    bl_rasterize_tri_gouraud_z(buf, zb, a0, R, a1, R, a2, R);
    bl_rasterize_tri_gouraud_z(buf, zb, b0, B, b1, B, b2, B);
    check_overlap_result(zb);

    // near first, then far: the same picture, which is the point of a depth buffer
    bl_clear_buffer(buf, bg);
    bl_clear_depth(zb, 1.0f);
    bl_rasterize_tri_gouraud_z(buf, zb, b0, B, b1, B, b2, B);
    bl_rasterize_tri_gouraud_z(buf, zb, a0, R, a1, R, a2, R);
    check_overlap_result(zb);

    // depth and color interpolate with the same weights
    Vec3 p0 = vec3(10, 10, 0.0f);     // red
    Vec3 p1 = vec3(90, 10, 0.8f);     // green
    Vec3 p2 = vec3(10, 90, 0.4f);     // blue

    bl_clear_buffer(buf, bg);
    bl_clear_depth(zb, 1.0f);
    bl_rasterize_tri_gouraud_z(buf, zb, p0, R, p1, G, p2, B);
    check_interp_result(zb);

    // the same triangle with two corners listed the other way round (negative winding):
    // the depths and colors have to stay on their corners
    bl_clear_buffer(buf, bg);
    bl_clear_depth(zb, 1.0f);
    bl_rasterize_tri_gouraud_z(buf, zb, p0, R, p2, B, p1, G);
    check_interp_result(zb);

    // a depth buffer of another size: refused, nothing drawn
    BufferDepth *small = bl_create_depth(50, 50);
    bl_clear_buffer(buf, bg);
    bl_rasterize_tri_gouraud_z(buf, small, a0, R, a1, R, a2, R);
    CHECK(count_changed() == 0);
    bl_destroy_depth(small);

    // no depth buffer at all: refused too
    bl_rasterize_tri_gouraud_z(buf, NULL, a0, R, a1, R, a2, R);
    CHECK(count_changed() == 0);

    bl_destroy_depth(zb);
}

static void check_render_depth_result(void)
{
    CHECK_PIX(55, 70, 0, 0, 255);      // both cover it: the near blue triangle wins
    CHECK_PIX(65, 70, 0, 0, 255);
    CHECK_PIX(35, 70, 255, 0, 0);      // only the far red triangle
    CHECK_PIX(40, 60, 255, 0, 0);
    CHECK_PIX(55, 40, 255, 0, 0);
    CHECK_BG(10, 10);
    CHECK_BG(90, 90);
    CHECK_NEAR(zbuf->depth[70 * 100 + 55], 0.5556f);     // the near triangle's depth
    CHECK_NEAR(zbuf->depth[70 * 100 + 35], 0.8333f);     // the far one's
    CHECK_NEAR(zbuf->depth[10 * 100 + 10], 1.0f);        // never drawn on: still cleared
}

static void check_render_depth(void)
{
    ColorRgba R = rgb(255, 0, 0);
    ColorRgba B = rgb(0, 0, 255);
    Mat4 id = mat4_identity();
    Mat4 proj = mat4_perspective(BL_HALFPI, 1.0f, 1.0f, 10.0f);

    Tri far_tri = tv(vec3(-2,-2,-4), R, vec3(2,-2,-4), R, vec3(0,2,-4), R);
    Tri near_tri = tv(vec3(0,-1,-2), B, vec3(1,-1,-2), B, vec3(0,0,-2), B);

    // far first, then near
    bl_clear_framebuffer(fb, bg);
    CHECK(bl_render_tri(fb, id, proj, 1.0f, far_tri) == 1);
    CHECK(bl_render_tri(fb, id, proj, 1.0f, near_tri) == 1);
    check_render_depth_result();

    // near first, then far: the same picture, which is the point of the depth buffer
    bl_clear_framebuffer(fb, bg);
    CHECK(bl_render_tri(fb, id, proj, 1.0f, near_tri) == 1);
    CHECK(bl_render_tri(fb, id, proj, 1.0f, far_tri) == 1);
    check_render_depth_result();

    // no depth buffer: refused too
    CHECK(bl_render_tri(NULL, id, proj, 1.0f, far_tri) == 0);
    Framebuffer empty = {NULL, NULL};
    CHECK(bl_render_tri(&empty, id, proj, 1.0f, far_tri) == 0);
}

static void check_framebuffer(void)
{
    // bad sizes are refused, like the single buffers
    CHECK(bl_create_framebuffer(0, 4) == NULL);
    CHECK(bl_create_framebuffer(8, -1) == NULL);

    Framebuffer *fb = bl_create_framebuffer(8, 4);
    CHECK(fb != NULL);
    if (!fb) return;

    // both buffers exist and have the same size, by construction
    CHECK(fb->color != NULL);
    CHECK(fb->depth != NULL);
    CHECK(fb->color->width == 8);
    CHECK(fb->color->height == 4);
    CHECK(fb->depth->width == 8);
    CHECK(fb->depth->height == 4);

    // a fresh buffer is not cleared: its depth is all zeros, so nothing can pass yet
    CHECK(depth_test_set(fb->depth, 3, 2, 0.25f) == 0);

    // after a clear it works, and dirtying both gives the next clear something to reset
    bl_clear_framebuffer(fb, rgb(9, 9, 9));
    set_pixel(fb->color, 3, 2, rgb(255, 0, 0));
    CHECK(depth_test_set(fb->depth, 3, 2, 0.25f) == 1);

    // one clear resets both
    bl_clear_framebuffer(fb, rgb(1, 2, 3));
    int color_ok = 1;
    int depth_ok = 1;
    for (int i = 0; i < 8 * 4; i++) {
        ColorRgba p = fb->color->pixels[i];
        if (p.r != 1 || p.g != 2 || p.b != 3 || p.a != 255) color_ok = 0;
        if (fb->depth->depth[i] != 1.0f) depth_ok = 0;
    }
    CHECK(color_ok);
    CHECK(depth_ok);

    // a closer value passes again after the clear
    CHECK(depth_test_set(fb->depth, 3, 2, 0.9f) == 1);

    bl_destroy_framebuffer(fb);
    bl_destroy_framebuffer(NULL);       // allowed, like the other destroy functions
}
