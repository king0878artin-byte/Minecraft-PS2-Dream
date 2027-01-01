#include <gsKit.h>
#include <dmaKit.h>

#include "renderer.h"
#include "mesh.h"

#define TILE_HALF_WIDTH 9.0f
#define TILE_HALF_HEIGHT 4.5f
#define BLOCK_PIXEL_HEIGHT 10.0f

typedef struct {
    GSGLOBAL *gs;
    float center_x;
    float center_y;
} RenderContext;

static void project_point(
    const RenderContext *ctx,
    float world_x,
    float world_y,
    float world_z,
    float *screen_x,
    float *screen_y)
{
    float local_x = world_x - 7.5f;
    float local_z = world_z - 7.5f;

    *screen_x = ctx->center_x + (local_x - local_z) * TILE_HALF_WIDTH;
    *screen_y = ctx->center_y +
        (local_x + local_z) * TILE_HALF_HEIGHT -
        world_y * BLOCK_PIXEL_HEIGHT;
}

static u64 block_face_color(u8 block, u8 direction)
{
    u8 red, green, blue;

    if (direction == 0) {
        if (block == BLOCK_GRASS) {
            red = 72; green = 170; blue = 62;
        } else if (block == BLOCK_DIRT) {
            red = 132; green = 86; blue = 48;
        } else {
            red = 126; green = 130; blue = 136;
        }
    } else if (direction == 2) {
        if (block == BLOCK_GRASS) {
            red = 92; green = 105; blue = 48;
        } else if (block == BLOCK_DIRT) {
            red = 104; green = 66; blue = 38;
        } else {
            red = 91; green = 96; blue = 104;
        }
    } else {
        if (block == BLOCK_GRASS) {
            red = 62; green = 125; blue = 48;
        } else if (block == BLOCK_DIRT) {
            red = 116; green = 75; blue = 42;
        } else {
            red = 108; green = 112; blue = 120;
        }
    }

    return GS_SETREG_RGBAQ(red, green, blue, 0x80, 0);
}

static void draw_quad(
    RenderContext *ctx,
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float x3, float y3, float z3,
    float x4, float y4, float z4,
    int depth,
    u64 color)
{
    float sx1, sy1, sx2, sy2, sx3, sy3, sx4, sy4;

    project_point(ctx, x1, y1, z1, &sx1, &sy1);
    project_point(ctx, x2, y2, z2, &sx2, &sy2);
    project_point(ctx, x3, y3, z3, &sx3, &sy3);
    project_point(ctx, x4, y4, z4, &sx4, &sy4);

    gsKit_prim_quad_3d(
        ctx->gs,
        sx1, sy1, depth,
        sx2, sy2, depth,
        sx3, sy3, depth,
        sx4, sy4, depth,
        color
    );
}

static void render_visible_face(const VoxelFace *face, void *user_data)
{
    RenderContext *ctx = (RenderContext *)user_data;
    float x = (float)face->x;
    float y = (float)face->y;
    float z = (float)face->z;
    float depth = 0x1000.0f + (x + z) * 1200.0f + y * 64.0f;
    u64 color;

    /* This first scene uses an isometric view from the +X/+Z corner. */
    if (face->direction != 0 && face->direction != 2 && face->direction != 4) {
        return;
    }

    color = block_face_color(face->block, face->direction);

    if (face->direction == 0) {
        draw_quad(ctx,
            x,     y + 1.0f, z, 
            x + 1, y + 1.0f, z,
            x + 1, y + 1.0f, z + 1,
            x,     y + 1.0f, z + 1,
            (int)depth, color);
    } else if (face->direction == 2) {
        draw_quad(ctx,
            x + 1, y,         z,
            x + 1, y,         z + 1,
            x + 1, y + 1.0f,  z + 1,
            x + 1, y + 1.0f,  z,
            (int)depth, color);
    } else {
        draw_quad(ctx,
            x,     y,         z + 1,
            x + 1, y,         z + 1,
            x + 1, y + 1.0f,  z + 1,
            x,     y + 1.0f,  z + 1,
            (int)depth, color);
    }
}

GSGLOBAL *voxel_renderer_init(void)
{
    GSGLOBAL *gs = gsKit_init_global();

    if (gs == 0) {
        return 0;
    }

    gs->PSM = GS_PSM_CT16;
    gs->PSMZ = GS_PSMZ_16;
    gs->ZBuffering = GS_SETTING_ON;
    gs->DoubleBuffering = GS_SETTING_ON;
    gs->PrimAlphaEnable = GS_SETTING_ON;

    dmaKit_init(
        D_CTRL_RELE_OFF,
        D_CTRL_MFD_OFF,
        D_CTRL_STS_UNSPEC,
        D_CTRL_STD_OFF,
        D_CTRL_RCYC_8,
        1 << DMA_CHANNEL_GIF
    );
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsKit_init_screen(gs);
    gsKit_set_test(gs, GS_ZTEST_ON);
    gsKit_set_primalpha(gs, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
    gsKit_mode_switch(gs, GS_ONESHOT);

    return gs;
}

void voxel_renderer_draw(
    GSGLOBAL *gs,
    const Chunk *chunk,
    int player_x,
    int player_z,
    int player_ground_y)
{
    RenderContext ctx;
    float marker_x = (float)player_x + 0.5f;
    float marker_z = (float)player_z + 0.5f;
    float marker_y = (float)player_ground_y + 1.04f;
    u64 marker_color = GS_SETREG_RGBAQ(245, 220, 70, 0x80, 0);

    ctx.gs = gs;
    ctx.center_x = (float)gs->Width * 0.5f;
    ctx.center_y = (float)gs->Height * 0.52f;

    gsKit_clear(gs, GS_SETREG_RGBAQ(92, 150, 205, 0x80, 0));
    chunk_build_visible_faces(chunk, render_visible_face, &ctx);

    /* A bright diamond on the terrain marks the player's current cell. */
    draw_quad(&ctx,
        marker_x,          marker_y, marker_z - 0.30f,
        marker_x + 0.30f,  marker_y, marker_z,
        marker_x,          marker_y, marker_z + 0.30f,
        marker_x - 0.30f,  marker_y, marker_z,
        0x7fff, marker_color);

    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}
