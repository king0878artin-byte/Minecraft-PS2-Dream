#define NEWLIB_PORT_AWARE
#include "map_storage.h"

#include <tamtypes.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>

#define MAP_ROOT "mass:/DREAM"
#define WORLDS_ROOT "mass:/DREAM/WORLDS"
#define MAP_MAGIC 0x44524D50u
#define MAP_VERSION 1u
#define CHUNK_MAGIC 0x44524348u
#define CHUNK_VERSION 1u

typedef struct {
    u32 magic;
    u32 version;
    char name[MAP_STORAGE_NAME_LENGTH + 1];
    u8 creative;
    u8 reserved[3];
    u32 checksum;
} MapInfoFile;

typedef struct {
    u32 magic;
    u32 version;
    s32 chunk_x;
    s32 chunk_z;
    u8 blocks[CHUNK_VOLUME];
    u32 checksum;
} ChunkFile;

static int storage_ready;
static int active_slot = -1;
static ChunkFile chunk_buffer;

static u32 checksum_bytes(const void *data, u32 length)
{
    const u8 *bytes = (const u8 *)data;
    u32 hash = 2166136261u;
    u32 i;
    for (i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static void world_dir(int slot, char *out, size_t size)
{
    snprintf(out, size, WORLDS_ROOT "/W%02d", slot);
}

static void chunk_path(int slot, s32 x, s32 z, char *out, size_t size)
{
    char dir[64];
    world_dir(slot, dir, sizeof(dir));
    snprintf(out, size, "%s/C_%ld_%ld.DAT", dir, (long)x, (long)z);
}

static int directory_available(const char *path)
{
    DIR *dir = opendir(path);
    if (!dir) return 0;
    closedir(dir);
    return 1;
}

static int ensure_directory(const char *path)
{
    if (directory_available(path)) return 1;
    (void)mkdir(path, 0777);
    return directory_available(path);
}

static int read_exact_file(const char *path, void *data, int size)
{
    int fd = open(path, O_RDONLY);
    int amount, total = 0;
    if (fd < 0) return 0;
    while (total < size) {
        amount = read(fd, (u8 *)data + total, size - total);
        if (amount <= 0) break;
        total += amount;
    }
    close(fd);
    return total == size;
}

static int write_exact_file(const char *path, const void *data, int size)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC);
    int amount, total = 0;
    if (fd < 0) return 0;
    while (total < size) {
        amount = write(fd, (const u8 *)data + total, size - total);
        if (amount <= 0) break;
        total += amount;
    }
    if (close(fd) < 0) return 0;
    return total == size;
}

int map_storage_init(void)
{
    storage_ready = 0;
    active_slot = -1;
    char probe_path[96];
    static const char probe_data[] = "DREAM";
    if (!ensure_directory(MAP_ROOT)) return 0;
    if (!ensure_directory(WORLDS_ROOT)) return 0;
    snprintf(probe_path, sizeof(probe_path), MAP_ROOT "/WRITE.TST");
    if (!write_exact_file(probe_path, probe_data, (int)sizeof(probe_data)))
        return 0;
    (void)unlink(probe_path);
    storage_ready = 1;
    return 1;
}

int map_storage_is_ready(void)
{
    return storage_ready && active_slot >= 0;
}

int map_storage_world_exists(int slot)
{
    char dir[64], path[96];
    MapInfoFile info;
    if (!storage_ready || slot < 0 || slot >= MAP_STORAGE_WORLD_COUNT)
        return 0;
    world_dir(slot, dir, sizeof(dir));
    snprintf(path, sizeof(path), "%s/WORLD.DAT", dir);
    if (!read_exact_file(path, &info, sizeof(info))) return 0;
    if (info.magic != MAP_MAGIC || info.version != MAP_VERSION ||
        info.checksum != checksum_bytes(&info,
            (u32)(sizeof(info) - sizeof(info.checksum)))) return 0;
    return 1;
}

int map_storage_get_world_info(int slot, MapStorageInfo *out)
{
    char dir[64], path[96];
    MapInfoFile info;
    if (!out || !map_storage_world_exists(slot)) return 0;
    world_dir(slot, dir, sizeof(dir));
    snprintf(path, sizeof(path), "%s/WORLD.DAT", dir);
    if (!read_exact_file(path, &info, sizeof(info))) return 0;
    memset(out, 0, sizeof(*out));
    memcpy(out->name, info.name, MAP_STORAGE_NAME_LENGTH);
    out->name[MAP_STORAGE_NAME_LENGTH] = '\0';
    out->creative = info.creative ? 1 : 0;
    out->valid = 1;
    return 1;
}

