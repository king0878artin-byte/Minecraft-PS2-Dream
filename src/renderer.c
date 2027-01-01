#include <gsKit.h>
#include <dmaKit.h>

#include "renderer.h"
#include "mesh.h"

#define TILE_HALF_WIDTH 9.0f
#define TILE_HALF_HEIGHT 4.5f
#define BLOCK_PIXEL_HEIGHT 10.0f
#define UI_SLOT_SIZE 25.0f
#define UI_SLOT_GAP 3.0f

typedef struct {
    GSGLOBAL *gs;
    float center_x;
    float center_y;
    s32 camera_x;
    s32 camera_z;
    s32 chunk_x;
    s32 chunk_z;
} RenderContext;

static void project_point(
    const RenderContext *ctx,
    float world_x,
    float world_y,
    float world_z,
    float *screen_x,
    float *screen_y)
{
    float local_x = world_x - (float)ctx->camera_x;
    float local_z = world_z - (float)ctx->camera_z;

    *screen_x = ctx->center_x + (local_x - local_z) * TILE_HALF_WIDTH;
    *screen_y = ctx->center_y +
        (local_x + local_z) * TILE_HALF_HEIGHT -
        world_y * BLOCK_PIXEL_HEIGHT;
}

static u64 block_face_color(u8 block, u8 direction)
{
    u8 red = 126, green = 130, blue = 136;

    switch (block) {
        case BLOCK_GRASS:
            red = 72; green = 170; blue = 62;
            break;
        case BLOCK_DIRT:
            red = 132; green = 86; blue = 48;
            break;
        case BLOCK_COAL_ORE:
            red = 67; green = 70; blue = 76;
            break;
        case BLOCK_IRON_ORE:
            red = 151; green = 112; blue = 91;
            break;
        case BLOCK_GOLD_ORE:
            red = 210; green = 176; blue = 54;
            break;
        case BLOCK_DIAMOND_ORE:
            red = 58; green = 190; blue = 196;
            break;
        case BLOCK_WOOD:
            red = 112; green = 75; blue = 43;
            break;
        case BLOCK_LEAVES:
            red = 48; green = 126; blue = 52;
            break;
        case BLOCK_PLANKS:
            red = 166; green = 117; blue = 67;
            break;
        case BLOCK_SAND:
            red = 205; green = 187; blue = 126;
            break;
        case BLOCK_BEDROCK:
            red = 64; green = 66; blue = 72;
            break;
        default:
            break;
    }

    if (direction == 2) {
        red = (u8)(red * 3 / 4);
        green = (u8)(green * 3 / 4);
        blue = (u8)(blue * 3 / 4);
    } else if (direction == 4) {
        red = (u8)(red * 5 / 6);
        green = (u8)(green * 5 / 6);
        blue = (u8)(blue * 5 / 6);
    }

    return GS_SETREG_RGBAQ(red, green, blue, 0x80, 0);
}

static u64 block_icon_color(u8 block)
{
    switch (block) {
        case BLOCK_GRASS: return GS_SETREG_RGBAQ(78, 178, 65, 0x80, 0);
        case BLOCK_DIRT: return GS_SETREG_RGBAQ(145, 91, 50, 0x80, 0);
        case BLOCK_STONE: return GS_SETREG_RGBAQ(135, 139, 146, 0x80, 0);
        case BLOCK_COAL_ORE: return GS_SETREG_RGBAQ(55, 57, 62, 0x80, 0);
        case BLOCK_IRON_ORE: return GS_SETREG_RGBAQ(170, 122, 96, 0x80, 0);
        case BLOCK_GOLD_ORE: return GS_SETREG_RGBAQ(230, 190, 45, 0x80, 0);
        case BLOCK_DIAMOND_ORE: return GS_SETREG_RGBAQ(55, 210, 214, 0x80, 0);
        case BLOCK_WOOD: return GS_SETREG_RGBAQ(117, 77, 43, 0x80, 0);
        case BLOCK_LEAVES: return GS_SETREG_RGBAQ(53, 139, 57, 0x80, 0);
        case BLOCK_PLANKS: return GS_SETREG_RGBAQ(180, 129, 75, 0x80, 0);
        case BLOCK_SAND: return GS_SETREG_RGBAQ(216, 195, 133, 0x80, 0);
        case BLOCK_BEDROCK: return GS_SETREG_RGBAQ(69, 71, 77, 0x80, 0);
        default: return GS_SETREG_RGBAQ(0, 0, 0, 0, 0);
    }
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
    float x = (float)(ctx->chunk_x * CHUNK_SIZE_X + face->x);
    float y = (float)face->y;
    float z = (float)(ctx->chunk_z * CHUNK_SIZE_Z + face->z);
    float depth = 0x1000.0f + (x + z) * 1200.0f + y * 64.0f;
    u64 color;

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

static void ui_rect(GSGLOBAL *gs, float x, float y, float w, float h, u64 color)
{
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 0, color);
}

