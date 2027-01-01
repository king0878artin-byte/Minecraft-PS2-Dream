#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>

#include "renderer.h"
#include "mesh.h"

#define UI_SLOT_SIZE 23.0f
#define UI_SLOT_GAP 2.0f
#define CAMERA_NEAR_PLANE 0.20f
#define CAMERA_FOCAL_SCALE 0.82f
#define CAMERA_RENDER_DISTANCE 16.0f

typedef struct {
    GSGLOBAL *gs;
    float eye_x, eye_y, eye_z;
    float sin_yaw, cos_yaw;
    float sin_pitch, cos_pitch;
    float center_x, center_y;
    float focal;
    s32 chunk_x, chunk_z;
} RenderContext;

static u64 block_color(u8 block)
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

/* Camera transform: local X is screen-right, local Y is screen-up,
   and local Z is forward. The PS2 GS receives only already projected quads. */
static int project_point(
    const RenderContext *ctx,
    float x, float y, float z,
    float *screen_x, float *screen_y, int *depth)
{
    float dx = x - ctx->eye_x;
    float dy = y - ctx->eye_y;
    float dz = z - ctx->eye_z;
    float camera_x = -dx * ctx->cos_yaw + dz * ctx->sin_yaw;
    float camera_y =
        dx * (-ctx->sin_yaw * ctx->sin_pitch) +
        dy * ctx->cos_pitch +
        dz * (-ctx->cos_yaw * ctx->sin_pitch);
    float camera_z =
        dx * (ctx->sin_yaw * ctx->cos_pitch) +
        dy * ctx->sin_pitch +
        dz * (ctx->cos_yaw * ctx->cos_pitch);
    int z_value;

    if (camera_z <= CAMERA_NEAR_PLANE) return 0;

    *screen_x = ctx->center_x + camera_x * ctx->focal / camera_z;
    *screen_y = ctx->center_y - camera_y * ctx->focal / camera_z;

    /* Larger GS Z values are nearer for the selected GEQUAL depth test. */
    z_value = (int)(32767.0f - camera_z * 512.0f);
    if (z_value < 1) z_value = 1;
    if (z_value > 32767) z_value = 32767;
    *depth = z_value;
    return 1;
}

static void draw_world_quad(
    RenderContext *ctx,
    const float points[4][3],
    u64 color)
{
    float sx[4], sy[4];
    int depth[4];
    int i;
    int average_depth = 0;

    for (i = 0; i < 4; ++i) {
        if (!project_point(ctx, points[i][0], points[i][1], points[i][2],
                           &sx[i], &sy[i], &depth[i]))
            return;
        average_depth += depth[i];
    }

    average_depth /= 4;
    gsKit_prim_quad_3d(
        ctx->gs,
        sx[0], sy[0], average_depth,
        sx[1], sy[1], average_depth,
        sx[2], sy[2], average_depth,
        sx[3], sy[3], average_depth,
        color
    );
}

