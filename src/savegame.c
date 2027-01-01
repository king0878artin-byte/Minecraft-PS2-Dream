#define NEWLIB_PORT_AWARE
#include "savegame.h"

#include <tamtypes.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define SAVE_FILE "mc0:/DREAMWRD.DAT"
#define SAVE_MAGIC 0x44525744u
#define SAVE_VERSION 1u

typedef struct {
    s32 chunk_x;
    s32 chunk_z;
    u8 blocks[CHUNK_VOLUME];
} SavedChunk;

typedef struct {
    u32 magic;
    u32 version;
    s32 center_x;
    s32 center_z;
    u8 player_count;
    u8 creative[2];
    u8 reserved[3];
    Player players[2];
    SavedChunk chunks[WORLD_CACHE_COUNT];
    u32 checksum;
} SaveFile;

/* Static storage avoids placing a 200+ KiB save image on the PS2 stack. */
static SaveFile save_buffer;

static u32 save_checksum(const SaveFile *file)
{
    const u8 *bytes = (const u8 *)file;
    u32 value = 2166136261u;
    u32 i;
    for (i = 0; i < (u32)(sizeof(SaveFile) - sizeof(file->checksum)); ++i) {
        value ^= bytes[i];
        value *= 16777619u;
    }
    return value;
}

static int valid_player(const Player *player)
{
    int i;
    if (player->selected_hotbar >= HOTBAR_SLOT_COUNT ||
        player->inventory_cursor >= INVENTORY_SLOT_COUNT ||
        player->pitch < -1.31f || player->pitch > 1.31f)
        return 0;
    for (i = 0; i < INVENTORY_SLOT_COUNT; ++i) {
        if (player->inventory[i].item >= BLOCK_COUNT ||
            player->inventory[i].count > ITEM_STACK_LIMIT)
            return 0;
        if (player->inventory[i].count == 0 &&
            player->inventory[i].item != BLOCK_AIR)
            return 0;
    }
    return 1;
}

int savegame_save(const World *world, const Player players[2],
                  const int creative[2], int player_count)
{
    int i, fd, amount;
    if (!world || !players || !creative || !world->initialized ||
        player_count < 1 || player_count > 2) return 0;

    memset(&save_buffer, 0, sizeof(save_buffer));
    save_buffer.magic = SAVE_MAGIC;
    save_buffer.version = SAVE_VERSION;
    save_buffer.center_x = world->center_chunk_x;
    save_buffer.center_z = world->center_chunk_z;
    save_buffer.player_count = (u8)player_count;
    for (i = 0; i < 2; ++i) {
        save_buffer.creative[i] = creative[i] ? 1 : 0;
        save_buffer.players[i] = players[i];
    }
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        save_buffer.chunks[i].chunk_x = world->chunks[i].chunk_x;
        save_buffer.chunks[i].chunk_z = world->chunks[i].chunk_z;
        memcpy(save_buffer.chunks[i].blocks, world->chunks[i].blocks,
               CHUNK_VOLUME);
    }
    save_buffer.checksum = save_checksum(&save_buffer);

    fd = open(SAVE_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0) return 0;
    amount = write(fd, &save_buffer, sizeof(save_buffer));
    if (close(fd) < 0) return 0;
    return amount == (int)sizeof(save_buffer);
}

int savegame_load(World *world, Player players[2],
                  int creative[2], int *player_count)
{
    int fd, amount, i;
    if (!world || !players || !creative || !player_count) return 0;
    fd = open(SAVE_FILE, O_RDONLY);
    if (fd < 0) return 0;
    amount = read(fd, &save_buffer, sizeof(save_buffer));
    close(fd);
    if (amount != (int)sizeof(save_buffer)) return 0;
    if (save_buffer.magic != SAVE_MAGIC ||
        save_buffer.version != SAVE_VERSION ||
        save_buffer.player_count < 1 || save_buffer.player_count > 2 ||
        save_buffer.checksum != save_checksum(&save_buffer))
        return 0;
    if (!valid_player(&save_buffer.players[0]) ||
        !valid_player(&save_buffer.players[1])) return 0;

    world_init(world, save_buffer.center_x, save_buffer.center_z);
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        Chunk *chunk;
        s32 dx = save_buffer.chunks[i].chunk_x - save_buffer.center_x;
        s32 dz = save_buffer.chunks[i].chunk_z - save_buffer.center_z;
        int j;
        if (dx < -WORLD_CACHE_RADIUS || dx > WORLD_CACHE_RADIUS ||
            dz < -WORLD_CACHE_RADIUS || dz > WORLD_CACHE_RADIUS)
            return 0;
        for (j = 0; j < CHUNK_VOLUME; ++j)
            if (save_buffer.chunks[i].blocks[j] >= BLOCK_COUNT) return 0;
        chunk = world_find_chunk(world, save_buffer.chunks[i].chunk_x,
                                 save_buffer.chunks[i].chunk_z);
        if (!chunk) return 0;
        memcpy(chunk->blocks, save_buffer.chunks[i].blocks, CHUNK_VOLUME);
    }
    world_rebuild_visibility(world);
    players[0] = save_buffer.players[0];
    players[1] = save_buffer.players[1];
    creative[0] = save_buffer.creative[0] ? 1 : 0;
    creative[1] = save_buffer.creative[1] ? 1 : 0;
    *player_count = save_buffer.player_count;
    return 1;
}