static void draw_digit(GSGLOBAL *gs, int digit, float x, float y)
{
    static const u16 glyphs[10] = {
        0x7B6F, 0x2492, 0x73E7, 0x73CF, 0x5BC9,
        0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF
    };
    int row, col;

    if (digit < 0 || digit > 9) return;
    for (row = 0; row < 5; ++row) {
        for (col = 0; col < 3; ++col) {
            int bit = 14 - (row * 3 + col);
            if (glyphs[digit] & (1U << bit)) {
                ui_rect(gs, x + (float)col, y + (float)row, 1.0f, 1.0f,
                        GS_SETREG_RGBAQ(255, 255, 255, 0x80, 0));
            }
        }
    }
}

static void draw_stack_count(GSGLOBAL *gs, int count, float x, float y)
{
    if (count <= 0) return;

    if (count >= 10) {
        draw_digit(gs, count / 10, x, y);
        draw_digit(gs, count % 10, x + 4.0f, y);
    } else {
        draw_digit(gs, count, x + 4.0f, y);
    }
}

static void draw_inventory_slot(
    GSGLOBAL *gs,
    const InventorySlot *slot,
    float x,
    float y,
    int selected)
{
    u64 border = selected
        ? GS_SETREG_RGBAQ(246, 211, 91, 0x80, 0)
        : GS_SETREG_RGBAQ(120, 126, 137, 0x80, 0);
    u64 inside = GS_SETREG_RGBAQ(39, 43, 53, 0x80, 0);

    ui_rect(gs, x, y, UI_SLOT_SIZE, UI_SLOT_SIZE, border);
    ui_rect(gs, x + 2, y + 2, UI_SLOT_SIZE - 4, UI_SLOT_SIZE - 4, inside);

    if (slot->count > 0 && slot->item != BLOCK_AIR) {
        ui_rect(gs, x + 7, y + 6, 11, 11, block_icon_color(slot->item));
        draw_stack_count(gs, slot->count, x + 16, y + 18);
    }
}

static void draw_inventory_ui(GSGLOBAL *gs, const Player *player, int inventory_open)
{
    float total_width = HOTBAR_SLOT_COUNT * UI_SLOT_SIZE +
                        (HOTBAR_SLOT_COUNT - 1) * UI_SLOT_GAP;
    float start_x = ((float)gs->Width - total_width) * 0.5f;
    float hotbar_y = (float)gs->Height - 34.0f;
    int i;

    if (inventory_open) {
        float panel_y = hotbar_y - 3.0f * UI_SLOT_SIZE - 2.0f * UI_SLOT_GAP - 14.0f;
        ui_rect(gs, start_x - 8.0f, panel_y - 8.0f,
                total_width + 16.0f, 3.0f * UI_SLOT_SIZE + 2.0f * UI_SLOT_GAP + 22.0f,
                GS_SETREG_RGBAQ(23, 27, 35, 0x80, 0));

        for (i = 0; i < 27; ++i) {
            int row = i / HOTBAR_SLOT_COUNT;
            int col = i % HOTBAR_SLOT_COUNT;
            float x = start_x + (float)col * (UI_SLOT_SIZE + UI_SLOT_GAP);
            float y = panel_y + (float)row * (UI_SLOT_SIZE + UI_SLOT_GAP);
            int slot_index = HOTBAR_SLOT_COUNT + i;

            draw_inventory_slot(gs, &player->inventory[slot_index],
                                x, y, player->inventory_cursor == slot_index);
        }
    }

    /* The nine hotbar cells remain visible in both inventory states. */
    for (i = 0; i < HOTBAR_SLOT_COUNT; ++i) {
        float x = start_x + (float)i * (UI_SLOT_SIZE + UI_SLOT_GAP);
        draw_inventory_slot(gs, &player->inventory[i], x, hotbar_y,
                            player->selected_hotbar == i);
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
    const World *world,
    const Player *player,
    int creative,
    int inventory_open)
{
    RenderContext ctx;
    float marker_x = (float)player->x + 0.5f;
    float marker_z = (float)player->z + 0.5f;
    float marker_y = (float)player->ground_y + 1.04f;
    u64 marker_color = GS_SETREG_RGBAQ(245, 220, 70, 0x80, 0);

    (void)creative;

    int i;
    ctx.gs = gs;
    ctx.center_x = (float)gs->Width * 0.5f;
    ctx.center_y = (float)gs->Height * 0.52f;
    ctx.camera_x = player->x;
    ctx.camera_z = player->z;

    gsKit_clear(gs, GS_SETREG_RGBAQ(92, 150, 205, 0x80, 0));
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        ctx.chunk_x = world->chunks[i].chunk_x;
        ctx.chunk_z = world->chunks[i].chunk_z;
        world_build_visible_faces(world, &world->chunks[i], render_visible_face, &ctx);
    }

    draw_quad(&ctx,
        marker_x,          marker_y, marker_z - 0.30f,
        marker_x + 0.30f,  marker_y, marker_z,
        marker_x,          marker_y, marker_z + 0.30f,
        marker_x - 0.30f,  marker_y, marker_z,
        0x7fff, marker_color);

    /* HUD is drawn without depth testing so the slots stay on top. */
    gsKit_set_test(gs, GS_ZTEST_OFF);
    draw_inventory_ui(gs, player, inventory_open);
    gsKit_set_test(gs, GS_ZTEST_ON);

    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}