static void render_visible_face(const VoxelFace *face, void *user_data)
{
    RenderContext *ctx = (RenderContext *)user_data;
    float x = (float)(ctx->chunk_x * CHUNK_SIZE_X + face->x);
    float y = (float)face->y;
    float z = (float)(ctx->chunk_z * CHUNK_SIZE_Z + face->z);
    float p[4][3];

    switch (face->direction) {
        case 0: /* top */
            p[0][0]=x;     p[0][1]=y+1; p[0][2]=z;
            p[1][0]=x+1;   p[1][1]=y+1; p[1][2]=z;
            p[2][0]=x+1;   p[2][1]=y+1; p[2][2]=z+1;
            p[3][0]=x;     p[3][1]=y+1; p[3][2]=z+1;
            break;
        case 1: /* bottom */
            p[0][0]=x;     p[0][1]=y; p[0][2]=z+1;
            p[1][0]=x+1;   p[1][1]=y; p[1][2]=z+1;
            p[2][0]=x+1;   p[2][1]=y; p[2][2]=z;
            p[3][0]=x;     p[3][1]=y; p[3][2]=z;
            break;
        case 2: /* +X */
            p[0][0]=x+1; p[0][1]=y;   p[0][2]=z;
            p[1][0]=x+1; p[1][1]=y;   p[1][2]=z+1;
            p[2][0]=x+1; p[2][1]=y+1; p[2][2]=z+1;
            p[3][0]=x+1; p[3][1]=y+1; p[3][2]=z;
            break;
        case 3: /* -X */
            p[0][0]=x; p[0][1]=y;   p[0][2]=z+1;
            p[1][0]=x; p[1][1]=y;   p[1][2]=z;
            p[2][0]=x; p[2][1]=y+1; p[2][2]=z;
            p[3][0]=x; p[3][1]=y+1; p[3][2]=z+1;
            break;
        case 4: /* +Z */
            p[0][0]=x;   p[0][1]=y;   p[0][2]=z+1;
            p[1][0]=x+1; p[1][1]=y;   p[1][2]=z+1;
            p[2][0]=x+1; p[2][1]=y+1; p[2][2]=z+1;
            p[3][0]=x;   p[3][1]=y+1; p[3][2]=z+1;
            break;
        default: /* -Z */
            p[0][0]=x+1; p[0][1]=y;   p[0][2]=z;
            p[1][0]=x;   p[1][1]=y;   p[1][2]=z;
            p[2][0]=x;   p[2][1]=y+1; p[2][2]=z;
            p[3][0]=x+1; p[3][1]=y+1; p[3][2]=z;
            break;
    }

    draw_world_quad(ctx, p, block_color(face->block));
}

static void ui_rect(GSGLOBAL *gs, float x, float y, float w, float h, u64 color)
{
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 0, color);
}

static u64 block_icon_color(u8 block)
{
    return block_color(block);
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
            if (glyphs[digit] & (1U << bit))
                ui_rect(gs, x + (float)col, y + (float)row, 1.0f, 1.0f,
                        GS_SETREG_RGBAQ(255, 255, 255, 0x80, 0));
        }
    }
}


static void draw_small_char(GSGLOBAL *gs, char ch, float x, float y, u64 color)
{
    static const u8 glyphs[36][5] = {
        {2,5,7,5,5},{6,5,6,5,6},{3,4,4,4,3},{6,5,5,5,6},
        {7,4,6,4,7},{7,4,6,4,4},{3,4,5,5,3},{5,5,7,5,5},
        {7,2,2,2,7},{1,1,1,5,2},{5,5,6,5,5},{4,4,4,4,7},
        {5,7,7,5,5},{5,7,7,7,5},{2,5,5,5,2},{6,5,6,4,4},
        {2,5,5,3,1},{6,5,6,5,5},{3,4,2,1,6},{7,2,2,2,2},
        {5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,5,5},
        {5,5,2,2,2},{7,1,2,4,7},
        {2,5,5,5,2},{2,3,2,2,7},{6,1,2,4,7},{6,1,2,1,6},
        {5,5,7,1,1},{7,4,6,1,6},{3,4,6,5,2},{7,1,2,2,2},
        {2,5,2,5,2},{2,5,3,1,6}
    };
    int index, row, col;
    if (ch >= 'A' && ch <= 'Z') index = ch - 'A';
    else if (ch >= '0' && ch <= '9') index = 26 + ch - '0';
    else return;
    for (row = 0; row < 5; ++row)
        for (col = 0; col < 3; ++col)
            if (glyphs[index][row] & (1U << (2 - col)))
                ui_rect(gs, x + (float)col * 2.0f,
                        y + (float)row * 2.0f, 1.5f, 1.5f, color);
}