int map_storage_create_world(int slot, const char *name, int creative)
{
    char dir[64], path[96];
    MapInfoFile info;
    int i;
    if (!storage_ready || slot < 0 || slot >= MAP_STORAGE_WORLD_COUNT ||
        !name || name[0] == '\0') return 0;
    world_dir(slot, dir, sizeof(dir));
    if (!ensure_directory(dir)) return 0;

    memset(&info, 0, sizeof(info));
    info.magic = MAP_MAGIC;
    info.version = MAP_VERSION;
    for (i = 0; i < MAP_STORAGE_NAME_LENGTH && name[i]; ++i) {
        char ch = name[i];
        if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
            (ch >= '0' && ch <= '9') || ch == ' ' || ch == '_' || ch == '-')
            info.name[i] = ch;
        else info.name[i] = '_';
    }
    if (info.name[0] == '\0') return 0;
    info.creative = creative ? 1 : 0;
    info.checksum = checksum_bytes(&info,
        (u32)(sizeof(info) - sizeof(info.checksum)));
    snprintf(path, sizeof(path), "%s/WORLD.DAT", dir);
    if (!write_exact_file(path, &info, sizeof(info))) return 0;
    active_slot = slot;
    return 1;
}

int map_storage_delete_world(int slot)
{
    char dir[64], path[128];
    DIR *stream;
    struct dirent *entry;
    if (!storage_ready || slot < 0 || slot >= MAP_STORAGE_WORLD_COUNT)
        return 0;
    world_dir(slot, dir, sizeof(dir));
    stream = opendir(dir);
    if (!stream) return 0;
    while ((entry = readdir(stream)) != NULL) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        snprintf(path, sizeof(path), "%s/%s", dir, entry->d_name);
        if (unlink(path) < 0) {
            closedir(stream);
            return 0;
        }
    }
    closedir(stream);
    if (rmdir(dir) < 0) return 0;
    if (active_slot == slot) active_slot = -1;
    return 1;
}

int map_storage_select_world(int slot)
{
    if (!map_storage_world_exists(slot)) return 0;
    active_slot = slot;
    return 1;
}

int map_storage_load_chunk(Chunk *chunk, s32 chunk_x, s32 chunk_z)
{
    char path[112];
    int i;
    if (!storage_ready || active_slot < 0 || !chunk) return 0;
    chunk_path(active_slot, chunk_x, chunk_z, path, sizeof(path));
    if (!read_exact_file(path, &chunk_buffer, sizeof(chunk_buffer))) return 0;
    if (chunk_buffer.magic != CHUNK_MAGIC ||
        chunk_buffer.version != CHUNK_VERSION ||
        chunk_buffer.chunk_x != chunk_x || chunk_buffer.chunk_z != chunk_z ||
        chunk_buffer.checksum != checksum_bytes(&chunk_buffer,
            (u32)(sizeof(chunk_buffer) - sizeof(chunk_buffer.checksum))))
        return 0;
    for (i = 0; i < CHUNK_VOLUME; ++i)
        if (chunk_buffer.blocks[i] >= BLOCK_COUNT) return 0;
    chunk->chunk_x = chunk_x;
    chunk->chunk_z = chunk_z;
    memcpy(chunk->blocks, chunk_buffer.blocks, CHUNK_VOLUME);
    memset(chunk->visible_faces, 0, CHUNK_VOLUME);
    chunk->dirty = 0;
    return 1;
}

int map_storage_save_chunk(Chunk *chunk)
{
    char path[112];
    if (!storage_ready || active_slot < 0 || !chunk) return 0;
    memset(&chunk_buffer, 0, sizeof(chunk_buffer));
    chunk_buffer.magic = CHUNK_MAGIC;
    chunk_buffer.version = CHUNK_VERSION;
    chunk_buffer.chunk_x = chunk->chunk_x;
    chunk_buffer.chunk_z = chunk->chunk_z;
    memcpy(chunk_buffer.blocks, chunk->blocks, CHUNK_VOLUME);
    chunk_buffer.checksum = checksum_bytes(&chunk_buffer,
        (u32)(sizeof(chunk_buffer) - sizeof(chunk_buffer.checksum)));
    chunk_path(active_slot, chunk->chunk_x, chunk->chunk_z,
               path, sizeof(path));
    if (!write_exact_file(path, &chunk_buffer, sizeof(chunk_buffer)))
        return 0;
    chunk->dirty = 0;
    return 1;
}

int map_storage_flush(World *world)
{
    int i, saved = 0;
    if (!storage_ready || active_slot < 0 || !world) return 0;
    for (i = 0; i < WORLD_CACHE_COUNT; ++i) {
        if (world->chunks[i].dirty) {
            if (!map_storage_save_chunk(&world->chunks[i])) return 0;
            ++saved;
        }
    }
    return 1;
}