static void draw_name_entry_ui(
    GSGLOBAL *gs, const char *draft, int selected,
    float viewport_left, float viewport_width, float viewport_height)
{
    const float cell = 19.0f;
    const float grid_width = cell * 6.0f;
    const float panel_width = grid_width + 18.0f;
    const float panel_height = 145.0f;
    const float x = viewport_left + (viewport_width - panel_width) * 0.5f;
    const float y = (viewport_height - panel_height) * 0.5f;
    const u64 white = GS_SETREG_RGBAQ(245, 245, 245, 0x80, 0);
    const u64 muted = GS_SETREG_RGBAQ(145, 155, 170, 0x80, 0);
    int i;
    ui_rect(gs, x, y, panel_width, panel_height,
            GS_SETREG_RGBAQ(20, 25, 34, 0x80, 0));
    /* "NAME" title */
    draw_small_char(gs,'N',x+9,y+8,white);
    draw_small_char(gs,'A',x+17,y+8,white);
    draw_small_char(gs,'M',x+25,y+8,white);
    draw_small_char(gs,'E',x+33,y+8,white);
    ui_rect(gs,x+9,y+24,panel_width-18,1,muted);
    for (i = 0; i < PROFILE_NAME_LENGTH; ++i) {
        char ch = draft[i];
        if (!ch) break;
        draw_small_char(gs,ch,x+10+(float)i*7.0f,y+30,white);
    }
    ui_rect(gs,x+9,y+43,panel_width-18,1,muted);
    for (i = 0; i < 36; ++i) {
        int row = i / 6, col = i % 6;
        float sx = x + 9.0f + (float)col * cell;
        float sy = y + 51.0f + (float)row * 14.0f;
        if (i == selected)
            ui_rect(gs,sx-2,sy-2,cell-1,13,
                    GS_SETREG_RGBAQ(188,145,45,0x80,0));
        draw_small_char(gs,
            i < 26 ? (char)('A'+i) : (char)('0'+i-26),
            sx+4,sy,white);
    }
    draw_small_char(gs,'X',x+10,y+137,muted);
    draw_small_char(gs,'A',x+18,y+137,muted);
    draw_small_char(gs,'D',x+26,y+137,muted);
    draw_small_char(gs,'D',x+34,y+137,muted);
    draw_small_char(gs,'S',x+55,y+137,muted);
    draw_small_char(gs,'T',x+63,y+137,muted);
    draw_small_char(gs,'A',x+71,y+137,muted);
    draw_small_char(gs,'R',x+79,y+137,muted);
    draw_small_char(gs,'T',x+87,y+137,muted);
    draw_small_char(gs,'S',x+101,y+137,muted);
    draw_small_char(gs,'A',x+109,y+137,muted);
    draw_small_char(gs,'V',x+117,y+137,muted);
    draw_small_char(gs,'E',x+125,y+137,muted);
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
        ui_rect(gs, x + 6, y + 6, 11, 11, block_icon_color(slot->item));
        draw_stack_count(gs, slot->count, x + 14, y + 16);
    }
}

static void draw_inventory_ui(
    GSGLOBAL *gs,
    const Player *player,
    int inventory_open,
    int menu_open,
    int settings_open,
    float menu_cursor_x,
    float menu_cursor_y,
    float camera_sensitivity,
    float viewport_left,
    float viewport_width,
    float viewport_height)
{
    float total_width = HOTBAR_SLOT_COUNT * UI_SLOT_SIZE +
                        (HOTBAR_SLOT_COUNT - 1) * UI_SLOT_GAP;
    float start_x = viewport_left + (viewport_width - total_width) * 0.5f;
    float hotbar_y = viewport_height - 31.0f;
    int i;

    if (inventory_open) {
        float panel_y = hotbar_y - 3.0f * UI_SLOT_SIZE -
                        2.0f * UI_SLOT_GAP - 13.0f;
        ui_rect(gs, start_x - 6.0f, panel_y - 6.0f,
                total_width + 12.0f,
                3.0f * UI_SLOT_SIZE + 2.0f * UI_SLOT_GAP + 18.0f,
                GS_SETREG_RGBAQ(23, 27, 35, 0x80, 0));

        for (i = 0; i < 27; ++i) {
            int row = i / HOTBAR_SLOT_COUNT;
            int col = i % HOTBAR_SLOT_COUNT;
            float sx = start_x + (float)col * (UI_SLOT_SIZE + UI_SLOT_GAP);
            float sy = panel_y + (float)row * (UI_SLOT_SIZE + UI_SLOT_GAP);
            int slot_index = HOTBAR_SLOT_COUNT + i;
            draw_inventory_slot(gs, &player->inventory[slot_index],
                                sx, sy, player->inventory_cursor == slot_index);
        }
    }

    for (i = 0; i < HOTBAR_SLOT_COUNT; ++i) {
        float sx = start_x + (float)i * (UI_SLOT_SIZE + UI_SLOT_GAP);
        draw_inventory_slot(gs, &player->inventory[i], sx, hotbar_y,
                            player->selected_hotbar == i);
    }
}

static void draw_menu_ui(
    GSGLOBAL *gs, int settings_open, float cursor_x, float cursor_y,
    float viewport_left, float viewport_width, float viewport_height,
    float sensitivity, int cheats_enabled)
{
    float panel_width = 160.0f;
    float panel_height = settings_open ? 175.0f : 170.0f;
    float x = viewport_left + (viewport_width - panel_width) * 0.5f;
    float y = (viewport_height - panel_height) * 0.5f;
    float bx = x + 18.0f;
    u64 white = GS_SETREG_RGBAQ(245,245,245,0x80,0);
    u64 muted = GS_SETREG_RGBAQ(155,165,180,0x80,0);
    u64 gold = GS_SETREG_RGBAQ(188,145,45,0x80,0);
    int i;
    ui_rect(gs,x,y,panel_width,panel_height,
            GS_SETREG_RGBAQ(19,24,34,0x80,0));
    ui_rect(gs,x+7,y+7,panel_width-14,1,gold);
    if (!settings_open) {
        /* MAIN */
        draw_small_char(gs,'M',x+13,y+15,white);
        draw_small_char(gs,'A',x+21,y+15,white);
        draw_small_char(gs,'I',x+29,y+15,white);
        draw_small_char(gs,'N',x+37,y+15,white);
        ui_rect(gs,bx,y+36,124,22,muted);
        ui_rect(gs,bx+2,y+38,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'R',bx+8,y+44,white);
        draw_small_char(gs,'E',bx+16,y+44,white);
        draw_small_char(gs,'S',bx+24,y+44,white);
        draw_small_char(gs,'U',bx+32,y+44,white);
        draw_small_char(gs,'M',bx+40,y+44,white);
        draw_small_char(gs,'E',bx+48,y+44,white);
        ui_rect(gs,bx,y+66,124,22,muted);
        ui_rect(gs,bx+2,y+68,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'S',bx+8,y+74,white);
        draw_small_char(gs,'E',bx+16,y+74,white);
        draw_small_char(gs,'T',bx+24,y+74,white);
        draw_small_char(gs,'T',bx+32,y+74,white);
        draw_small_char(gs,'I',bx+40,y+74,white);
        draw_small_char(gs,'N',bx+48,y+74,white);
        draw_small_char(gs,'G',bx+56,y+74,white);
        draw_small_char(gs,'S',bx+64,y+74,white);
        ui_rect(gs,bx,y+96,124,22,muted);
        ui_rect(gs,bx+2,y+98,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'S',bx+8,y+104,white);
        draw_small_char(gs,'A',bx+16,y+104,white);
        draw_small_char(gs,'V',bx+24,y+104,white);
        draw_small_char(gs,'E',bx+32,y+104,white);
        draw_small_char(gs,'W',bx+48,y+104,white);
        draw_small_char(gs,'O',bx+56,y+104,white);
        draw_small_char(gs,'R',bx+64,y+104,white);
        draw_small_char(gs,'L',bx+72,y+104,white);
        draw_small_char(gs,'D',bx+80,y+104,white);
    } else {
        draw_small_char(gs,'S',x+13,y+15,white);
        draw_small_char(gs,'E',x+21,y+15,white);
        draw_small_char(gs,'T',x+29,y+15,white);
        draw_small_char(gs,'T',x+37,y+15,white);
        draw_small_char(gs,'I',x+45,y+15,white);
        draw_small_char(gs,'N',x+53,y+15,white);
        draw_small_char(gs,'G',x+61,y+15,white);
        ui_rect(gs,bx,y+36,124,22,muted);
        ui_rect(gs,bx+2,y+38,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'-',bx+9,y+44,white);
        draw_small_char(gs,'S',bx+25,y+44,white);
        draw_small_char(gs,'E',bx+33,y+44,white);
        draw_small_char(gs,'N',bx+41,y+44,white);
        draw_small_char(gs,'S',bx+49,y+44,white);
        draw_small_char(gs,'I',bx+57,y+44,white);
        draw_small_char(gs,'T',bx+65,y+44,white);
        draw_small_char(gs,'I',bx+73,y+44,white);
        draw_small_char(gs,'V',bx+81,y+44,white);
        draw_small_char(gs,'E',bx+89,y+44,white);
        ui_rect(gs,bx,y+66,124,22,muted);
        ui_rect(gs,bx+2,y+68,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'+',bx+9,y+74,white);
        draw_small_char(gs,'S',bx+25,y+74,white);
        draw_small_char(gs,'E',bx+33,y+74,white);
        draw_small_char(gs,'N',bx+41,y+74,white);
        draw_small_char(gs,'S',bx+49,y+74,white);
        draw_small_char(gs,'I',bx+57,y+74,white);
        draw_small_char(gs,'T',bx+65,y+74,white);
        draw_small_char(gs,'I',bx+73,y+74,white);
        draw_small_char(gs,'V',bx+81,y+74,white);
        draw_small_char(gs,'E',bx+89,y+74,white);
        ui_rect(gs,bx,y+96,124,22,muted);
        ui_rect(gs,bx+2,y+98,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'C',bx+8,y+104,white);
        draw_small_char(gs,'H',bx+16,y+104,white);
        draw_small_char(gs,'E',bx+24,y+104,white);
        draw_small_char(gs,'A',bx+32,y+104,white);
        draw_small_char(gs,'T',bx+40,y+104,white);
        draw_small_char(gs,'S',bx+48,y+104,white);
        draw_small_char(gs,':',bx+60,y+104,white);
        draw_small_char(gs,'O',bx+72,y+104,white);
        if (cheats_enabled) {
            draw_small_char(gs,'N',bx+80,y+104,white);
        } else {
            draw_small_char(gs,'F',bx+80,y+104,white);
            draw_small_char(gs,'F',bx+88,y+104,white);
        }
        ui_rect(gs,bx,y+126,124,22,muted);
        ui_rect(gs,bx+2,y+128,120,18,GS_SETREG_RGBAQ(45,53,67,0x80,0));
        draw_small_char(gs,'B',bx+8,y+134,white);
        draw_small_char(gs,'A',bx+16,y+134,white);
        draw_small_char(gs,'C',bx+24,y+134,white);
        draw_small_char(gs,'K',bx+32,y+134,white);
        /* Tiny sensitivity meter: 0..2.5 represented by ten cells. */
        for (i=0;i<10;i++)
            ui_rect(gs,x+22+i*11,y+155,8,4,
                ((float)i < sensitivity*4.0f) ? gold : muted);
    }
    /* White cross cursor with a small center point. */
    ui_rect(gs,viewport_left+cursor_x-4, cursor_y, 9, 1, white);
    ui_rect(gs,viewport_left+cursor_x, cursor_y-4, 1, 9, white);
}

static void draw_crosshair(GSGLOBAL *gs, float center_x, float center_y)
{
    u64 white = GS_SETREG_RGBAQ(245, 245, 245, 0x80, 0);
    ui_rect(gs, center_x - 5.0f, center_y - 1.0f, 10.0f, 2.0f, white);
    ui_rect(gs, center_x - 1.0f, center_y - 5.0f, 2.0f, 10.0f, white);
}

static void draw_player_view(
    GSGLOBAL *gs,
    const World *world,
    const Player *player,
    int inventory_open,
    int menu_open, int settings_open,
    float cursor_x, float cursor_y, float sensitivity, int cheats_enabled,
    float viewport_left,
    float viewport_width,
    const char *draft_name,
    int name_editing,
    int selected_char)
{
    RenderContext ctx;
    VoxelView view;
    int i;

    gsKit_set_scissor(gs, GS_SETREG_SCISSOR(
        (int)viewport_left,
        (int)(viewport_left + viewport_width - 1.0f),
        0, (int)gs->Height - 1));

    ctx.gs = gs;
    ctx.eye_x = player->pos_x;
    ctx.eye_y = player->y + PLAYER_EYE_HEIGHT;
    ctx.eye_z = player->pos_z;
    ctx.sin_yaw = sinf(player->yaw);
    ctx.cos_yaw = cosf(player->yaw);
    ctx.sin_pitch = sinf(player->pitch);
    ctx.cos_pitch = cosf(player->pitch);
    ctx.center_x = viewport_left + viewport_width * 0.5f;
    ctx.center_y = (float)gs->Height * 0.48f;
    ctx.focal = viewport_width * CAMERA_FOCAL_SCALE;

    view.x = ctx.eye_x;
    view.y = ctx.eye_y;
    view.z = ctx.eye_z;
    view.forward_x = ctx.sin_yaw * ctx.cos_pitch;
    view.forward_y = ctx.sin_pitch;
    view.forward_z = ctx.cos_yaw * ctx.cos_pitch;
    view.max_distance = CAMERA_RENDER_DISTANCE;
    view.cos_half_fov = 0.80f;
    view.occlusion_culling = 1;

    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        ctx.chunk_x = world->chunks[i].chunk_x;
        ctx.chunk_z = world->chunks[i].chunk_z;
        world_build_visible_faces_view(
            world, &world->chunks[i], &view, render_visible_face, &ctx);
    }

    gsKit_set_test(gs, GS_ZTEST_OFF);
    draw_crosshair(gs, ctx.center_x, ctx.center_y);
    if (draft_name && draft_name[0]) {
        int n;
        float name_x = viewport_left + 7.0f;
        for (n = 0; draft_name[n] && n < PROFILE_NAME_LENGTH; ++n)
            draw_small_char(gs, draft_name[n], name_x + (float)n * 7.0f,
                            8.0f, GS_SETREG_RGBAQ(255,255,255,0x80,0));
    }
    draw_inventory_ui(gs, player, inventory_open,
                      viewport_left, viewport_width, (float)gs->Height);
    if (menu_open)
        draw_menu_ui(gs, settings_open, cursor_x, cursor_y,
                     viewport_left, viewport_width, (float)gs->Height,
                     sensitivity, cheats_enabled);
    if (menu_open)
        draw_menu_ui(gs, settings_open, menu_cursor_x, menu_cursor_y,
                     viewport_left, viewport_width, (float)gs->Height,
                     camera_sensitivity);
    if (name_editing)
        draw_name_entry_ui(gs, draft_name, selected_char,
                           viewport_left, viewport_width, (float)gs->Height);
    gsKit_set_test(gs, GS_ZTEST_ON);
}

GSGLOBAL *voxel_renderer_init(void)
{
    GSGLOBAL *gs = gsKit_init_global();
    if (gs == 0) return 0;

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
    const Player players[2],
    const int creative[2],
    const int cheats_enabled[2],
    const int inventory_open[2],
    const int menu_open[2],
    const int settings_open[2],
    const float menu_cursor_x[2],
    const float menu_cursor_y[2],
    const float camera_sensitivity[2],
    const char draft_names[2][PROFILE_NAME_LENGTH + 1],
    const int name_editing[2],
    const int selected_chars[2],
    int player_count)
{
    float half_width;
    int i;

    if (player_count < 1) player_count = 1;
    if (player_count > 2) player_count = 2;
    half_width = (float)gs->Width / (float)player_count;

    gsKit_set_scissor(gs, GS_SCISSOR_RESET);
    gsKit_clear(gs, GS_SETREG_RGBAQ(92, 150, 205, 0x80, 0));

    for (i = 0; i < player_count; ++i) {
        float left = (float)i * half_width;
        (void)creative[i];
        draw_player_view(gs, world, &players[i], inventory_open[i],
                         menu_open[i], settings_open[i],
                         menu_cursor_x[i], menu_cursor_y[i],
                         camera_sensitivity[i], cheats_enabled[i],
                         left, half_width,
                         draft_names[i], name_editing[i], selected_chars[i]);
    }

    if (player_count == 2) {
        gsKit_set_scissor(gs, GS_SCISSOR_RESET);
        gsKit_set_test(gs, GS_ZTEST_OFF);
        ui_rect(gs, half_width - 1.0f, 0.0f, 2.0f, (float)gs->Height,
                GS_SETREG_RGBAQ(24, 28, 36, 0x80, 0));
        gsKit_set_test(gs, GS_ZTEST_ON);
    }

    gsKit_set_scissor(gs, GS_SCISSOR_RESET);
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}
