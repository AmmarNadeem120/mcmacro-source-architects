#if defined(__MINGW32__) || defined(__MINGW64__)
#ifndef __USE_MINGW_ANSI_STDIO
#define __USE_MINGW_ANSI_STDIO 1
#endif
#endif
#include <errno.h>
#include <float.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#endif

#define ARRAY_LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define MAX_CELLS 64
#define CRYSTAL_COUNT 10
#define TNT_REQUIRED 34
#define MANSION_TNT_PER_ROOM 2
#define OUTPOST_PUMPKINS_PER_SOURCE 3
#define DESERT_TEMPLE_TNT 9
#define DRAGON_MAX_HEALTH 200
#define MACRO_BIOME_W 192
#define MACRO_BIOME_H 192
#define MACRO_LOCAL_BIOME_COUNT (MACRO_BIOME_W * MACRO_BIOME_H)
#define MACRO_FAR_NODE_COUNT 8
#define MACRO_BIOME_COUNT (MACRO_LOCAL_BIOME_COUNT + MACRO_FAR_NODE_COUNT)
#define MACRO_FAR_NORTH MACRO_LOCAL_BIOME_COUNT
#define MACRO_FAR_SOUTH (MACRO_LOCAL_BIOME_COUNT + 1)
#define MACRO_FAR_WEST (MACRO_LOCAL_BIOME_COUNT + 2)
#define MACRO_FAR_EAST (MACRO_LOCAL_BIOME_COUNT + 3)
#define MACRO_FAR_NORTH_WEST (MACRO_LOCAL_BIOME_COUNT + 4)
#define MACRO_FAR_NORTH_EAST (MACRO_LOCAL_BIOME_COUNT + 5)
#define MACRO_FAR_SOUTH_WEST (MACRO_LOCAL_BIOME_COUNT + 6)
#define MACRO_FAR_SOUTH_EAST (MACRO_LOCAL_BIOME_COUNT + 7)
#define MACRO_NODE_SPAN_BLOCKS 1000
#define MACRO_PATH_OFFSET 1000
#define MAX_MANSION_SOURCES 65536
#define MAX_MANIFEST_STRUCTURE_SOURCES 8192
#define MAX_BATCH_JOBS 1000
#define NOTE_LEN 192

typedef enum {
    TERRAIN_PLAINS,
    TERRAIN_FOREST,
    TERRAIN_MOUNTAIN,
    TERRAIN_CAVE,
    TERRAIN_OCEAN,
    TERRAIN_END_ISLAND,
    TERRAIN_COUNT
} TerrainType;

typedef enum {
    BIOME_PLAINS,
    BIOME_SNOWY,
    BIOME_DESERT,
    BIOME_OCEAN,
    BIOME_DARK_FOREST,
    BIOME_END,
    BIOME_COUNT
} BiomeType;

typedef enum {
    BLOCK_DIRT,
    BLOCK_GRASS,
    BLOCK_SNOW,
    BLOCK_CARVED_PUMPKIN,
    BLOCK_TNT,
    BLOCK_END_STONE,
    BLOCK_SAND,
    BLOCK_COUNT
} BlockType;

typedef enum {
    MOB_ENDERMAN,
    MOB_SKELETON,
    MOB_CREEPER,
    MOB_SNOW_GOLEM,
    MOB_DRAGON,
    MOB_COUNT
} MobType;

typedef enum {
    LOC_OVERWORLD,
    LOC_SNOWFIELD,
    LOC_MANSION,
    LOC_STRONGHOLD,
    LOC_PORTAL_ROOM,
    LOC_END,
    LOC_END_TOWER,
    LOC_END_CENTER,
    LOC_COUNT
} Location;

typedef enum {
    PROJECT_SNOW_GOLEM,
    PROJECT_STRONGHOLD_ROUTE,
    PROJECT_END_CRYSTAL_ROUTE,
    PROJECT_DRAGON_TNT_TRAP,
    PROJECT_COUNT
} ProjectType;

typedef enum {
    TNT_SOURCE_NONE,
    TNT_SOURCE_MANSION_ROOM,
    TNT_SOURCE_DESERT_TEMPLE
} TntSourceKind;

typedef enum {
    EVT_PUMPKIN_ACQUIRED,
    EVT_PUMPKIN_REACHES_SNOWFIELD,
    EVT_SNOW_GOLEM_FORMED,
    EVT_FIRST_EXPLOSION,
    EVT_TNT_DISCOVERED,
    EVT_TNT_HAULED,
    EVT_ROUTE_SEGMENT_OPENED,
    EVT_ENTER_END,
    EVT_TNT_TO_END,
    EVT_END_BLOCK_DELIVERED,
    EVT_CRYSTAL_ROUTE_COMPLETED,
    EVT_CRYSTAL_DESTROYED,
    EVT_DRAGON_DAMAGE,
    EVT_DRAGON_DEAD,
    EVT_COUNT
} EventType;

typedef struct {
    int x;
    int y;
} Coord;

typedef struct {
    TerrainType terrain;
    BiomeType biome;
    uint16_t height;
    uint32_t block_counts[BLOCK_COUNT];
    uint32_t mob_counts[MOB_COUNT];
    uint32_t flags;
} Cell;

typedef struct {
    ProjectType type;
    Location location;
    uint32_t required_blocks;
    uint32_t correctly_placed_blocks;
    bool completed;
} Project;

typedef struct {
    Location location;
    uint32_t tnt;
    uint32_t snow_blocks;
    uint32_t pumpkins;
    uint32_t sand;
    uint32_t end_blocks;
} Stockpile;

typedef struct {
    long double time;
    EventType type;
    int a;
    int b;
    int c;
    Location location;
} Event;

typedef struct {
    Event *items;
    size_t len;
    size_t cap;
} EventHeap;

typedef struct {
    long double time;
    EventType type;
    Location location;
    int actor;
    int a;
    int b;
    char note[NOTE_LEN];
} ReplayEvent;

typedef struct {
    ReplayEvent *items;
    size_t len;
    size_t cap;
} ReplayLog;

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} ReplayLedger;

typedef enum {
    REPLAY_RESOURCE_TNT,
    REPLAY_RESOURCE_PUMPKIN
} ReplayResourceKind;

typedef struct {
    ReplayResourceKind kind;
    uint64_t id;
    int node;
    uint64_t pickups;
    bool active;
} ReplayTrackedResource;

#define REPLAY_TRACKED_RESOURCE_CAP 128
#define REPLAY_GOLEM_PATH_CAP 512

typedef struct {
    int node;
    uint64_t pumpkin_id;
    bool pickup_has_coords;
    int pickup_x;
    int pickup_y;
    int pickup_z;
    int golem_x;
    int golem_y;
    int golem_z;
    double golem_created_year;
    uint16_t path_len;
    int path[REPLAY_GOLEM_PATH_CAP];
} ReplayGolemPumpkin;

#define MAJOR_EVENT_CAP 64

typedef struct {
    char name[64];
    char label[96];
    long double years;
    int x;
    int y;
    int z;
    int node;
    char note[NOTE_LEN];
} MajorEventRecord;

typedef struct {
    uint64_t seed;
    uint64_t rng_seed;
    uint64_t max_events;
    uint32_t branches;
    long double boost;
    bool quiet;
    bool export_schem;
    bool hybrid_pumpkin;
    bool hybrid_tnt;
    bool hybrid_chain;
    bool legacy_scheduler;
    bool hybrid_tnt_target_set;
    bool hybrid_carriers_set;
    bool export_world_svg;
    bool world_only;
    bool abstract_endgame;
    bool realistic_structure_scale;
    bool calibration_report;
    bool export_example_schems;
    bool export_world;
    bool rng_seed_set;
    uint32_t seed_count;
    uint32_t rng_count;
    uint32_t batch_jobs;
    const char *seed_list_path;
    const char *replay_path;
    const char *replay_jsonl_path;
    const char *schem_dir;
    const char *world_svg_path;
    const char *batch_dir;
    const char *seed_manifest_path;
    const char *world_export_name;
    uint64_t hybrid_max_carriers;
    uint64_t hybrid_tnt_target;
    uint64_t world_radius;
    double runtime_seconds;
    uint32_t rng_help;
} SimConfig;

typedef struct {
    long double years;
    double real_seconds;
    uint64_t queued_events_processed;
    long double equivalent_events;
    long double failed_timelines;
    long double endermen_born;
    long double mobs_lived;
    long double random_blocks_moved;
    uint64_t useful_blocks_moved;
    uint64_t useful_blocks_placed;
    uint64_t explosions;
    uint64_t voxel_arenas_built;
    uint64_t voxel_blocks_touched;
    uint64_t schematics_written;
    uint64_t crystal_routes_completed;
    uint64_t dragon_damage_events;
    uint64_t dragon_damage_dealt;
    uint64_t tnt_delivered_to_end;
    uint64_t tnt_detonated_in_end;
    uint64_t mansion_tnt_hauled;
    uint64_t desert_tnt_hauled;
    uint64_t desert_tnt_lost;
    uint64_t desert_tnt_exposed;
    uint64_t desert_temple_breach_attempts;
} Stats;

typedef struct {
    uint64_t state;
} Rng;

typedef struct {
    uint64_t world_seed;
    uint64_t abstract_seeds_examined;
    Coord stronghold;
    Coord mansion;
    Coord snowfield;
    Coord end_island;
    bool completed_portal;
    bool mansion_has_tnt;
    int path_accessibility;
    Cell cells[MAX_CELLS];
    int cell_count;

    Stockpile portal_stockpile;
    Stockpile end_stockpile;
    Project snow_golem_project;
    Project route_project;
    Project crystal_projects[CRYSTAL_COUNT];

    int route_segments_open;
    int mansion_tnt_rooms_total;
    int mansion_tnt_rooms_remaining;
    int desert_temples_total;
    int desert_temples_remaining;
    int active_tnt_source_remaining;
    int active_tnt_source_kind;
    int tnt_source_capacity_total;
    int tnt_source_capacity_lost;
    int tnt_source_capacity_exposed;
    int tnt_staged;
    int tnt_in_end;
    int active_crystal;
    int crystals_destroyed;
    int dragon_health;
    bool end_entered;
    bool dragon_dead;

    EventHeap heap;
    ReplayLog replay;
    ReplayLedger ledger;
    ReplayTrackedResource replay_resources[REPLAY_TRACKED_RESOURCE_CAP];
    uint64_t replay_staged_tnt_ids[REPLAY_TRACKED_RESOURCE_CAP];
    Stats stats;
    SimConfig cfg;
    Rng rng;
    uint64_t next_tnt_replay_resource_id;
    uint64_t next_pumpkin_replay_resource_id;
    uint32_t replay_resource_count;
    uint32_t replay_staged_tnt_count;
    ReplayGolemPumpkin replay_stronghold_golem_pumpkins[REPLAY_TRACKED_RESOURCE_CAP];
    uint32_t replay_stronghold_golem_pumpkin_count;
    ReplayGolemPumpkin replay_regional_golem_pumpkins[REPLAY_TRACKED_RESOURCE_CAP];
    uint32_t replay_regional_golem_pumpkin_count;
    MajorEventRecord major_events[MAJOR_EVENT_CAP];
    uint32_t major_event_count;
    uint32_t ledger_almost_events;
    uint32_t ledger_resource_events;
    uint32_t ledger_counter_events;
    bool ledger_manifest_written;
} Sim;

static const char *event_names[] = {
    "pumpkin_acquired",
    "pumpkin_reaches_snowfield",
    "snow_golem_formed",
    "first_explosion",
    "tnt_discovered",
    "tnt_hauled",
    "route_segment_opened",
    "enter_end",
    "tnt_to_end",
    "end_block_delivered",
    "crystal_route_completed",
    "crystal_destroyed",
    "dragon_damage",
    "dragon_dead"
};

static const char *location_names[] = {
    "overworld",
    "snowfield",
    "mansion",
    "stronghold",
    "portal_room",
    "end",
    "end_tower",
    "end_center"
};

typedef enum {
    VB_AIR,
    VB_DIRT,
    VB_STONE,
    VB_SAND,
    VB_GRASS_BLOCK,
    VB_SHORT_GRASS,
    VB_DANDELION,
    VB_POPPY,
    VB_OXEYE_DAISY,
    VB_AZURE_BLUET,
    VB_CORNFLOWER,
    VB_SNOW_BLOCK,
    VB_SNOW_LAYER,
    VB_CARVED_PUMPKIN,
    VB_OAK_FENCE,
    VB_HAY_BLOCK,
    VB_OAK_PLANKS,
    VB_BIRCH_PLANKS,
    VB_DARK_OAK_PLANKS,
    VB_DARK_OAK_LOG,
    VB_SPRUCE_LOG,
    VB_SPRUCE_LEAVES,
    VB_OAK_LEAVES,
    VB_DARK_OAK_LEAVES,
    VB_DARK_OAK_FENCE,
    VB_DARK_OAK_STAIRS,
    VB_DARK_OAK_SLAB,
    VB_GLASS_PANE,
    VB_BOOKSHELF,
    VB_COBWEB,
    VB_TORCH,
    VB_COBBLESTONE,
    VB_MOSSY_COBBLESTONE,
    VB_INFESTED_COBBLESTONE,
    VB_COBBLESTONE_STAIRS,
    VB_COBBLESTONE_SLAB,
    VB_COBBLESTONE_WALL,
    VB_STONE_BRICKS,
    VB_CRACKED_STONE_BRICKS,
    VB_MOSSY_STONE_BRICKS,
    VB_STONE_BRICK_STAIRS,
    VB_LAVA,
    VB_IRON_BARS,
    VB_CHEST,
    VB_TRAPPED_CHEST,
    VB_GREEN_WOOL,
    VB_ORANGE_WOOL,
    VB_RED_WOOL,
    VB_WHITE_WOOL,
    VB_RED_CARPET,
    VB_WHITE_CARPET,
    VB_WHITE_WALL_BANNER,
    VB_TNT,
    VB_END_PORTAL_FRAME,
    VB_END_PORTAL,
    VB_END_STONE,
    VB_OBSIDIAN,
    VB_BEDROCK,
    VB_COUNT
} VBlock;

typedef enum {
    VE_ENDERMAN,
    VE_SNOW_GOLEM,
    VE_SKELETON,
    VE_CREEPER,
    VE_END_CRYSTAL,
    VE_DRAGON,
    VE_COUNT
} VEntityType;

typedef struct {
    VEntityType type;
    double x;
    double y;
    double z;
    int health;
    VBlock carried_block;
} VEntity;

typedef struct {
    int sx;
    int sy;
    int sz;
    VBlock *blocks;
    uint16_t *state_ids;
    char (*state_palette)[160];
    int state_palette_cap;
    int state_palette_count;
    VEntity entities[8];
    int entity_count;
    char name[64];
    char biome[48];
    char source[128];
} LocalGrid;

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
    bool ok;
} Buf;

static void grid_free(LocalGrid *g);
static void grid_set(LocalGrid *g, int x, int y, int z, VBlock block);
static void grid_set_state(LocalGrid *g, int x, int y, int z, VBlock block, const char *state);
static const char *grid_cell_state(const LocalGrid *g, int x, int y, int z);
static bool grid_block_is_vegetation(VBlock block);
static void ledger_add_schematic_ref(Sim *sim, const LocalGrid *g, const char *file_name, const char *path);
static bool paste_structure_file(LocalGrid *dst, const char *path, const char *name,
                                 const char *biome, int ox, int oy, int oz);

static void buf_free(Buf *b)
{
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
    b->ok = false;
}

static void buf_reserve(Buf *b, size_t need)
{
    if (!b->ok) {
        return;
    }
    if (need <= b->cap) {
        return;
    }
    size_t next = b->cap ? b->cap : 256;
    while (next < need) {
        next *= 2;
    }
    uint8_t *data = (uint8_t *)realloc(b->data, next);
    if (!data) {
        b->ok = false;
        return;
    }
    b->data = data;
    b->cap = next;
}

static void buf_u8(Buf *b, uint8_t v)
{
    buf_reserve(b, b->len + 1);
    if (b->ok) {
        b->data[b->len++] = v;
    }
}

static void buf_bytes(Buf *b, const void *data, size_t len)
{
    buf_reserve(b, b->len + len);
    if (b->ok && len > 0) {
        memcpy(b->data + b->len, data, len);
        b->len += len;
    }
}

static void buf_be16(Buf *b, int v)
{
    buf_u8(b, (uint8_t)(((uint32_t)v >> 8) & 255));
    buf_u8(b, (uint8_t)((uint32_t)v & 255));
}

static void buf_be32(Buf *b, int32_t v)
{
    uint32_t u = (uint32_t)v;
    buf_u8(b, (uint8_t)((u >> 24) & 255));
    buf_u8(b, (uint8_t)((u >> 16) & 255));
    buf_u8(b, (uint8_t)((u >> 8) & 255));
    buf_u8(b, (uint8_t)(u & 255));
}

static void buf_be64u(Buf *b, uint64_t v)
{
    for (int i = 7; i >= 0; --i) {
        buf_u8(b, (uint8_t)((v >> (i * 8)) & 255));
    }
}

static void buf_le16(Buf *b, uint16_t v)
{
    buf_u8(b, (uint8_t)(v & 255));
    buf_u8(b, (uint8_t)((v >> 8) & 255));
}

static void buf_le32(Buf *b, uint32_t v)
{
    buf_u8(b, (uint8_t)(v & 255));
    buf_u8(b, (uint8_t)((v >> 8) & 255));
    buf_u8(b, (uint8_t)((v >> 16) & 255));
    buf_u8(b, (uint8_t)((v >> 24) & 255));
}

static void nbt_name(Buf *b, const char *name)
{
    size_t len = strlen(name);
    buf_be16(b, (int)len);
    buf_bytes(b, name, len);
}

static void nbt_tag(Buf *b, int type, const char *name)
{
    buf_u8(b, (uint8_t)type);
    nbt_name(b, name);
}

static void nbt_int(Buf *b, const char *name, int32_t v)
{
    nbt_tag(b, 3, name);
    buf_be32(b, v);
}

static void nbt_short(Buf *b, const char *name, int v)
{
    nbt_tag(b, 2, name);
    buf_be16(b, v);
}

static void nbt_long(Buf *b, const char *name, uint64_t v)
{
    nbt_tag(b, 4, name);
    buf_be64u(b, v);
}

static void nbt_string(Buf *b, const char *name, const char *value)
{
    size_t len = strlen(value);
    nbt_tag(b, 8, name);
    buf_be16(b, (int)len);
    buf_bytes(b, value, len);
}

static void nbt_int_array(Buf *b, const char *name, const int32_t *values, int count)
{
    nbt_tag(b, 11, name);
    buf_be32(b, count);
    for (int i = 0; i < count; ++i) {
        buf_be32(b, values[i]);
    }
}

static void nbt_begin_compound(Buf *b, const char *name)
{
    nbt_tag(b, 10, name);
}

static void nbt_end_compound(Buf *b)
{
    buf_u8(b, 0);
}

static void nbt_double_payload(Buf *b, double value)
{
    union {
        double d;
        uint64_t u;
    } cvt;
    cvt.d = value;
    buf_be64u(b, cvt.u);
}

static void nbt_float_payload(Buf *b, float value)
{
    union {
        float f;
        uint32_t u;
    } cvt;
    cvt.f = value;
    buf_be32(b, (int32_t)cvt.u);
}

static void buf_varint(Buf *b, uint32_t value)
{
    do {
        uint8_t out = (uint8_t)(value & 0x7fU);
        value >>= 7;
        if (value) {
            out |= 0x80U;
        }
        buf_u8(b, out);
    } while (value);
}

static uint32_t crc32_bytes(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xffffffffU;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int j = 0; j < 8; ++j) {
            uint32_t mask = 0U - (crc & 1U);
            crc = (crc >> 1) ^ (0xedb88320U & mask);
        }
    }
    return ~crc;
}

static Buf gzip_store(const uint8_t *data, size_t len)
{
    Buf g = {0};
    g.ok = true;
    const uint8_t header[10] = {0x1f, 0x8b, 8, 0, 0, 0, 0, 0, 0, 255};
    buf_bytes(&g, header, sizeof(header));
    size_t offset = 0;
    while (offset < len || (len == 0 && offset == 0)) {
        size_t chunk = len - offset;
        if (chunk > 65535) {
            chunk = 65535;
        }
        bool final = offset + chunk >= len;
        buf_u8(&g, final ? 1 : 0);
        buf_le16(&g, (uint16_t)chunk);
        buf_le16(&g, (uint16_t)~(uint16_t)chunk);
        buf_bytes(&g, data + offset, chunk);
        offset += chunk;
        if (len == 0) {
            break;
        }
    }
    buf_le32(&g, crc32_bytes(data, len));
    buf_le32(&g, (uint32_t)(len & 0xffffffffU));
    return g;
}

static const char *vblock_state(VBlock b)
{
    switch (b) {
    case VB_AIR: return "minecraft:air";
    case VB_DIRT: return "minecraft:dirt";
    case VB_STONE: return "minecraft:stone";
    case VB_SAND: return "minecraft:sand";
    case VB_GRASS_BLOCK: return "minecraft:grass_block[snowy=false]";
    case VB_SHORT_GRASS: return "minecraft:short_grass";
    case VB_DANDELION: return "minecraft:dandelion";
    case VB_POPPY: return "minecraft:poppy";
    case VB_OXEYE_DAISY: return "minecraft:oxeye_daisy";
    case VB_AZURE_BLUET: return "minecraft:azure_bluet";
    case VB_CORNFLOWER: return "minecraft:cornflower";
    case VB_SNOW_BLOCK: return "minecraft:snow_block";
    case VB_SNOW_LAYER: return "minecraft:snow[layers=1]";
    case VB_CARVED_PUMPKIN: return "minecraft:carved_pumpkin[facing=north]";
    case VB_OAK_FENCE: return "minecraft:oak_fence[east=false,north=false,south=false,waterlogged=false,west=false]";
    case VB_HAY_BLOCK: return "minecraft:hay_block[axis=y]";
    case VB_OAK_PLANKS: return "minecraft:oak_planks";
    case VB_BIRCH_PLANKS: return "minecraft:birch_planks";
    case VB_DARK_OAK_PLANKS: return "minecraft:dark_oak_planks";
    case VB_DARK_OAK_LOG: return "minecraft:dark_oak_log[axis=y]";
    case VB_SPRUCE_LOG: return "minecraft:spruce_log[axis=y]";
    case VB_SPRUCE_LEAVES: return "minecraft:spruce_leaves[distance=1,persistent=true,waterlogged=false]";
    case VB_OAK_LEAVES: return "minecraft:oak_leaves[distance=1,persistent=true,waterlogged=false]";
    case VB_DARK_OAK_LEAVES: return "minecraft:dark_oak_leaves[distance=1,persistent=true,waterlogged=false]";
    case VB_DARK_OAK_FENCE: return "minecraft:dark_oak_fence[east=false,north=false,south=false,waterlogged=false,west=false]";
    case VB_DARK_OAK_STAIRS: return "minecraft:dark_oak_stairs[facing=north,half=bottom,shape=straight,waterlogged=false]";
    case VB_DARK_OAK_SLAB: return "minecraft:dark_oak_slab[type=bottom,waterlogged=false]";
    case VB_GLASS_PANE: return "minecraft:glass_pane[east=true,north=false,south=false,waterlogged=false,west=true]";
    case VB_BOOKSHELF: return "minecraft:bookshelf";
    case VB_COBWEB: return "minecraft:cobweb";
    case VB_TORCH: return "minecraft:torch";
    case VB_COBBLESTONE: return "minecraft:cobblestone";
    case VB_MOSSY_COBBLESTONE: return "minecraft:mossy_cobblestone";
    case VB_INFESTED_COBBLESTONE: return "minecraft:infested_cobblestone";
    case VB_COBBLESTONE_STAIRS: return "minecraft:cobblestone_stairs[facing=north,half=bottom,shape=straight,waterlogged=false]";
    case VB_COBBLESTONE_SLAB: return "minecraft:cobblestone_slab[type=bottom,waterlogged=false]";
    case VB_COBBLESTONE_WALL: return "minecraft:cobblestone_wall[east=none,north=none,south=none,up=true,waterlogged=false,west=none]";
    case VB_STONE_BRICKS: return "minecraft:stone_bricks";
    case VB_CRACKED_STONE_BRICKS: return "minecraft:cracked_stone_bricks";
    case VB_MOSSY_STONE_BRICKS: return "minecraft:mossy_stone_bricks";
    case VB_STONE_BRICK_STAIRS: return "minecraft:stone_brick_stairs[facing=east,half=bottom,shape=straight,waterlogged=false]";
    case VB_LAVA: return "minecraft:lava[level=0]";
    case VB_IRON_BARS: return "minecraft:iron_bars[east=false,north=false,south=false,waterlogged=false,west=false]";
    case VB_CHEST: return "minecraft:chest[facing=north,type=single,waterlogged=false]";
    case VB_TRAPPED_CHEST: return "minecraft:trapped_chest[facing=north,type=single,waterlogged=false]";
    case VB_GREEN_WOOL: return "minecraft:green_wool";
    case VB_ORANGE_WOOL: return "minecraft:orange_wool";
    case VB_RED_WOOL: return "minecraft:red_wool";
    case VB_WHITE_WOOL: return "minecraft:white_wool";
    case VB_RED_CARPET: return "minecraft:red_carpet";
    case VB_WHITE_CARPET: return "minecraft:white_carpet";
    case VB_WHITE_WALL_BANNER: return "minecraft:white_wall_banner[facing=north]";
    case VB_TNT: return "minecraft:tnt[unstable=false]";
    case VB_END_PORTAL_FRAME: return "minecraft:end_portal_frame[eye=true,facing=north]";
    case VB_END_PORTAL: return "minecraft:end_portal";
    case VB_END_STONE: return "minecraft:end_stone";
    case VB_OBSIDIAN: return "minecraft:obsidian";
    case VB_BEDROCK: return "minecraft:bedrock";
    case VB_COUNT: break;
    }
    return "minecraft:air";
}

static const char *vblock_entity_state_name(VBlock b)
{
    switch (b) {
    case VB_CARVED_PUMPKIN: return "minecraft:carved_pumpkin";
    case VB_TNT: return "minecraft:tnt";
    case VB_DIRT: return "minecraft:dirt";
    case VB_GRASS_BLOCK: return "minecraft:grass_block";
    case VB_SNOW_BLOCK: return "minecraft:snow_block";
    case VB_END_STONE: return "minecraft:end_stone";
    case VB_COBBLESTONE: return "minecraft:cobblestone";
    case VB_STONE_BRICKS: return "minecraft:stone_bricks";
    default: break;
    }
    return "minecraft:air";
}

static const char *ventity_id(VEntityType type)
{
    switch (type) {
    case VE_ENDERMAN: return "minecraft:enderman";
    case VE_SNOW_GOLEM: return "minecraft:snow_golem";
    case VE_SKELETON: return "minecraft:skeleton";
    case VE_CREEPER: return "minecraft:creeper";
    case VE_END_CRYSTAL: return "minecraft:end_crystal";
    case VE_DRAGON: return "minecraft:ender_dragon";
    case VE_COUNT: break;
    }
    return "minecraft:pig";
}

static LocalGrid grid_create(int sx, int sy, int sz, const char *name, const char *biome)
{
    LocalGrid g;
    memset(&g, 0, sizeof(g));
    g.sx = sx;
    g.sy = sy;
    g.sz = sz;
    snprintf(g.name, sizeof(g.name), "%s", name);
    snprintf(g.biome, sizeof(g.biome), "%s", biome);
    snprintf(g.source, sizeof(g.source), "%s", "generated");
    size_t volume = (size_t)sx * (size_t)sy * (size_t)sz;
    g.blocks = (VBlock *)calloc(volume, sizeof(g.blocks[0]));
    g.state_ids = (uint16_t *)calloc(volume, sizeof(g.state_ids[0]));
    g.state_palette_cap = 512;
    g.state_palette = (char (*)[160])calloc((size_t)g.state_palette_cap, sizeof(g.state_palette[0]));
    if (!g.blocks || !g.state_ids || !g.state_palette) {
        fprintf(stderr, "out of memory while allocating local voxel grid\n");
        exit(2);
    }
    return g;
}

typedef struct {
    const uint8_t *data;
    size_t len;
    size_t pos;
    bool ok;
} NbtReader;

static uint8_t nr_u8(NbtReader *r)
{
    if (!r->ok || r->pos >= r->len) {
        r->ok = false;
        return 0;
    }
    return r->data[r->pos++];
}

static int16_t nr_i16(NbtReader *r)
{
    int v = ((int)nr_u8(r) << 8) | (int)nr_u8(r);
    return (int16_t)v;
}

static int32_t nr_i32(NbtReader *r)
{
    uint32_t v = ((uint32_t)nr_u8(r) << 24) |
                 ((uint32_t)nr_u8(r) << 16) |
                 ((uint32_t)nr_u8(r) << 8) |
                 (uint32_t)nr_u8(r);
    return (int32_t)v;
}

static char *nr_string_alloc(NbtReader *r)
{
    int len = nr_i16(r);
    if (len < 0 || r->pos + (size_t)len > r->len) {
        r->ok = false;
        return NULL;
    }
    char *s = (char *)malloc((size_t)len + 1);
    if (!s) {
        r->ok = false;
        return NULL;
    }
    memcpy(s, r->data + r->pos, (size_t)len);
    s[len] = '\0';
    r->pos += (size_t)len;
    return s;
}

static void nr_skip(NbtReader *r, int type);

static void nr_skip_list(NbtReader *r)
{
    int elem_type = nr_u8(r);
    int32_t count = nr_i32(r);
    for (int32_t i = 0; r->ok && i < count; ++i) {
        nr_skip(r, elem_type);
    }
}

static void nr_skip_compound(NbtReader *r)
{
    while (r->ok) {
        int type = nr_u8(r);
        if (type == 0) {
            return;
        }
        char *name = nr_string_alloc(r);
        free(name);
        nr_skip(r, type);
    }
}

static void nr_skip(NbtReader *r, int type)
{
    static int skip_depth = 0;
    if (skip_depth > 96) {
        r->ok = false;
        return;
    }
    skip_depth++;
    switch (type) {
    case 0: break;
    case 1: (void)nr_u8(r); break;
    case 2: (void)nr_i16(r); break;
    case 3: (void)nr_i32(r); break;
    case 4: for (int i = 0; i < 8; ++i) (void)nr_u8(r); break;
    case 5: (void)nr_i32(r); break;
    case 6: for (int i = 0; i < 8; ++i) (void)nr_u8(r); break;
    case 7: {
        int32_t n = nr_i32(r);
        if (n < 0 || r->pos + (size_t)n > r->len) {
            r->ok = false;
        } else {
            r->pos += (size_t)n;
        }
        break;
    }
    case 8: {
        char *s = nr_string_alloc(r);
        free(s);
        break;
    }
    case 9: nr_skip_list(r); break;
    case 10: nr_skip_compound(r); break;
    case 11: {
        int32_t n = nr_i32(r);
        if (n < 0 || r->pos + (size_t)n * 4U > r->len) {
            r->ok = false;
        } else {
            r->pos += (size_t)n * 4U;
        }
        break;
    }
    case 12: {
        int32_t n = nr_i32(r);
        if (n < 0 || r->pos + (size_t)n * 8U > r->len) {
            r->ok = false;
        } else {
            r->pos += (size_t)n * 8U;
        }
        break;
    }
    default:
        r->ok = false;
        break;
    }
    skip_depth--;
}

static Buf read_file_bytes(const char *path)
{
    Buf b = {0};
    b.ok = false;
    FILE *f = fopen(path, "rb");
    if (!f) {
        return b;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return b;
    }
    long size = ftell(f);
    if (size < 0) {
        fclose(f);
        return b;
    }
    rewind(f);
    b.data = (uint8_t *)malloc((size_t)size);
    if (!b.data) {
        fclose(f);
        return b;
    }
    b.len = fread(b.data, 1, (size_t)size, f);
    b.cap = b.len;
    b.ok = b.len == (size_t)size;
    fclose(f);
    if (!b.ok) {
        buf_free(&b);
    }
    return b;
}

static Buf gzip_unstore(const uint8_t *data, size_t len)
{
    Buf out = {0};
    out.ok = true;
    if (len < 18 || data[0] != 0x1f || data[1] != 0x8b || data[2] != 8) {
        out.ok = false;
        return out;
    }
    size_t pos = 10;
    while (pos + 8 <= len) {
        uint8_t header = data[pos++];
        int final = header & 1;
        int type = (header >> 1) & 3;
        if (type != 0 || pos + 4 > len) {
            out.ok = false;
            break;
        }
        uint16_t block_len = (uint16_t)data[pos] | ((uint16_t)data[pos + 1] << 8);
        uint16_t nlen = (uint16_t)data[pos + 2] | ((uint16_t)data[pos + 3] << 8);
        pos += 4;
        if ((uint16_t)~block_len != nlen || pos + block_len > len) {
            out.ok = false;
            break;
        }
        buf_bytes(&out, data + pos, block_len);
        pos += block_len;
        if (final) {
            break;
        }
    }
    if (!out.ok) {
        buf_free(&out);
    }
    return out;
}

static VBlock block_from_state_name(const char *name)
{
    if (!name) return VB_AIR;
    char base[128];
    size_t n = strcspn(name, "[");
    if (n >= sizeof(base)) n = sizeof(base) - 1;
    memcpy(base, name, n);
    base[n] = '\0';
    if (!strcmp(base, "minecraft:air") || !strcmp(base, "minecraft:void_air") || !strcmp(base, "minecraft:cave_air")) return VB_AIR;
    if (!strcmp(base, "minecraft:dirt")) return VB_DIRT;
    if (!strcmp(base, "minecraft:stone")) return VB_STONE;
    if (!strcmp(base, "minecraft:sand")) return VB_SAND;
    if (!strcmp(base, "minecraft:grass_block")) return VB_GRASS_BLOCK;
    if (!strcmp(base, "minecraft:short_grass")) return VB_SHORT_GRASS;
    if (!strcmp(base, "minecraft:dandelion")) return VB_DANDELION;
    if (!strcmp(base, "minecraft:poppy")) return VB_POPPY;
    if (!strcmp(base, "minecraft:oxeye_daisy")) return VB_OXEYE_DAISY;
    if (!strcmp(base, "minecraft:azure_bluet")) return VB_AZURE_BLUET;
    if (!strcmp(base, "minecraft:cornflower")) return VB_CORNFLOWER;
    if (!strcmp(base, "minecraft:snow_block")) return VB_SNOW_BLOCK;
    if (!strcmp(base, "minecraft:snow")) return VB_SNOW_LAYER;
    if (!strcmp(base, "minecraft:carved_pumpkin") || !strcmp(base, "minecraft:pumpkin")) return VB_CARVED_PUMPKIN;
    if (!strcmp(base, "minecraft:oak_fence") || !strcmp(base, "minecraft:dark_oak_fence")) return VB_OAK_FENCE;
    if (!strcmp(base, "minecraft:hay_block")) return VB_HAY_BLOCK;
    if (!strcmp(base, "minecraft:oak_planks")) return VB_OAK_PLANKS;
    if (!strcmp(base, "minecraft:birch_planks")) return VB_BIRCH_PLANKS;
    if (!strcmp(base, "minecraft:dark_oak_planks")) return VB_DARK_OAK_PLANKS;
    if (!strcmp(base, "minecraft:dark_oak_log")) return VB_DARK_OAK_LOG;
    if (!strcmp(base, "minecraft:spruce_log")) return VB_SPRUCE_LOG;
    if (!strcmp(base, "minecraft:spruce_leaves")) return VB_SPRUCE_LEAVES;
    if (!strcmp(base, "minecraft:oak_leaves")) return VB_OAK_LEAVES;
    if (!strcmp(base, "minecraft:dark_oak_leaves")) return VB_DARK_OAK_LEAVES;
    if (!strcmp(base, "minecraft:dark_oak_fence")) return VB_DARK_OAK_FENCE;
    if (!strcmp(base, "minecraft:dark_oak_stairs")) return VB_DARK_OAK_STAIRS;
    if (!strcmp(base, "minecraft:dark_oak_slab")) return VB_DARK_OAK_SLAB;
    if (!strcmp(base, "minecraft:glass_pane")) return VB_GLASS_PANE;
    if (!strcmp(base, "minecraft:bookshelf")) return VB_BOOKSHELF;
    if (!strcmp(base, "minecraft:cobweb")) return VB_COBWEB;
    if (!strcmp(base, "minecraft:torch") || !strcmp(base, "minecraft:wall_torch")) return VB_TORCH;
    if (!strcmp(base, "minecraft:jigsaw") || !strcmp(base, "minecraft:structure_block")) return VB_AIR;
    if (!strcmp(base, "minecraft:mossy_cobblestone")) return VB_MOSSY_COBBLESTONE;
    if (!strcmp(base, "minecraft:infested_cobblestone")) return VB_INFESTED_COBBLESTONE;
    if (!strcmp(base, "minecraft:cobblestone_stairs")) return VB_COBBLESTONE_STAIRS;
    if (!strcmp(base, "minecraft:cobblestone_slab")) return VB_COBBLESTONE_SLAB;
    if (!strcmp(base, "minecraft:cobblestone_wall")) return VB_COBBLESTONE_WALL;
    if (!strcmp(base, "minecraft:stone_bricks")) return VB_STONE_BRICKS;
    if (!strcmp(base, "minecraft:cracked_stone_bricks")) return VB_CRACKED_STONE_BRICKS;
    if (!strcmp(base, "minecraft:mossy_stone_bricks")) return VB_MOSSY_STONE_BRICKS;
    if (!strcmp(base, "minecraft:stone_brick_stairs")) return VB_STONE_BRICK_STAIRS;
    if (!strcmp(base, "minecraft:lava")) return VB_LAVA;
    if (!strcmp(base, "minecraft:iron_bars")) return VB_IRON_BARS;
    if (!strcmp(base, "minecraft:chest")) return VB_CHEST;
    if (!strcmp(base, "minecraft:trapped_chest")) return VB_TRAPPED_CHEST;
    if (!strcmp(base, "minecraft:green_wool")) return VB_GREEN_WOOL;
    if (!strcmp(base, "minecraft:orange_wool")) return VB_ORANGE_WOOL;
    if (!strcmp(base, "minecraft:red_wool")) return VB_RED_WOOL;
    if (!strcmp(base, "minecraft:white_wool")) return VB_WHITE_WOOL;
    if (!strcmp(base, "minecraft:red_carpet")) return VB_RED_CARPET;
    if (!strcmp(base, "minecraft:white_carpet")) return VB_WHITE_CARPET;
    if (!strcmp(base, "minecraft:white_wall_banner")) return VB_WHITE_WALL_BANNER;
    if (!strcmp(base, "minecraft:tnt")) return VB_TNT;
    if (!strcmp(base, "minecraft:end_portal_frame")) return VB_END_PORTAL_FRAME;
    if (!strcmp(base, "minecraft:end_portal")) return VB_END_PORTAL;
    if (!strcmp(base, "minecraft:end_stone")) return VB_END_STONE;
    if (!strcmp(base, "minecraft:obsidian")) return VB_OBSIDIAN;
    if (!strcmp(base, "minecraft:bedrock")) return VB_BEDROCK;
    return VB_COBBLESTONE;
}

static char *parse_palette_state_name(NbtReader *r)
{
    char *name_value = NULL;
    char props[256] = {0};
    while (r->ok) {
        int type = nr_u8(r);
        if (type == 0) {
            break;
        }
        char *name = nr_string_alloc(r);
        if (!name) {
            break;
        }
        if (type == 8 && !strcmp(name, "Name")) {
            name_value = nr_string_alloc(r);
        } else if (type == 10 && !strcmp(name, "Properties")) {
            bool first = true;
            while (r->ok) {
                int ptype = nr_u8(r);
                if (ptype == 0) {
                    break;
                }
                char *pname = nr_string_alloc(r);
                if (!pname) {
                    break;
                }
                if (ptype == 8) {
                    char *pvalue = nr_string_alloc(r);
                    if (pvalue) {
                        size_t used = strlen(props);
                        if (used + 1 < sizeof(props)) {
                            snprintf(props + used, sizeof(props) - used, "%s%s=%s",
                                     first ? "" : ",", pname, pvalue);
                            first = false;
                        }
                    }
                    free(pvalue);
                } else {
                    nr_skip(r, ptype);
                }
                free(pname);
            }
        } else {
            nr_skip(r, type);
        }
        free(name);
    }
    if (name_value && props[0]) {
        size_t need = strlen(name_value) + strlen(props) + 3;
        char *full = (char *)malloc(need);
        if (full) {
            snprintf(full, need, "%s[%s]", name_value, props);
            free(name_value);
            name_value = full;
        }
    }
    return name_value;
}

static bool parse_structure_size(NbtReader *r, int *sx, int *sy, int *sz)
{
    int elem_type = nr_u8(r);
    int32_t count = nr_i32(r);
    if (elem_type != 3 || count < 3) {
        nr_skip(r, 9);
        return false;
    }
    *sx = nr_i32(r);
    *sy = nr_i32(r);
    *sz = nr_i32(r);
    for (int32_t i = 3; i < count; ++i) {
        (void)nr_i32(r);
    }
    return r->ok;
}

static bool parse_structure_palette(NbtReader *r, VBlock *palette, char state_names[][160], int *palette_count, int max_palette)
{
    int elem_type = nr_u8(r);
    int32_t count = nr_i32(r);
    if (elem_type != 10 || count < 0 || count > max_palette) {
        r->ok = false;
        return false;
    }
    for (int32_t i = 0; i < count; ++i) {
        char *name = parse_palette_state_name(r);
        palette[i] = block_from_state_name(name);
        if (name && (!strncmp(name, "minecraft:jigsaw", 16) ||
                     !strncmp(name, "minecraft:structure_block", 25))) {
            snprintf(state_names[i], 160, "%s", vblock_state(VB_AIR));
        } else {
            snprintf(state_names[i], 160, "%s", name ? name : vblock_state(palette[i]));
        }
        free(name);
    }
    *palette_count = (int)count;
    return r->ok;
}

static bool parse_structure_blocks(NbtReader *r, LocalGrid *g, const VBlock *palette, char state_names[][160], int palette_count)
{
    int elem_type = nr_u8(r);
    int32_t count = nr_i32(r);
    if (elem_type != 10 || count < 0) {
        r->ok = false;
        return false;
    }
    for (int32_t i = 0; r->ok && i < count; ++i) {
        int pos[3] = {-1, -1, -1};
        int state = 0;
        while (r->ok) {
            int type = nr_u8(r);
            if (type == 0) {
                break;
            }
            char *name = nr_string_alloc(r);
            if (!name) {
                break;
            }
            if (type == 9 && !strcmp(name, "pos")) {
                int et = nr_u8(r);
                int32_t n = nr_i32(r);
                if (et == 3 && n >= 3) {
                    pos[0] = nr_i32(r);
                    pos[1] = nr_i32(r);
                    pos[2] = nr_i32(r);
                    for (int32_t k = 3; k < n; ++k) {
                        (void)nr_i32(r);
                    }
                } else {
                    for (int32_t k = 0; k < n; ++k) {
                        nr_skip(r, et);
                    }
                }
            } else if (type == 3 && !strcmp(name, "state")) {
                state = nr_i32(r);
            } else {
                nr_skip(r, type);
            }
            free(name);
        }
        if (state >= 0 && state < palette_count && pos[0] >= 0) {
            grid_set_state(g, pos[0], pos[1], pos[2], palette[state], state_names[state]);
        }
    }
    return r->ok;
}

static bool load_structure_nbt_grid(const char *path, const char *name, const char *biome, LocalGrid *out)
{
    Buf gz = read_file_bytes(path);
    if (!gz.ok) {
        return false;
    }
    Buf raw = {0};
    if (gz.len > 0 && gz.data[0] == 10) {
        raw = gz;
        gz.data = NULL;
        gz.len = gz.cap = 0;
        gz.ok = false;
    } else {
        raw = gzip_unstore(gz.data, gz.len);
        buf_free(&gz);
    }
    if (!raw.ok) {
        char raw_path[512];
        snprintf(raw_path, sizeof(raw_path), "%s.raw", path);
        raw = read_file_bytes(raw_path);
    }
    if (!raw.ok) {
        return false;
    }

    NbtReader r = {raw.data, raw.len, 0, true};
    int root_type = nr_u8(&r);
    char *root_name = nr_string_alloc(&r);
    free(root_name);
    if (root_type != 10 || !r.ok) {
        buf_free(&raw);
        return false;
    }

    int sx = 0, sy = 0, sz = 0;
    VBlock palette[256];
    char state_names[256][160];
    int palette_count = 0;
    size_t blocks_payload_pos = 0;
    int blocks_payload_type = 0;
    bool have_size = false;
    bool have_palette = false;

    while (r.ok) {
        int type = nr_u8(&r);
        if (type == 0) {
            break;
        }
        char *tag_name = nr_string_alloc(&r);
        if (!tag_name) {
            break;
        }
        if (type == 9 && !strcmp(tag_name, "size")) {
            have_size = parse_structure_size(&r, &sx, &sy, &sz);
        } else if (type == 9 && !strcmp(tag_name, "palette")) {
            have_palette = parse_structure_palette(&r, palette, state_names, &palette_count, ARRAY_LEN(palette));
        } else if (type == 9 && !strcmp(tag_name, "blocks")) {
            blocks_payload_pos = r.pos;
            blocks_payload_type = type;
            nr_skip(&r, type);
        } else {
            nr_skip(&r, type);
        }
        free(tag_name);
        if (have_size && have_palette && blocks_payload_pos > 0) {
            break;
        }
    }

    bool ok = false;
    if (r.ok && have_size && have_palette && blocks_payload_pos > 0 && sx > 0 && sy > 0 && sz > 0) {
        LocalGrid g = grid_create(sx, sy, sz, name, biome);
        snprintf(g.source, sizeof(g.source), "%s", path);
        NbtReader br = {raw.data, raw.len, blocks_payload_pos, true};
        ok = parse_structure_blocks(&br, &g, palette, state_names, palette_count);
        if (ok) {
            *out = g;
        } else {
            grid_free(&g);
        }
        (void)blocks_payload_type;
    }

    buf_free(&raw);
    return ok;
}

static void grid_free(LocalGrid *g)
{
    free(g->blocks);
    free(g->state_ids);
    free(g->state_palette);
    memset(g, 0, sizeof(*g));
}

static int grid_idx(const LocalGrid *g, int x, int y, int z)
{
    return (y * g->sz + z) * g->sx + x;
}

static bool grid_in_bounds(const LocalGrid *g, int x, int y, int z)
{
    return x >= 0 && x < g->sx && y >= 0 && y < g->sy && z >= 0 && z < g->sz;
}

static void grid_set(LocalGrid *g, int x, int y, int z, VBlock block)
{
    if (grid_in_bounds(g, x, y, z)) {
        int idx = grid_idx(g, x, y, z);
        g->blocks[idx] = block;
        g->state_ids[idx] = 0;
    }
}

static uint16_t grid_intern_state(LocalGrid *g, const char *state)
{
    if (!state || !state[0]) {
        return 0;
    }
    for (int i = 0; i < g->state_palette_count; ++i) {
        if (!strcmp(g->state_palette[i], state)) {
            return (uint16_t)(i + 1);
        }
    }
    if (g->state_palette_count >= g->state_palette_cap) {
        return 0;
    }
    snprintf(g->state_palette[g->state_palette_count], sizeof(g->state_palette[0]), "%s", state);
    g->state_palette_count++;
    return (uint16_t)g->state_palette_count;
}

static void grid_set_state(LocalGrid *g, int x, int y, int z, VBlock block, const char *state)
{
    if (grid_in_bounds(g, x, y, z)) {
        int idx = grid_idx(g, x, y, z);
        g->blocks[idx] = block;
        g->state_ids[idx] = grid_intern_state(g, state);
    }
}

static const char *grid_cell_state(const LocalGrid *g, int x, int y, int z)
{
    if (!grid_in_bounds(g, x, y, z)) {
        return vblock_state(VB_AIR);
    }
    int idx = grid_idx(g, x, y, z);
    uint16_t sid = g->state_ids ? g->state_ids[idx] : 0;
    if (sid > 0 && sid <= (uint16_t)g->state_palette_count) {
        return g->state_palette[sid - 1];
    }
    return vblock_state(g->blocks[idx]);
}

static VBlock grid_get(const LocalGrid *g, int x, int y, int z)
{
    if (!grid_in_bounds(g, x, y, z)) {
        return VB_AIR;
    }
    return g->blocks[grid_idx(g, x, y, z)];
}

static uint32_t grid_count_block(const LocalGrid *g, VBlock block)
{
    uint32_t count = 0;
    size_t volume = (size_t)g->sx * (size_t)g->sy * (size_t)g->sz;
    for (size_t i = 0; i < volume; ++i) {
        if (g->blocks[i] == block) {
            count++;
        }
    }
    return count;
}

static uint32_t grid_remove_blocks(LocalGrid *g, VBlock block, uint32_t max_remove)
{
    uint32_t removed = 0;
    size_t volume = (size_t)g->sx * (size_t)g->sy * (size_t)g->sz;
    for (size_t i = 0; i < volume && removed < max_remove; ++i) {
        if (g->blocks[i] == block) {
            g->blocks[i] = VB_AIR;
            removed++;
        }
    }
    return removed;
}

static bool grid_block_is_solid(VBlock block)
{
    return block != VB_AIR && block != VB_END_PORTAL && !grid_block_is_vegetation(block);
}

static bool grid_entity_set_position(LocalGrid *g, VEntityType type, double x, double y, double z)
{
    for (int i = 0; i < g->entity_count; ++i) {
        if (g->entities[i].type == type) {
            g->entities[i].x = x;
            g->entities[i].y = y;
            g->entities[i].z = z;
            return true;
        }
    }
    return false;
}

static bool grid_entity_set_carried_block(LocalGrid *g, VEntityType type, VBlock carried_block)
{
    for (int i = 0; i < g->entity_count; ++i) {
        if (g->entities[i].type == type) {
            g->entities[i].carried_block = carried_block;
            return true;
        }
    }
    return false;
}

static uint32_t grid_apply_explosion(LocalGrid *g, double cx, double cy, double cz, double radius)
{
    uint32_t destroyed = 0;
    double r2 = radius * radius;
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                VBlock b = grid_get(g, x, y, z);
                if (b == VB_AIR || b == VB_BEDROCK || b == VB_OBSIDIAN ||
                    b == VB_END_PORTAL || b == VB_END_PORTAL_FRAME) {
                    continue;
                }
                double dx = ((double)x + 0.5) - cx;
                double dy = ((double)y + 0.5) - cy;
                double dz = ((double)z + 0.5) - cz;
                double d2 = dx * dx + dy * dy + dz * dz;
                if (d2 <= r2) {
                    grid_set(g, x, y, z, VB_AIR);
                    destroyed++;
                }
            }
        }
    }
    return destroyed;
}

static bool grid_air_connected(const LocalGrid *g,
                               int sx, int sy, int sz,
                               int tx, int ty, int tz)
{
    if (!grid_in_bounds(g, sx, sy, sz) || !grid_in_bounds(g, tx, ty, tz)) {
        return false;
    }
    if (grid_block_is_solid(grid_get(g, sx, sy, sz)) ||
        grid_block_is_solid(grid_get(g, tx, ty, tz))) {
        return false;
    }
    size_t volume = (size_t)g->sx * (size_t)g->sy * (size_t)g->sz;
    uint8_t *seen = (uint8_t *)calloc(volume, 1);
    int *queue = (int *)malloc(volume * sizeof(queue[0]));
    if (!seen || !queue) {
        free(seen);
        free(queue);
        return false;
    }
    int head = 0;
    int tail = 0;
    int start = grid_idx(g, sx, sy, sz);
    seen[start] = 1;
    queue[tail++] = start;
    bool connected = false;
    const int dirs[6][3] = {
        {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
        {0, -1, 0}, {0, 0, 1}, {0, 0, -1}
    };
    while (head < tail) {
        int idx = queue[head++];
        int x = idx % g->sx;
        int yz = idx / g->sx;
        int z = yz % g->sz;
        int y = yz / g->sz;
        if (x == tx && y == ty && z == tz) {
            connected = true;
            break;
        }
        for (int d = 0; d < 6; ++d) {
            int nx = x + dirs[d][0];
            int ny = y + dirs[d][1];
            int nz = z + dirs[d][2];
            if (!grid_in_bounds(g, nx, ny, nz)) {
                continue;
            }
            int ni = grid_idx(g, nx, ny, nz);
            if (!seen[ni] && !grid_block_is_solid(grid_get(g, nx, ny, nz))) {
                seen[ni] = 1;
                queue[tail++] = ni;
            }
        }
    }
    free(seen);
    free(queue);
    return connected;
}

static void grid_box(LocalGrid *g, int x0, int y0, int z0, int x1, int y1, int z1, VBlock block)
{
    for (int y = y0; y <= y1; ++y) {
        for (int z = z0; z <= z1; ++z) {
            for (int x = x0; x <= x1; ++x) {
                grid_set(g, x, y, z, block);
            }
        }
    }
}

static void grid_copy_into(LocalGrid *dst, const LocalGrid *src, int ox, int oy, int oz, bool skip_air)
{
    for (int y = 0; y < src->sy; ++y) {
        for (int z = 0; z < src->sz; ++z) {
            for (int x = 0; x < src->sx; ++x) {
                VBlock b = grid_get(src, x, y, z);
                if (skip_air && b == VB_AIR) {
                    continue;
                }
                grid_set_state(dst, ox + x, oy + y, oz + z, b, grid_cell_state(src, x, y, z));
            }
        }
    }
}

static bool grid_remove_first_block(LocalGrid *g, VBlock block, int *rx, int *ry, int *rz)
{
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                if (grid_get(g, x, y, z) == block) {
                    grid_set(g, x, y, z, VB_AIR);
                    if (rx) *rx = x;
                    if (ry) *ry = y;
                    if (rz) *rz = z;
                    return true;
                }
            }
        }
    }
    return false;
}

static bool grid_block_is_vegetation(VBlock block)
{
    return block == VB_SHORT_GRASS ||
           block == VB_DANDELION ||
           block == VB_POPPY ||
           block == VB_OXEYE_DAISY ||
           block == VB_AZURE_BLUET ||
           block == VB_CORNFLOWER ||
           block == VB_SNOW_LAYER;
}

static int grid_surface_y_at(const LocalGrid *g, int x, int z)
{
    if (x < 0 || x >= g->sx || z < 0 || z >= g->sz) {
        return 0;
    }
    for (int y = g->sy - 1; y >= 0; --y) {
        VBlock block = grid_get(g, x, y, z);
        if (block != VB_AIR && !grid_block_is_vegetation(block)) {
            return y;
        }
    }
    return 0;
}

static void grid_set_terrain_height(LocalGrid *g, int x, int z, int h, VBlock top, VBlock filler)
{
    if (x < 0 || x >= g->sx || z < 0 || z >= g->sz) {
        return;
    }
    if (h < 1) h = 1;
    if (h >= g->sy - 2) h = g->sy - 3;
    for (int y = 0; y < h; ++y) {
        grid_set(g, x, y, z, filler);
    }
    grid_set(g, x, h, z, top);
    for (int y = h + 1; y < g->sy; ++y) {
        grid_set(g, x, y, z, VB_AIR);
    }
}

static uint32_t scene_hash(uint64_t seed, int x, int z)
{
    uint64_t h = seed;
    h ^= (uint64_t)(uint32_t)x * UINT64_C(0x9e3779b185ebca87);
    h ^= (uint64_t)(uint32_t)z * UINT64_C(0xc2b2ae3d27d4eb4f);
    h ^= h >> 33;
    h *= UINT64_C(0xff51afd7ed558ccd);
    h ^= h >> 33;
    return (uint32_t)(h >> 32);
}

static double scene_value_noise(uint64_t seed, int x, int z, int scale)
{
    int x0 = x >= 0 ? x / scale : (x - scale + 1) / scale;
    int z0 = z >= 0 ? z / scale : (z - scale + 1) / scale;
    double fx = (double)(x - x0 * scale) / (double)scale;
    double fz = (double)(z - z0 * scale) / (double)scale;
    fx = fx * fx * (3.0 - 2.0 * fx);
    fz = fz * fz * (3.0 - 2.0 * fz);
    double v00 = (double)(scene_hash(seed, x0, z0) & 65535U) / 65535.0;
    double v10 = (double)(scene_hash(seed, x0 + 1, z0) & 65535U) / 65535.0;
    double v01 = (double)(scene_hash(seed, x0, z0 + 1) & 65535U) / 65535.0;
    double v11 = (double)(scene_hash(seed, x0 + 1, z0 + 1) & 65535U) / 65535.0;
    double a = v00 + (v10 - v00) * fx;
    double b = v01 + (v11 - v01) * fx;
    return a + (b - a) * fz;
}

static int scene_terrain_height(uint64_t seed, int x, int z, int base_y, int amplitude)
{
    double n = scene_value_noise(seed, x, z, 18) * 0.65 + scene_value_noise(seed ^ UINT64_C(0x517cc1b727220a95), x, z, 7) * 0.35;
    int h = base_y + (int)floor((n - 0.5) * (double)amplitude);
    if (h < 1) h = 1;
    return h;
}

static void build_seeded_terrain(LocalGrid *g, uint64_t seed, bool snowy, int base_y, int amplitude)
{
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            int h = scene_terrain_height(seed, x, z, base_y, amplitude);
            if (h >= g->sy - 4) h = g->sy - 5;
            for (int y = 0; y < h; ++y) {
                grid_set(g, x, y, z, VB_DIRT);
            }
            grid_set(g, x, h, z, snowy ? VB_SNOW_BLOCK : VB_GRASS_BLOCK);
            if (snowy && h + 1 < g->sy && (scene_hash(seed ^ UINT64_C(0x8dd7beef), x, z) % 5U) != 0U) {
                grid_set(g, x, h + 1, z, VB_SNOW_LAYER);
            }
        }
    }
}

static void flatten_terrain_patch(LocalGrid *g, int x0, int z0, int x1, int z1, int y, VBlock top)
{
    if (x0 < 0) x0 = 0;
    if (z0 < 0) z0 = 0;
    if (x1 >= g->sx) x1 = g->sx - 1;
    if (z1 >= g->sz) z1 = g->sz - 1;
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            for (int yy = 0; yy < y; ++yy) {
                grid_set(g, x, yy, z, VB_DIRT);
            }
            grid_set(g, x, y, z, top);
            for (int yy = y + 1; yy < g->sy; ++yy) {
                grid_set(g, x, yy, z, VB_AIR);
            }
        }
    }
}

typedef enum {
    OUTPOST_BIOME_DESERT,
    OUTPOST_BIOME_PLAINS,
    OUTPOST_BIOME_SAVANNA,
    OUTPOST_BIOME_SNOWY_PLAINS,
    OUTPOST_BIOME_TAIGA,
    OUTPOST_BIOME_MOUNTAIN,
    OUTPOST_BIOME_GROVE
} OutpostReplayBiome;

static OutpostReplayBiome choose_outpost_replay_biome(uint64_t seed, int node)
{
    uint32_t h = scene_hash(seed ^ UINT64_C(0x0a770057), node, (int)(seed & 0xffff));
    switch (h % 7U) {
    case 0: return OUTPOST_BIOME_DESERT;
    case 1: return OUTPOST_BIOME_PLAINS;
    case 2: return OUTPOST_BIOME_SAVANNA;
    case 3: return OUTPOST_BIOME_SNOWY_PLAINS;
    case 4: return OUTPOST_BIOME_TAIGA;
    case 5: return OUTPOST_BIOME_MOUNTAIN;
    default: return OUTPOST_BIOME_GROVE;
    }
}

static const char *outpost_replay_biome_id(OutpostReplayBiome biome)
{
    switch (biome) {
    case OUTPOST_BIOME_DESERT: return "minecraft:desert";
    case OUTPOST_BIOME_PLAINS: return "minecraft:plains";
    case OUTPOST_BIOME_SAVANNA: return "minecraft:savanna";
    case OUTPOST_BIOME_SNOWY_PLAINS: return "minecraft:snowy_plains";
    case OUTPOST_BIOME_TAIGA: return "minecraft:taiga";
    case OUTPOST_BIOME_MOUNTAIN: return "minecraft:windswept_hills";
    case OUTPOST_BIOME_GROVE: return "minecraft:grove";
    }
    return "minecraft:plains";
}

static bool outpost_biome_is_snowy(OutpostReplayBiome biome)
{
    return biome == OUTPOST_BIOME_SNOWY_PLAINS || biome == OUTPOST_BIOME_GROVE;
}

static VBlock outpost_biome_top_block(OutpostReplayBiome biome)
{
    switch (biome) {
    case OUTPOST_BIOME_DESERT: return VB_SAND;
    case OUTPOST_BIOME_SNOWY_PLAINS:
    case OUTPOST_BIOME_GROVE: return VB_SNOW_BLOCK;
    default: return VB_GRASS_BLOCK;
    }
}

static VBlock outpost_biome_filler_block(OutpostReplayBiome biome, int y, int h)
{
    if (biome == OUTPOST_BIOME_DESERT) {
        return VB_SAND;
    }
    if ((biome == OUTPOST_BIOME_MOUNTAIN || biome == OUTPOST_BIOME_GROVE) && y > h - 4) {
        return VB_STONE;
    }
    return VB_DIRT;
}

static void build_seeded_outpost_terrain(LocalGrid *g, uint64_t seed, OutpostReplayBiome biome)
{
    int amplitude = biome == OUTPOST_BIOME_MOUNTAIN || biome == OUTPOST_BIOME_GROVE ? 16 : 10;
    int base_y = biome == OUTPOST_BIOME_MOUNTAIN || biome == OUTPOST_BIOME_GROVE ? 17 : 12;
    VBlock top = outpost_biome_top_block(biome);
    int cx = g->sx / 2;
    int cz = g->sz / 2;
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            double broad = scene_value_noise(seed ^ UINT64_C(0x71321), x, z, 34);
            double mid = scene_value_noise(seed ^ UINT64_C(0x991117), x, z, 15);
            int ridge = (x - cx) / 28 - (z - cz) / 38;
            int dist = abs(x - cx) + abs(z - cz);
            int mound = dist < 72 ? (72 - dist) / 18 : 0;
            int h = base_y + (int)floor(((broad - 0.5) * 0.72 + (mid - 0.5) * 0.28) * (double)amplitude) + ridge + mound;
            if (biome == OUTPOST_BIOME_DESERT) {
                h -= 2;
            }
            if (h >= g->sy - 6) h = g->sy - 7;
            if (h < 3) h = 3;
            for (int y = 0; y < h; ++y) {
                grid_set(g, x, y, z, outpost_biome_filler_block(biome, y, h));
            }
            grid_set(g, x, h, z, top);
        }
    }
}

static void grade_outpost_footprint(LocalGrid *g, OutpostReplayBiome biome,
                                    int cx, int cz, int rx, int rz, int feather, int target_y)
{
    VBlock top = outpost_biome_top_block(biome);
    int x0 = cx - rx - feather;
    int x1 = cx + rx + feather;
    int z0 = cz - rz - feather;
    int z1 = cz + rz + feather;
    if (x0 < 0) x0 = 0;
    if (z0 < 0) z0 = 0;
    if (x1 >= g->sx) x1 = g->sx - 1;
    if (z1 >= g->sz) z1 = g->sz - 1;
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            double nx = fabs((double)(x - cx)) / (double)(rx > 0 ? rx : 1);
            double nz = fabs((double)(z - cz)) / (double)(rz > 0 ? rz : 1);
            double edge = nx > nz ? nx : nz;
            if (edge > 1.0 + (double)feather / (double)((rx > rz ? rx : rz) + 1)) {
                continue;
            }
            int old_h = grid_surface_y_at(g, x, z);
            int new_h = target_y;
            if (edge > 1.0) {
                double t = edge - 1.0;
                double max_t = (double)feather / (double)((rx > rz ? rx : rz) + 1);
                if (max_t > 0.0) {
                    t /= max_t;
                }
                if (t < 0.0) t = 0.0;
                if (t > 1.0) t = 1.0;
                new_h = (int)floor((double)target_y * (1.0 - t) + (double)old_h * t + 0.5);
            }
            VBlock filler = outpost_biome_filler_block(biome, new_h - 1, new_h);
            grid_set_terrain_height(g, x, z, new_h, top, filler);
        }
    }
}

static bool paste_outpost_piece(LocalGrid *g, OutpostReplayBiome biome,
                                const char *path, const char *name,
                                int ox, int oz, int center_x, int center_z,
                                int rx, int rz, int feather, int y_adjust)
{
    int target_y = grid_surface_y_at(g, center_x, center_z);
    grade_outpost_footprint(g, biome, center_x, center_z, rx, rz, feather, target_y);
    return paste_structure_file(g, path, name, g->biome, ox, target_y + y_adjust, oz);
}

static VBlock outpost_random_flower(uint32_t h)
{
    switch (h % 5U) {
    case 0: return VB_DANDELION;
    case 1: return VB_POPPY;
    case 2: return VB_OXEYE_DAISY;
    case 3: return VB_AZURE_BLUET;
    default: return VB_CORNFLOWER;
    }
}

static void add_simple_tree(LocalGrid *g, int x, int z, int y, bool spruce, uint32_t h)
{
    int height = spruce ? 5 + (int)(h % 3U) : 4 + (int)(h % 2U);
    VBlock log = spruce ? VB_SPRUCE_LOG : VB_DARK_OAK_LOG;
    VBlock leaves = spruce ? VB_SPRUCE_LEAVES : VB_OAK_LEAVES;
    for (int yy = 1; yy <= height && y + yy < g->sy; ++yy) {
        grid_set(g, x, y + yy, z, log);
    }
    int top = y + height;
    for (int yy = top - 2; yy <= top + 1; ++yy) {
        if (yy <= y || yy >= g->sy) {
            continue;
        }
        int radius = spruce ? (top - yy + 2) : 2;
        if (radius < 1) radius = 1;
        if (radius > 3) radius = 3;
        for (int zz = z - radius; zz <= z + radius; ++zz) {
            for (int xx = x - radius; xx <= x + radius; ++xx) {
                if (!grid_in_bounds(g, xx, yy, zz) || (xx == x && zz == z && yy <= top)) {
                    continue;
                }
                int d = abs(xx - x) + abs(zz - z);
                if (d <= radius + (spruce ? 0 : 1) && grid_get(g, xx, yy, zz) == VB_AIR) {
                    grid_set(g, xx, yy, zz, leaves);
                }
            }
        }
    }
}

static void add_dark_oak_tree(LocalGrid *g, int x, int z, int y, uint32_t h)
{
    int height = 6 + (int)(h % 3U);
    for (int yy = 1; yy <= height && y + yy < g->sy; ++yy) {
        grid_set(g, x, y + yy, z, VB_DARK_OAK_LOG);
        grid_set(g, x + 1, y + yy, z, VB_DARK_OAK_LOG);
        grid_set(g, x, y + yy, z + 1, VB_DARK_OAK_LOG);
        grid_set(g, x + 1, y + yy, z + 1, VB_DARK_OAK_LOG);
    }
    int top = y + height;
    for (int yy = top - 3; yy <= top + 2; ++yy) {
        if (yy <= y || yy >= g->sy) {
            continue;
        }
        int radius = yy < top ? 4 : (yy == top ? 3 : 2);
        for (int zz = z - radius; zz <= z + radius + 1; ++zz) {
            for (int xx = x - radius; xx <= x + radius + 1; ++xx) {
                if (!grid_in_bounds(g, xx, yy, zz) || grid_get(g, xx, yy, zz) != VB_AIR) {
                    continue;
                }
                int dx = xx < x ? x - xx : (xx > x + 1 ? xx - (x + 1) : 0);
                int dz = zz < z ? z - zz : (zz > z + 1 ? zz - (z + 1) : 0);
                if (dx * dx + dz * dz <= radius * radius + 1) {
                    grid_set(g, xx, yy, zz, VB_DARK_OAK_LEAVES);
                }
            }
        }
    }
}

static void decorate_outpost_terrain(LocalGrid *g, uint64_t seed, OutpostReplayBiome biome)
{
    bool snowy = outpost_biome_is_snowy(biome);
    bool wooded = biome == OUTPOST_BIOME_TAIGA || biome == OUTPOST_BIOME_GROVE ||
                  biome == OUTPOST_BIOME_MOUNTAIN || biome == OUTPOST_BIOME_SNOWY_PLAINS;
    int cx = g->sx / 2;
    int cz = g->sz / 2;
    for (int z = 2; z < g->sz - 2; ++z) {
        for (int x = 2; x < g->sx - 2; ++x) {
            int y = grid_surface_y_at(g, x, z);
            if (y + 1 >= g->sy || grid_get(g, x, y + 1, z) != VB_AIR) {
                continue;
            }
            VBlock top = grid_get(g, x, y, z);
            uint32_t h = scene_hash(seed ^ UINT64_C(0xdec04a7e), x, z);
            if (snowy && (top == VB_SNOW_BLOCK || top == VB_GRASS_BLOCK) && (h % 3U) != 0U) {
                grid_set(g, x, y + 1, z, VB_SNOW_LAYER);
            } else if (top == VB_GRASS_BLOCK) {
                if ((h % 13U) == 0U) {
                    grid_set(g, x, y + 1, z, outpost_random_flower(h >> 8));
                } else if ((h % 5U) == 0U) {
                    grid_set(g, x, y + 1, z, VB_SHORT_GRASS);
                }
            }
        }
    }
    if (!wooded) {
        return;
    }
    for (int i = 0; i < 54; ++i) {
        uint32_t h = scene_hash(seed ^ UINT64_C(0x7a19f03e), i, i * 17 + 5);
        int x = 8 + (int)(h % (uint32_t)(g->sx - 16));
        int z = 8 + (int)((h >> 11) % (uint32_t)(g->sz - 16));
        int dx = x - cx;
        int dz = z - cz;
        if (dx * dx + dz * dz < 48 * 48) {
            continue;
        }
        int y = grid_surface_y_at(g, x, z);
        VBlock top = grid_get(g, x, y, z);
        if ((top == VB_GRASS_BLOCK || top == VB_SNOW_BLOCK) && grid_get(g, x, y + 1, z) == VB_AIR) {
            add_simple_tree(g, x, z, y, true, h);
        }
    }
}

static bool paste_structure_file(LocalGrid *dst, const char *path, const char *name,
                                 const char *biome, int ox, int oy, int oz)
{
    LocalGrid src;
    if (!load_structure_nbt_grid(path, name, biome, &src)) {
        return false;
    }
    grid_copy_into(dst, &src, ox, oy, oz, true);
    grid_free(&src);
    return true;
}

static void grid_add_entity(LocalGrid *g, VEntityType type, double x, double y, double z, int health)
{
    if (g->entity_count >= ARRAY_LEN(g->entities)) {
        return;
    }
    VEntity *e = &g->entities[g->entity_count++];
    e->type = type;
    e->x = x;
    e->y = y;
    e->z = z;
    e->health = health;
    e->carried_block = VB_AIR;
}

static void grid_add_enderman_carrying(LocalGrid *g, double x, double y, double z, VBlock carried_block)
{
    if (g->entity_count >= ARRAY_LEN(g->entities)) {
        return;
    }
    VEntity *e = &g->entities[g->entity_count++];
    e->type = VE_ENDERMAN;
    e->x = x;
    e->y = y;
    e->z = z;
    e->health = 40;
    e->carried_block = carried_block;
}

static bool grid_remove_scarecrow_pumpkin_near(LocalGrid *g, int focus_x, int focus_z,
                                               int *rx, int *ry, int *rz)
{
    int best_x = -1;
    int best_y = -1;
    int best_z = -1;
    int best_score = 0x7fffffff;
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                if (grid_get(g, x, y, z) != VB_CARVED_PUMPKIN) {
                    continue;
                }
                bool hay_near = false;
                bool fence_below = false;
                for (int dz = -2; dz <= 2; ++dz) {
                    for (int dx = -2; dx <= 2; ++dx) {
                        for (int dy = -3; dy <= 0; ++dy) {
                            VBlock b = grid_get(g, x + dx, y + dy, z + dz);
                            if (b == VB_HAY_BLOCK) {
                                hay_near = true;
                            } else if (b == VB_OAK_FENCE) {
                                fence_below = true;
                            }
                        }
                    }
                }
                int dx = x - focus_x;
                int dz = z - focus_z;
                int score = dx * dx + dz * dz;
                if (hay_near) score -= 10000;
                if (fence_below) score -= 5000;
                if (score < best_score) {
                    best_score = score;
                    best_x = x;
                    best_y = y;
                    best_z = z;
                }
            }
        }
    }
    if (best_x < 0) {
        return false;
    }
    grid_set(g, best_x, best_y, best_z, VB_AIR);
    if (rx) *rx = best_x;
    if (ry) *ry = best_y;
    if (rz) *rz = best_z;
    return true;
}

static void build_outpost_target(LocalGrid *g, int x, int z, bool pumpkin_removed)
{
    grid_box(g, x - 1, 2, z + 1, x + 1, 2, z + 1, VB_HAY_BLOCK);
    grid_set(g, x, 3, z, VB_OAK_FENCE);
    grid_set(g, x, 4, z, VB_OAK_FENCE);
    grid_set(g, x, 5, z, VB_OAK_FENCE);
    grid_set(g, x - 1, 5, z, VB_HAY_BLOCK);
    grid_set(g, x, 5, z, VB_HAY_BLOCK);
    grid_set(g, x + 1, 5, z, VB_HAY_BLOCK);
    if (!pumpkin_removed) {
        grid_set(g, x, 6, z, VB_CARVED_PUMPKIN);
    }
}

static void build_outpost_scarecrow(LocalGrid *g, bool pumpkin_removed)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_DIRT);
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            grid_set(g, x, 1, z, ((x * 17 + z * 31) % 11 == 0) ? VB_DIRT : VB_GRASS_BLOCK);
        }
    }
    grid_box(g, 6, 2, 6, 14, 2, 14, VB_COBBLESTONE);
    grid_box(g, 7, 2, 9, 13, 2, 11, VB_DIRT);
    build_outpost_target(g, 10, 9, pumpkin_removed);
    build_outpost_target(g, 6, 13, false);
    build_outpost_target(g, 14, 13, false);
    grid_add_entity(g, VE_ENDERMAN, 13.5, 3.0, 9.5, 40);
}

static bool snow_golem_pattern_valid(const LocalGrid *g, int x, int y, int z)
{
    return grid_get(g, x, y, z) == VB_SNOW_BLOCK &&
           grid_get(g, x, y + 1, z) == VB_SNOW_BLOCK &&
           grid_get(g, x, y + 2, z) == VB_CARVED_PUMPKIN;
}

static void build_snowfield_golem(LocalGrid *g, bool spawned)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_DIRT);
    grid_box(g, 0, 1, 0, g->sx - 1, 1, g->sz - 1, VB_SNOW_BLOCK);
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            if ((x * 13 + z * 7) % 9 < 3) {
                grid_set(g, x, 2, z, VB_SNOW_BLOCK);
            } else if ((x + z) % 3 != 0) {
                grid_set(g, x, 2, z, VB_SNOW_LAYER);
            }
        }
    }
    int x = g->sx / 2;
    int z = g->sz / 2;
    if (spawned) {
        grid_set(g, x, 1, z, VB_AIR);
        grid_set(g, x, 2, z, VB_AIR);
        grid_set(g, x, 3, z, VB_AIR);
        grid_add_entity(g, VE_SNOW_GOLEM, (double)x + 0.5, 1.0, (double)z + 0.5, 4);
    } else {
        grid_set(g, x, 1, z, VB_SNOW_BLOCK);
        grid_set(g, x, 2, z, VB_SNOW_BLOCK);
        grid_set(g, x, 3, z, VB_CARVED_PUMPKIN);
        grid_add_enderman_carrying(g, (double)x + 2.5, 2.0, (double)z + 0.5, VB_CARVED_PUMPKIN);
    }
}

static VBlock stronghold_brick_variant(int x, int y, int z)
{
    uint32_t h = (uint32_t)(x * 73856093) ^ (uint32_t)(y * 19349663) ^ (uint32_t)(z * 83492791);
    if ((h % 29U) == 0U) {
        return VB_CRACKED_STONE_BRICKS;
    }
    if ((h % 23U) == 0U) {
        return VB_MOSSY_STONE_BRICKS;
    }
    return VB_STONE_BRICKS;
}

static void grid_patterned_box(LocalGrid *g, int x0, int y0, int z0, int x1, int y1, int z1)
{
    for (int y = y0; y <= y1; ++y) {
        for (int z = z0; z <= z1; ++z) {
            for (int x = x0; x <= x1; ++x) {
                grid_set(g, x, y, z, stronghold_brick_variant(x, y, z));
            }
        }
    }
}

static void nbt_schem_entity_compound(Buf *b, const VEntity *e)
{
    nbt_string(b, "Id", ventity_id(e->type));
    nbt_tag(b, 9, "Pos");
    buf_u8(b, 6);
    buf_be32(b, 3);
    nbt_double_payload(b, e->x);
    nbt_double_payload(b, e->y);
    nbt_double_payload(b, e->z);
    nbt_tag(b, 9, "Rotation");
    buf_u8(b, 5);
    buf_be32(b, 2);
    nbt_float_payload(b, 0.0f);
    nbt_float_payload(b, 0.0f);
    nbt_begin_compound(b, "Data");
    nbt_tag(b, 9, "Pos");
    buf_u8(b, 6);
    buf_be32(b, 3);
    nbt_double_payload(b, e->x);
    nbt_double_payload(b, e->y);
    nbt_double_payload(b, e->z);
    nbt_tag(b, 9, "Rotation");
    buf_u8(b, 5);
    buf_be32(b, 2);
    nbt_float_payload(b, 0.0f);
    nbt_float_payload(b, 0.0f);
    if (e->health > 0) {
        nbt_tag(b, 5, "Health");
        nbt_float_payload(b, (float)e->health);
    }
    if (e->type == VE_ENDERMAN && e->carried_block != VB_AIR) {
        nbt_begin_compound(b, "carriedBlockState");
        nbt_string(b, "Name", vblock_entity_state_name(e->carried_block));
        nbt_end_compound(b);
    }
    nbt_end_compound(b);
    nbt_end_compound(b);
}

static Buf build_grid_schem_nbt(const LocalGrid *g)
{
    Buf b = {0};
    b.ok = true;
    int volume = g->sx * g->sy * g->sz;
    char palette_states[1024][160];
    int palette_count = 0;
    snprintf(palette_states[palette_count++], sizeof(palette_states[0]), "%s", vblock_state(VB_AIR));
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                const char *state = grid_cell_state(g, x, y, z);
                bool found = false;
                for (int i = 0; i < palette_count; ++i) {
                    if (!strcmp(palette_states[i], state)) {
                        found = true;
                        break;
                    }
                }
                if (!found && palette_count < ARRAY_LEN(palette_states)) {
                    snprintf(palette_states[palette_count++], sizeof(palette_states[0]), "%s", state);
                }
            }
        }
    }

    nbt_begin_compound(&b, "");
    nbt_begin_compound(&b, "Schematic");
    nbt_int(&b, "Version", 3);
    nbt_int(&b, "DataVersion", 3955);
    nbt_short(&b, "Width", g->sx);
    nbt_short(&b, "Height", g->sy);
    nbt_short(&b, "Length", g->sz);
    int32_t offset[3] = {0, 0, 0};
    nbt_int_array(&b, "Offset", offset, 3);

    nbt_begin_compound(&b, "Metadata");
    nbt_string(&b, "Name", g->name);
    nbt_string(&b, "Author", "MCMacro");
    nbt_long(&b, "Date", 0);
    nbt_end_compound(&b);

    nbt_begin_compound(&b, "Blocks");
    nbt_begin_compound(&b, "Palette");
    for (int i = 0; i < palette_count; ++i) {
        nbt_int(&b, palette_states[i], i);
    }
    nbt_end_compound(&b);

    Buf block_data = {0};
    block_data.ok = true;
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                const char *state = grid_cell_state(g, x, y, z);
                int palette_index = 0;
                for (int i = 0; i < palette_count; ++i) {
                    if (!strcmp(palette_states[i], state)) {
                        palette_index = i;
                        break;
                    }
                }
                buf_varint(&block_data, (uint32_t)palette_index);
            }
        }
    }
    nbt_tag(&b, 7, "Data");
    buf_be32(&b, (int32_t)block_data.len);
    buf_bytes(&b, block_data.data, block_data.len);
    buf_free(&block_data);

    nbt_tag(&b, 9, "BlockEntities");
    buf_u8(&b, 10);
    buf_be32(&b, 0);
    nbt_end_compound(&b);

    nbt_begin_compound(&b, "Biomes");
    nbt_begin_compound(&b, "Palette");
    nbt_int(&b, g->biome, 0);
    nbt_end_compound(&b);
    Buf biome_data = {0};
    biome_data.ok = true;
    for (int i = 0; i < volume; ++i) {
        buf_varint(&biome_data, 0);
    }
    nbt_tag(&b, 7, "Data");
    buf_be32(&b, (int32_t)biome_data.len);
    buf_bytes(&b, biome_data.data, biome_data.len);
    buf_free(&biome_data);
    nbt_end_compound(&b);

    nbt_tag(&b, 9, "Entities");
    buf_u8(&b, 10);
    buf_be32(&b, g->entity_count);
    for (int i = 0; i < g->entity_count; ++i) {
        nbt_schem_entity_compound(&b, &g->entities[i]);
    }

    nbt_end_compound(&b);
    nbt_end_compound(&b);
    return b;
}

static bool write_grid_schem_file(const LocalGrid *g, const char *path)
{
    Buf nbt = build_grid_schem_nbt(g);
    if (!nbt.ok) {
        buf_free(&nbt);
        return false;
    }
    Buf gzip = gzip_store(nbt.data, nbt.len);
    buf_free(&nbt);
    if (!gzip.ok) {
        buf_free(&gzip);
        return false;
    }
    FILE *f = fopen(path, "wb");
    if (!f) {
        buf_free(&gzip);
        return false;
    }
    bool ok = fwrite(gzip.data, 1, gzip.len, f) == gzip.len;
    if (fclose(f) != 0) {
        ok = false;
    }
    buf_free(&gzip);
    return ok;
}

static void ensure_dir(const char *path)
{
#ifdef _WIN32
    _mkdir(path);
#else
    mkdir(path, 0777);
#endif
}

static void export_grid_if_enabled(Sim *sim, const LocalGrid *g, const char *file_name)
{
    if (!sim->cfg.export_schem) {
        return;
    }
    ensure_dir(sim->cfg.schem_dir);
    char path[512];
    snprintf(path, sizeof(path), "%s/%s", sim->cfg.schem_dir, file_name);
    if (write_grid_schem_file(g, path)) {
        sim->stats.schematics_written++;
        ledger_add_schematic_ref(sim, g, file_name, path);
        if (!sim->cfg.quiet) {
            printf("  wrote schematic: %s\n", path);
        }
    } else {
        fprintf(stderr, "failed to write schematic: %s\n", path);
    }
}

static void export_outpost_pumpkin_milestone(Sim *sim)
{
    LocalGrid g = grid_create(21, 12, 21, "MCMacro Pillager Scarecrow Pumpkin Removed", "minecraft:plains");
    build_outpost_scarecrow(&g, true);
    sim->stats.voxel_arenas_built++;
    sim->stats.voxel_blocks_touched += (uint64_t)g.sx * (uint64_t)g.sy * (uint64_t)g.sz;
    export_grid_if_enabled(sim, &g, "01_outpost_scarecrow_pumpkin_removed.schem");
    grid_free(&g);
}

static void export_snow_golem_milestone(Sim *sim)
{
    LocalGrid assembled = grid_create(17, 12, 17, "MCMacro Snow Golem Pattern Assembled", "minecraft:snowy_plains");
    build_snowfield_golem(&assembled, false);
    if (!snow_golem_pattern_valid(&assembled, assembled.sx / 2, 2, assembled.sz / 2)) {
        fprintf(stderr, "internal error: snow golem voxel pattern failed validation\n");
    }
    sim->stats.voxel_arenas_built++;
    sim->stats.voxel_blocks_touched += (uint64_t)assembled.sx * (uint64_t)assembled.sy * (uint64_t)assembled.sz;
    export_grid_if_enabled(sim, &assembled, "02_snow_golem_pattern_assembled.schem");
    grid_free(&assembled);

    LocalGrid spawned = grid_create(17, 12, 17, "MCMacro Snow Golem Spawned", "minecraft:snowy_plains");
    build_snowfield_golem(&spawned, true);
    sim->stats.voxel_arenas_built++;
    sim->stats.voxel_blocks_touched += (uint64_t)spawned.sx * (uint64_t)spawned.sy * (uint64_t)spawned.sz;
    export_grid_if_enabled(sim, &spawned, "03_snow_golem_spawned.schem");
    grid_free(&spawned);
}

static uint64_t splitmix64(uint64_t *x)
{
    uint64_t z = (*x += UINT64_C(0x9e3779b97f4a7c15));
    z = (z ^ (z >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    z = (z ^ (z >> 27)) * UINT64_C(0x94d049bb133111eb);
    return z ^ (z >> 31);
}

static uint64_t rng_u64(Rng *rng)
{
    return splitmix64(&rng->state);
}

static long double rng_unit(Rng *rng)
{
    uint64_t v = rng_u64(rng) >> 11;
    long double x = (long double)v * (1.0L / 9007199254740992.0L);
    if (x <= 0.0L) {
        return 0.5L / 9007199254740992.0L;
    }
    if (x >= 1.0L) {
        return 1.0L - 0.5L / 9007199254740992.0L;
    }
    return x;
}

static int rng_range(Rng *rng, int lo, int hi)
{
    uint64_t span = (uint64_t)(hi - lo + 1);
    return lo + (int)(rng_u64(rng) % span);
}

static long double sample_exp(Rng *rng, long double rate)
{
    if (rate <= 0.0L) {
        return INFINITY;
    }
    return -logl(rng_unit(rng)) / rate;
}

static uint64_t sample_geometric_rare(Rng *rng, long double p)
{
    if (p <= 0.0L) {
        return UINT64_MAX;
    }
    if (p >= 1.0L) {
        return 1;
    }
    long double u = rng_unit(rng);
    long double denom = log1pl(-p);
    if (denom >= 0.0L) {
        return UINT64_MAX;
    }
    long double n = ceill(logl(u) / denom);
    if (n < 1.0L) {
        n = 1.0L;
    }
    if (n >= 18446744073709551616.0L) {
        return UINT64_MAX;
    }
    return (uint64_t)n;
}

static long double sample_gamma_int(Rng *rng, uint64_t shape, long double scale)
{
    if (shape == 0 || scale <= 0.0L) {
        return 0.0L;
    }
    if (shape <= 16) {
        long double sum = 0.0L;
        for (uint64_t i = 0; i < shape; ++i) {
            sum += -logl(rng_unit(rng));
        }
        return sum * scale;
    }
    long double alpha = (long double)shape;
    long double d = alpha - (1.0L / 3.0L);
    long double c = 1.0L / sqrtl(9.0L * d);
    for (;;) {
        long double u1 = rng_unit(rng);
        long double u2 = rng_unit(rng);
        long double z = sqrtl(-2.0L * logl(u1)) * cosl(6.283185307179586476925286766559L * u2);
        long double v = 1.0L + c * z;
        if (v <= 0.0L) {
            continue;
        }
        v = v * v * v;
        long double u = rng_unit(rng);
        long double z2 = z * z;
        if (u < 1.0L - 0.0331L * z2 * z2) {
            return d * v * scale;
        }
        if (logl(u) < 0.5L * z2 + d * (1.0L - v + logl(v))) {
            return d * v * scale;
        }
    }
}

static void *xrealloc(void *ptr, size_t size)
{
    void *next = realloc(ptr, size);
    if (!next) {
        fprintf(stderr, "out of memory while allocating %zu bytes\n", size);
        exit(2);
    }
    return next;
}

static double wall_seconds_now(void)
{
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int initialized = 0;
    LARGE_INTEGER counter;
    if (!initialized) {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
#else
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
#endif
}

static void heap_push(EventHeap *heap, Event ev)
{
    if (heap->len == heap->cap) {
        heap->cap = heap->cap ? heap->cap * 2 : 64;
        heap->items = (Event *)xrealloc(heap->items, heap->cap * sizeof(heap->items[0]));
    }
    size_t i = heap->len++;
    while (i > 0) {
        size_t parent = (i - 1) / 2;
        if (heap->items[parent].time <= ev.time) {
            break;
        }
        heap->items[i] = heap->items[parent];
        i = parent;
    }
    heap->items[i] = ev;
}

static bool heap_pop(EventHeap *heap, Event *out)
{
    if (heap->len == 0) {
        return false;
    }
    *out = heap->items[0];
    Event tail = heap->items[--heap->len];
    size_t i = 0;
    while (true) {
        size_t left = i * 2 + 1;
        size_t right = left + 1;
        if (left >= heap->len) {
            break;
        }
        size_t child = left;
        if (right < heap->len && heap->items[right].time < heap->items[left].time) {
            child = right;
        }
        if (heap->items[child].time >= tail.time) {
            break;
        }
        heap->items[i] = heap->items[child];
        i = child;
    }
    if (heap->len > 0) {
        heap->items[i] = tail;
    }
    return true;
}

static const char *event_name(EventType type)
{
    if ((int)type < 0 || type >= EVT_COUNT) {
        return "unknown";
    }
    return event_names[type];
}

static const char *location_name(Location loc)
{
    if ((int)loc < 0 || loc >= LOC_COUNT) {
        return "unknown";
    }
    return location_names[loc];
}

static int replay_actor_u64(uint64_t id)
{
    return id > 2147483647ULL ? 2147483647 : (int)id;
}

static void ledger_reserve(ReplayLedger *ledger, size_t extra)
{
    size_t need = ledger->len + extra + 1;
    if (need <= ledger->cap) {
        return;
    }
    size_t next = ledger->cap ? ledger->cap : 4096;
    while (next < need) {
        next *= 2;
    }
    char *data = (char *)realloc(ledger->data, next);
    if (!data) {
        fprintf(stderr, "failed to allocate replay ledger\n");
        exit(2);
    }
    ledger->data = data;
    ledger->cap = next;
}

static void ledger_append_raw(ReplayLedger *ledger, const char *text)
{
    size_t n = strlen(text);
    ledger_reserve(ledger, n);
    memcpy(ledger->data + ledger->len, text, n);
    ledger->len += n;
    ledger->data[ledger->len] = '\0';
}

static void ledger_appendf(ReplayLedger *ledger, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    va_list copy;
    va_copy(copy, ap);
    int n = vsnprintf(NULL, 0, fmt, copy);
    va_end(copy);
    if (n < 0) {
        va_end(ap);
        return;
    }
    ledger_reserve(ledger, (size_t)n);
    (void)vsnprintf(ledger->data + ledger->len, ledger->cap - ledger->len, fmt, ap);
    ledger->len += (size_t)n;
    va_end(ap);
}

static void ledger_append_json_string(ReplayLedger *ledger, const char *text)
{
    ledger_append_raw(ledger, "\"");
    if (text) {
        for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
            switch (*p) {
            case '\\': ledger_append_raw(ledger, "\\\\"); break;
            case '"': ledger_append_raw(ledger, "\\\""); break;
            case '\n': ledger_append_raw(ledger, "\\n"); break;
            case '\r': ledger_append_raw(ledger, "\\r"); break;
            case '\t': ledger_append_raw(ledger, "\\t"); break;
            default:
                if (*p < 32) {
                    ledger_appendf(ledger, "\\u%04x", (unsigned)*p);
                } else {
                    char c[2] = {(char)*p, '\0'};
                    ledger_append_raw(ledger, c);
                }
                break;
            }
        }
    }
    ledger_append_raw(ledger, "\"");
}

static bool ledger_is_power_of_two(uint64_t v)
{
    return v && ((v & (v - 1)) == 0);
}

static void ledger_add_milestone(Sim *sim, const ReplayEvent *ev)
{
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"milestone\",\"time_years\":%.6Lf,\"event\":\"%s\",\"location\":\"%s\",\"actor\":%d,\"value_a\":%d,\"value_b\":%d,\"note\":",
                   ev->time, event_name(ev->type), location_name(ev->location),
                   ev->actor, ev->a, ev->b);
    ledger_append_json_string(ledger, ev->note);
    ledger_append_raw(ledger, "}\n");
}

static void ledger_add_schematic_ref(Sim *sim, const LocalGrid *g, const char *file_name, const char *path)
{
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"schematic_snapshot\",\"time_years\":%.6Lf,\"file\":",
                   sim->stats.years);
    ledger_append_json_string(ledger, path);
    ledger_append_raw(ledger, ",\"name\":");
    ledger_append_json_string(ledger, g->name);
    ledger_append_raw(ledger, ",\"short_name\":");
    ledger_append_json_string(ledger, file_name);
    ledger_append_raw(ledger, ",\"biome\":");
    ledger_append_json_string(ledger, g->biome);
    ledger_append_raw(ledger, ",\"source\":");
    ledger_append_json_string(ledger, g->source);
    ledger_appendf(ledger,
                   ",\"size\":[%d,%d,%d],\"entity_count\":%d}\n",
                   g->sx, g->sy, g->sz, g->entity_count);
}

static void ledger_add_golem_route_event(Sim *sim, double years, uint64_t golem_ordinal,
                                         uint64_t opened_segments, bool creeper_case,
                                         bool tnt_chained, int used_tnt)
{
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"golem_event\",\"event\":\"opened_stronghold_route\",\"time_years\":%.6f"
                   ",\"golem_id\":%" PRIu64 ",\"route_segments_opened\":%" PRIu64
                   ",\"ignition\":\"%s\",\"tnt_chained\":%s,\"tnt_used\":%d"
                   ",\"note\":\"snow golem provoked a hostile encounter that opened a stronghold route segment\"}\n",
                   years, golem_ordinal, opened_segments,
                   creeper_case ? "creeper" : "flame_arrow",
                   tnt_chained ? "true" : "false", used_tnt);
}

static void ledger_add_tnt_explosion_resource_event(Sim *sim, double years, uint64_t resource_id,
                                                    int node, uint64_t golem_ordinal,
                                                    uint64_t opened_segments, int used_tnt,
                                                    bool opened_route)
{
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"resource_event\",\"event\":\"exploded\",\"time_years\":%.6f"
                   ",\"resource\":\"tnt\",\"resource_id\":%" PRIu64 ",\"carrier_id\":0"
                   ",\"ordinal\":%" PRIu64 ",\"story_tracked\":true,\"to_node\":%d"
                   ",\"route_segments_opened\":%" PRIu64 ",\"tnt_used\":%d"
                   ",\"opened_route\":%s"
                   ",\"note\":\"tracked staged TNT was consumed by a stronghold blast\"}\n",
                   years, resource_id, golem_ordinal, node, opened_segments, used_tnt,
                   opened_route ? "true" : "false");
}

static void ledger_add_pumpkin_route_resource_event(Sim *sim, double years, uint64_t pumpkin_id,
                                                    int node, uint64_t golem_ordinal,
                                                    uint64_t opened_segments, bool creeper_case,
                                                    bool tnt_chained, int used_tnt,
                                                    const ReplayGolemPumpkin *provenance,
                                                    int blast_x, int blast_y, int blast_z)
{
    if (pumpkin_id == 0) {
        return;
    }
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"resource_event\",\"event\":\"golem_opened_stronghold_route\",\"time_years\":%.6f"
                   ",\"resource\":\"carved_pumpkin\",\"resource_id\":%" PRIu64 ",\"carrier_id\":0"
                   ",\"ordinal\":%" PRIu64 ",\"story_tracked\":true,\"to_node\":%d"
                   ",\"route_segments_opened\":%" PRIu64 ",\"ignition\":\"%s\""
                   ",\"tnt_chained\":%s,\"tnt_used\":%d"
                   ",\"pickup_has_coords\":%s,\"pickup_x\":%d,\"pickup_y\":%d,\"pickup_z\":%d"
                   ",\"golem_x\":%d,\"golem_y\":%d,\"golem_z\":%d,\"golem_created_year\":%.6f"
                   ",\"blast_x\":%d,\"blast_y\":%d,\"blast_z\":%d,\"path_nodes\":[",
                   years, pumpkin_id, golem_ordinal, node, opened_segments,
                   creeper_case ? "creeper" : "flame_arrow",
                   tnt_chained ? "true" : "false", used_tnt,
                   provenance && provenance->pickup_has_coords ? "true" : "false",
                   provenance ? provenance->pickup_x : 0,
                   provenance ? provenance->pickup_y : 64,
                   provenance ? provenance->pickup_z : 0,
                   provenance ? provenance->golem_x : 0,
                   provenance ? provenance->golem_y : 64,
                   provenance ? provenance->golem_z : 0,
                   provenance ? provenance->golem_created_year : years,
                   blast_x, blast_y, blast_z);
    for (uint16_t i = 0; provenance && i < provenance->path_len; ++i) {
        if (i > 0) {
            ledger_append_raw(ledger, ",");
        }
        ledger_appendf(ledger, "%d", provenance->path[i]);
    }
    ledger_append_raw(ledger,
                      "],\"note\":\"this carved pumpkin made the snow golem that triggered a stronghold route explosion\"}\n");
}

static void ledger_add_end_golem_resource_event(Sim *sim, double years, const char *event,
                                                const ReplayGolemPumpkin *provenance,
                                                int stronghold_node, int outcome_x, int outcome_y,
                                                int outcome_z, int value, int remaining,
                                                const char *note)
{
    if (!provenance || provenance->pumpkin_id == 0) {
        return;
    }
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"resource_event\",\"event\":\"%s\",\"time_years\":%.6f"
                   ",\"resource\":\"carved_pumpkin\",\"resource_id\":%" PRIu64
                   ",\"carrier_id\":0,\"ordinal\":%" PRIu64
                   ",\"story_tracked\":true,\"to_node\":%d"
                   ",\"golem_x\":%d,\"golem_y\":%d,\"golem_z\":%d"
                   ",\"golem_created_year\":%.6f"
                   ",\"outcome_x\":%d,\"outcome_y\":%d,\"outcome_z\":%d"
                   ",\"value\":%d,\"remaining\":%d,\"path_nodes\":[",
                   event, years, provenance->pumpkin_id, provenance->pumpkin_id,
                   stronghold_node, provenance->golem_x, provenance->golem_y,
                   provenance->golem_z, provenance->golem_created_year,
                   outcome_x, outcome_y, outcome_z, value, remaining);
    for (uint16_t i = 0; i < provenance->path_len; ++i) {
        if (i > 0) {
            ledger_append_raw(ledger, ",");
        }
        ledger_appendf(ledger, "%d", provenance->path[i]);
    }
    ledger_append_raw(ledger, "],\"note\":");
    ledger_append_json_string(ledger, note);
    ledger_append_raw(ledger, "}\n");
}

static void ledger_add_end_golem_transfer_event(Sim *sim, double years, uint64_t golem_ordinal,
                                                int stronghold_node, uint64_t pumpkin_id,
                                                uint64_t end_golems_alive)
{
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"golem_event\",\"event\":\"entered_end\""
                   ",\"time_years\":%.6f,\"golem_id\":%" PRIu64
                   ",\"pumpkin_id\":%" PRIu64 ",\"from_node\":%d"
                   ",\"dimension\":\"minecraft:the_end\""
                   ",\"x\":100,\"y\":50,\"z\":0"
                   ",\"end_golems_alive\":%" PRIu64
                   ",\"note\":\"snow golem wandered through the completed End portal\"}\n",
                   years, golem_ordinal, pumpkin_id, stronghold_node, end_golems_alive);
}

static void ledger_stage_tnt_resource(Sim *sim, uint64_t resource_id)
{
    if (resource_id == 0 || sim->replay_staged_tnt_count >= REPLAY_TRACKED_RESOURCE_CAP) {
        return;
    }
    sim->replay_staged_tnt_ids[sim->replay_staged_tnt_count++] = resource_id;
}

static uint64_t ledger_take_staged_tnt_resource(Sim *sim)
{
    if (sim->replay_staged_tnt_count == 0) {
        return 0;
    }
    uint32_t idx = (uint32_t)rng_range(&sim->rng, 0, (int)sim->replay_staged_tnt_count - 1);
    uint64_t id = sim->replay_staged_tnt_ids[idx];
    sim->replay_staged_tnt_ids[idx] = sim->replay_staged_tnt_ids[--sim->replay_staged_tnt_count];
    return id;
}

static void replay_golem_pumpkin_append_node(ReplayGolemPumpkin *entry, int node)
{
    if (!entry || node < 0) {
        return;
    }
    if (entry->path_len > 0 && entry->path[entry->path_len - 1] == node) {
        entry->node = node;
        return;
    }
    if (entry->path_len < REPLAY_GOLEM_PATH_CAP) {
        entry->path[entry->path_len++] = node;
    }
    entry->node = node;
}

static void replay_golem_pumpkin_init(ReplayGolemPumpkin *entry, int node, uint64_t pumpkin_id)
{
    if (!entry) {
        return;
    }
    memset(entry, 0, sizeof(*entry));
    entry->node = node;
    entry->pumpkin_id = pumpkin_id;
    replay_golem_pumpkin_append_node(entry, node);
}

static void replay_store_stronghold_golem_pumpkin(Sim *sim, const ReplayGolemPumpkin *source,
                                                  int node, uint64_t pumpkin_id)
{
    uint64_t id = source ? source->pumpkin_id : pumpkin_id;
    if (id == 0 || sim->replay_stronghold_golem_pumpkin_count >= REPLAY_TRACKED_RESOURCE_CAP) {
        return;
    }
    ReplayGolemPumpkin *entry =
        &sim->replay_stronghold_golem_pumpkins[sim->replay_stronghold_golem_pumpkin_count++];
    if (source) {
        *entry = *source;
    } else {
        replay_golem_pumpkin_init(entry, node, id);
    }
    replay_golem_pumpkin_append_node(entry, node);
}

static bool replay_take_stronghold_golem_pumpkin(Sim *sim, uint32_t stronghold_golems_before,
                                                 ReplayGolemPumpkin *out)
{
    if (sim->replay_stronghold_golem_pumpkin_count == 0 || stronghold_golems_before == 0) {
        return false;
    }
    long double tracked_share = (long double)sim->replay_stronghold_golem_pumpkin_count /
                                (long double)stronghold_golems_before;
    if (tracked_share < 1.0L && rng_unit(&sim->rng) >= tracked_share) {
        return false;
    }
    uint32_t idx = (uint32_t)rng_range(&sim->rng, 0, (int)sim->replay_stronghold_golem_pumpkin_count - 1);
    if (out) {
        *out = sim->replay_stronghold_golem_pumpkins[idx];
    }
    sim->replay_stronghold_golem_pumpkins[idx] =
        sim->replay_stronghold_golem_pumpkins[--sim->replay_stronghold_golem_pumpkin_count];
    return true;
}

static bool replay_select_stronghold_golem_pumpkin(Sim *sim, ReplayGolemPumpkin *out)
{
    if (sim->replay_stronghold_golem_pumpkin_count == 0) {
        return false;
    }
    uint32_t idx = (uint32_t)rng_range(&sim->rng, 0,
                                       (int)sim->replay_stronghold_golem_pumpkin_count - 1);
    if (out) {
        *out = sim->replay_stronghold_golem_pumpkins[idx];
    }
    return true;
}

static void replay_store_end_golem_pumpkin(ReplayGolemPumpkin *entries, uint32_t *count,
                                           const ReplayGolemPumpkin *source)
{
    if (!entries || !count || !source || source->pumpkin_id == 0 ||
        *count >= REPLAY_TRACKED_RESOURCE_CAP) {
        return;
    }
    entries[(*count)++] = *source;
}

static bool replay_select_end_golem_pumpkin(Sim *sim, ReplayGolemPumpkin *entries,
                                            uint32_t count, uint64_t aggregate_before,
                                            ReplayGolemPumpkin *out)
{
    if (!entries || count == 0 || aggregate_before == 0) {
        return false;
    }
    long double tracked_share = (long double)count / (long double)aggregate_before;
    if (tracked_share < 1.0L && rng_unit(&sim->rng) >= tracked_share) {
        return false;
    }
    uint32_t idx = (uint32_t)rng_range(&sim->rng, 0, (int)count - 1);
    if (out) {
        *out = entries[idx];
    }
    return true;
}

static bool replay_take_end_golem_pumpkin(Sim *sim, ReplayGolemPumpkin *entries,
                                          uint32_t *count, uint64_t aggregate_before,
                                          ReplayGolemPumpkin *out)
{
    if (!entries || !count || *count == 0 || aggregate_before == 0) {
        return false;
    }
    long double tracked_share = (long double)*count / (long double)aggregate_before;
    if (tracked_share < 1.0L && rng_unit(&sim->rng) >= tracked_share) {
        return false;
    }
    uint32_t idx = (uint32_t)rng_range(&sim->rng, 0, (int)*count - 1);
    if (out) {
        *out = entries[idx];
    }
    entries[idx] = entries[--(*count)];
    return true;
}

static void replay_remove_end_golem_pumpkin(ReplayGolemPumpkin *entries, uint32_t *count,
                                            uint64_t pumpkin_id)
{
    if (!entries || !count || pumpkin_id == 0) {
        return;
    }
    for (uint32_t i = 0; i < *count; ++i) {
        if (entries[i].pumpkin_id != pumpkin_id) {
            continue;
        }
        entries[i] = entries[--(*count)];
        return;
    }
}

static void replay_remove_stronghold_golem_pumpkin(Sim *sim, uint64_t pumpkin_id)
{
    if (pumpkin_id == 0) {
        return;
    }
    for (uint32_t i = 0; i < sim->replay_stronghold_golem_pumpkin_count; ++i) {
        if (sim->replay_stronghold_golem_pumpkins[i].pumpkin_id != pumpkin_id) {
            continue;
        }
        sim->replay_stronghold_golem_pumpkins[i] =
            sim->replay_stronghold_golem_pumpkins[--sim->replay_stronghold_golem_pumpkin_count];
        return;
    }
}

static void replay_store_regional_golem_pumpkin(Sim *sim, int node, uint64_t pumpkin_id,
                                                const ReplayGolemPumpkin *source)
{
    uint64_t id = source ? source->pumpkin_id : pumpkin_id;
    if (id == 0 || sim->replay_regional_golem_pumpkin_count >= REPLAY_TRACKED_RESOURCE_CAP) {
        return;
    }
    ReplayGolemPumpkin *entry =
        &sim->replay_regional_golem_pumpkins[sim->replay_regional_golem_pumpkin_count++];
    if (source) {
        *entry = *source;
    } else {
        replay_golem_pumpkin_init(entry, node, id);
    }
    replay_golem_pumpkin_append_node(entry, node);
}

static bool replay_take_regional_golem_pumpkin(Sim *sim, int node, uint32_t regional_golems_before,
                                               ReplayGolemPumpkin *out)
{
    if (regional_golems_before == 0 || sim->replay_regional_golem_pumpkin_count == 0) {
        return false;
    }
    uint32_t matching = 0;
    for (uint32_t i = 0; i < sim->replay_regional_golem_pumpkin_count; ++i) {
        if (sim->replay_regional_golem_pumpkins[i].node == node) {
            matching++;
        }
    }
    if (matching == 0) {
        return false;
    }
    long double tracked_share = (long double)matching / (long double)regional_golems_before;
    if (tracked_share < 1.0L && rng_unit(&sim->rng) >= tracked_share) {
        return false;
    }
    uint32_t wanted = (uint32_t)rng_range(&sim->rng, 0, (int)matching - 1);
    for (uint32_t i = 0; i < sim->replay_regional_golem_pumpkin_count; ++i) {
        if (sim->replay_regional_golem_pumpkins[i].node != node) {
            continue;
        }
        if (wanted-- == 0) {
            if (out) {
                *out = sim->replay_regional_golem_pumpkins[i];
            }
            sim->replay_regional_golem_pumpkins[i] =
                sim->replay_regional_golem_pumpkins[--sim->replay_regional_golem_pumpkin_count];
            return true;
        }
    }
    return false;
}

static void write_replay_ledger(const Sim *sim)
{
    FILE *f = fopen(sim->cfg.replay_jsonl_path, "wb");
    if (!f) {
        fprintf(stderr, "could not write replay ledger '%s': %s\n",
                sim->cfg.replay_jsonl_path, strerror(errno));
        return;
    }
    if (sim->ledger.len > 0) {
        fwrite(sim->ledger.data, 1, sim->ledger.len, f);
    }
    fclose(f);
}

static void replay_add(Sim *sim, EventType type, Location loc, int actor, int a, int b, const char *note)
{
    ReplayLog *log = &sim->replay;
    if (log->len == log->cap) {
        log->cap = log->cap ? log->cap * 2 : 128;
        log->items = (ReplayEvent *)xrealloc(log->items, log->cap * sizeof(log->items[0]));
    }
    ReplayEvent *ev = &log->items[log->len++];
    ev->time = sim->stats.years;
    ev->type = type;
    ev->location = loc;
    ev->actor = actor;
    ev->a = a;
    ev->b = b;
    snprintf(ev->note, sizeof(ev->note), "%s", note ? note : "");
    ledger_add_milestone(sim, ev);

    if (!sim->cfg.quiet) {
        printf("[%14.3Lf years] %-24s %s\n", ev->time, event_name(type), ev->note);
    }
}

static void write_replay(const Sim *sim)
{
    FILE *f = fopen(sim->cfg.replay_path, "wb");
    if (!f) {
        fprintf(stderr, "could not write replay '%s': %s\n", sim->cfg.replay_path, strerror(errno));
        return;
    }
    fprintf(f, "time_years\ttype\tlocation\tactor\tvalue_a\tvalue_b\tnote\n");
    for (size_t i = 0; i < sim->replay.len; ++i) {
        const ReplayEvent *ev = &sim->replay.items[i];
        fprintf(f, "%.6Lf\t%s\t%s\t%d\t%d\t%d\t%s\n",
                ev->time,
                event_name(ev->type),
                location_name(ev->location),
                ev->actor,
                ev->a,
                ev->b,
                ev->note);
    }
    fclose(f);
    write_replay_ledger(sim);
}

static void advance_time(Sim *sim, long double next_time)
{
    long double dt = next_time - sim->stats.years;
    if (dt < 0.0L) {
        dt = 0.0L;
    }

    sim->stats.years = next_time;
    sim->stats.equivalent_events += dt * 8.5e9L;
    sim->stats.endermen_born += dt * 120000.0L;
    sim->stats.mobs_lived += dt * 480000.0L;
    sim->stats.random_blocks_moved += dt * 2600.0L;
    if (sim->cfg.branches > 1) {
        sim->stats.failed_timelines += (long double)(sim->cfg.branches - 1);
    }
}

static long double effective_wait(Sim *sim, long double base_rate_per_year)
{
    long double branches = sim->cfg.branches ? (long double)sim->cfg.branches : 1.0L;
    long double boost = sim->cfg.boost > 0.0L ? sim->cfg.boost : 1.0L;
    long double raw = sample_exp(&sim->rng, base_rate_per_year * branches * boost);
    return raw * boost;
}

static void schedule_in(Sim *sim, EventType type, Location loc, long double base_rate_per_year, int a, int b, int c)
{
    Event ev;
    ev.time = sim->stats.years + effective_wait(sim, base_rate_per_year);
    ev.type = type;
    ev.location = loc;
    ev.a = a;
    ev.b = b;
    ev.c = c;
    heap_push(&sim->heap, ev);
}

static void add_cell(Sim *sim, TerrainType terrain, BiomeType biome, int height)
{
    if (sim->cell_count >= MAX_CELLS) {
        return;
    }
    Cell *cell = &sim->cells[sim->cell_count++];
    memset(cell, 0, sizeof(*cell));
    cell->terrain = terrain;
    cell->biome = biome;
    cell->height = (uint16_t)height;
    cell->block_counts[BLOCK_DIRT] = (uint32_t)rng_range(&sim->rng, 4000, 12000);
    cell->block_counts[BLOCK_GRASS] = (uint32_t)rng_range(&sim->rng, 1000, 3000);
    cell->block_counts[BLOCK_SNOW] = biome == BIOME_SNOWY ? (uint32_t)rng_range(&sim->rng, 3000, 9000) : 0;
    cell->block_counts[BLOCK_CARVED_PUMPKIN] = (uint32_t)(biome == BIOME_PLAINS ? rng_range(&sim->rng, 0, 3) : 0);
    cell->block_counts[BLOCK_TNT] = biome == BIOME_DARK_FOREST ? (uint32_t)rng_range(&sim->rng, 40, 90) : 0;
    cell->block_counts[BLOCK_END_STONE] = biome == BIOME_END ? 50000U : 0;
    cell->mob_counts[MOB_ENDERMAN] = (uint32_t)rng_range(&sim->rng, 2, 20);
    cell->mob_counts[MOB_SKELETON] = (uint32_t)rng_range(&sim->rng, 0, 12);
    cell->mob_counts[MOB_CREEPER] = (uint32_t)rng_range(&sim->rng, 0, 10);
}

static void generate_world(Sim *sim)
{
    const long double completed_portal_p = 1.0e-12L;
    const long double support_p = 0.0035L;
    const long double self_beatable_p = completed_portal_p * support_p;

    sim->abstract_seeds_examined = sample_geometric_rare(&sim->rng, self_beatable_p);
    sim->world_seed = rng_u64(&sim->rng);
    sim->completed_portal = true;
    sim->mansion_has_tnt = true;
    sim->path_accessibility = rng_range(&sim->rng, 61, 96);
    int minimum_mansion_rooms = (TNT_REQUIRED + MANSION_TNT_PER_ROOM - 1) / MANSION_TNT_PER_ROOM;
    sim->mansion_tnt_rooms_total = minimum_mansion_rooms + rng_range(&sim->rng, 0, 5);
    sim->mansion_tnt_rooms_remaining = sim->mansion_tnt_rooms_total;
    int mansion_tnt = sim->mansion_tnt_rooms_total * MANSION_TNT_PER_ROOM;
    sim->desert_temples_total = rng_range(&sim->rng, 4, 12);
    sim->desert_temples_remaining = sim->desert_temples_total;
    sim->tnt_source_capacity_total = mansion_tnt + sim->desert_temples_total * DESERT_TEMPLE_TNT;

    sim->stronghold.x = rng_range(&sim->rng, -2600, 2600);
    sim->stronghold.y = rng_range(&sim->rng, -2600, 2600);
    sim->mansion.x = rng_range(&sim->rng, -6500, 6500);
    sim->mansion.y = rng_range(&sim->rng, -6500, 6500);
    sim->snowfield.x = rng_range(&sim->rng, -5000, 5000);
    sim->snowfield.y = rng_range(&sim->rng, -5000, 5000);
    sim->end_island.x = 0;
    sim->end_island.y = 0;

    for (int i = 0; i < 18; ++i) {
        TerrainType t = (TerrainType)rng_range(&sim->rng, 0, TERRAIN_OCEAN);
        BiomeType b = (BiomeType)rng_range(&sim->rng, 0, BIOME_DARK_FOREST);
        add_cell(sim, t, b, rng_range(&sim->rng, 58, 132));
    }
    add_cell(sim, TERRAIN_FOREST, BIOME_DARK_FOREST, 82);
    add_cell(sim, TERRAIN_MOUNTAIN, BIOME_SNOWY, 124);
    add_cell(sim, TERRAIN_CAVE, BIOME_PLAINS, 38);
    add_cell(sim, TERRAIN_END_ISLAND, BIOME_END, 72);

    sim->portal_stockpile.location = LOC_PORTAL_ROOM;
    sim->end_stockpile.location = LOC_END;
    sim->snow_golem_project.type = PROJECT_SNOW_GOLEM;
    sim->snow_golem_project.location = LOC_SNOWFIELD;
    sim->snow_golem_project.required_blocks = 3;
    sim->route_project.type = PROJECT_STRONGHOLD_ROUTE;
    sim->route_project.location = LOC_STRONGHOLD;
    sim->route_project.required_blocks = 3;

    for (int i = 0; i < CRYSTAL_COUNT; ++i) {
        Project *p = &sim->crystal_projects[i];
        p->type = PROJECT_END_CRYSTAL_ROUTE;
        p->location = LOC_END_TOWER;
        p->required_blocks = (uint32_t)rng_range(&sim->rng, 42, 88);
        p->correctly_placed_blocks = 0;
        p->completed = false;
    }

    sim->dragon_health = DRAGON_MAX_HEALTH;
}

static void schedule_initial_events(Sim *sim)
{
    schedule_in(sim, EVT_PUMPKIN_ACQUIRED, LOC_OVERWORLD, 1.0L / 20000000.0L, 4822191, 0, 0);
}

static void maybe_schedule_end_entry(Sim *sim)
{
    if (!sim->end_entered &&
        sim->route_segments_open >= 3 &&
        sim->tnt_staged >= TNT_REQUIRED) {
        schedule_in(sim, EVT_ENTER_END, LOC_PORTAL_ROOM, 1.0L / 2000000.0L, 0, 0, 0);
        sim->end_entered = true;
    }
}

static void schedule_next_crystal_supply(Sim *sim)
{
    if (sim->active_crystal >= CRYSTAL_COUNT) {
        return;
    }
    Project *p = &sim->crystal_projects[sim->active_crystal];
    if (p->correctly_placed_blocks < p->required_blocks) {
        int batch = rng_range(&sim->rng, 3, 9);
        schedule_in(sim, EVT_END_BLOCK_DELIVERED, LOC_END_TOWER, 1.0L / 800000.0L, sim->active_crystal, batch, 0);
    }
}

static void maybe_schedule_dragon_damage(Sim *sim)
{
    if (!sim->dragon_dead &&
        sim->crystals_destroyed >= CRYSTAL_COUNT &&
        sim->tnt_in_end > 0 &&
        sim->dragon_health > 0) {
        schedule_in(sim, EVT_DRAGON_DAMAGE, LOC_END_CENTER, 1.0L / 30000000.0L, 0, 0, 0);
    }
}

static void process_event(Sim *sim, const Event *ev)
{
    char note[NOTE_LEN];
    sim->stats.queued_events_processed++;

    switch (ev->type) {
    case EVT_PUMPKIN_ACQUIRED:
        sim->portal_stockpile.pumpkins++;
        sim->stats.useful_blocks_moved++;
        export_outpost_pumpkin_milestone(sim);
        snprintf(note, sizeof(note),
                 "Enderman %d lifts the first carved pumpkin from a plains village.",
                 ev->a);
        replay_add(sim, ev->type, ev->location, ev->a, 1, 0, note);
        schedule_in(sim, EVT_PUMPKIN_REACHES_SNOWFIELD, LOC_SNOWFIELD, 1.0L / 60000000.0L, ev->a, 0, 0);
        break;

    case EVT_PUMPKIN_REACHES_SNOWFIELD:
        sim->stats.useful_blocks_moved++;
        sim->snow_golem_project.correctly_placed_blocks = 2;
        snprintf(note, sizeof(note),
                 "Enderman %d reaches the northern snowfield still carrying the pumpkin.",
                 ev->a);
        replay_add(sim, ev->type, ev->location, ev->a, 2, 3, note);
        schedule_in(sim, EVT_SNOW_GOLEM_FORMED, LOC_SNOWFIELD, 1.0L / 250000000.0L, 17, 0, 0);
        break;

    case EVT_SNOW_GOLEM_FORMED:
        sim->snow_golem_project.correctly_placed_blocks = 3;
        sim->snow_golem_project.completed = true;
        sim->stats.useful_blocks_placed += 3;
        export_snow_golem_milestone(sim);
        snprintf(note, sizeof(note),
                 "Snow Golem %d forms from two snow blocks and the transported pumpkin.",
                 ev->a);
        replay_add(sim, ev->type, ev->location, ev->a, 3, 3, note);
        schedule_in(sim, EVT_FIRST_EXPLOSION, LOC_SNOWFIELD, 1.0L / 35000000.0L, 903, 0, 0);
        break;

    case EVT_FIRST_EXPLOSION:
        sim->stats.explosions++;
        snprintf(note, sizeof(note),
                 "A provoked hostile mob misses Snow Golem 17; the blast exposes fractured terrain.");
        replay_add(sim, ev->type, ev->location, ev->a, 1, 0, note);
        schedule_in(sim, EVT_TNT_DISCOVERED, LOC_MANSION, 1.0L / 20000000.0L, 0, 0, 0);
        schedule_in(sim, EVT_ROUTE_SEGMENT_OPENED, LOC_STRONGHOLD, 1.0L / 80000000.0L, 1, 0, 0);
        break;

    case EVT_TNT_DISCOVERED:
        if (sim->active_tnt_source_remaining > 0) {
            schedule_in(sim, EVT_TNT_HAULED, LOC_STRONGHOLD, 1.0L / 4000000.0L, sim->tnt_staged + 1, 0, 0);
            break;
        }

        if (sim->mansion_tnt_rooms_remaining > 0) {
            sim->mansion_tnt_rooms_remaining--;
            sim->active_tnt_source_kind = TNT_SOURCE_MANSION_ROOM;
            sim->active_tnt_source_remaining = MANSION_TNT_PER_ROOM;
            snprintf(note, sizeof(note),
                     "Endermen expose a woodland mansion TNT room: %d usable TNT. Mansion TNT rooms left: %d.",
                     MANSION_TNT_PER_ROOM, sim->mansion_tnt_rooms_remaining);
            replay_add(sim, ev->type, LOC_MANSION, 0, MANSION_TNT_PER_ROOM, sim->mansion_tnt_rooms_remaining, note);
            schedule_in(sim, EVT_TNT_HAULED, LOC_STRONGHOLD, 1.0L / 4000000.0L, sim->tnt_staged + 1, 0, 0);
        } else if (sim->desert_temples_remaining > 0) {
            sim->desert_temples_remaining--;
            sim->stats.desert_temple_breach_attempts++;
            sim->stats.explosions++;
            sim->stats.desert_tnt_lost += DESERT_TEMPLE_TNT;
            sim->tnt_source_capacity_lost += DESERT_TEMPLE_TNT;
            snprintf(note, sizeof(note),
                     "A desert temple breach attempt reaches the sealed trap chamber badly; the pressure-plate TNT detonates and %d TNT is destroyed. Desert temples left: %d.",
                     DESERT_TEMPLE_TNT, sim->desert_temples_remaining);
            replay_add(sim, ev->type, LOC_OVERWORLD, 0, 0, sim->desert_temples_remaining, note);
            if (sim->tnt_staged < TNT_REQUIRED &&
                sim->mansion_tnt_rooms_remaining + sim->desert_temples_remaining > 0) {
                schedule_in(sim, EVT_TNT_DISCOVERED, LOC_OVERWORLD, 1.0L / 18000000.0L, 0, 0, 0);
            }
        } else {
            replay_add(sim, ev->type, LOC_OVERWORLD, 0, sim->tnt_staged, TNT_REQUIRED,
                       "No finite TNT sources remain; this timeline cannot stage enough TNT.");
        }
        break;

    case EVT_TNT_HAULED:
        if (sim->tnt_staged >= TNT_REQUIRED) {
            maybe_schedule_end_entry(sim);
            break;
        }
        if (sim->active_tnt_source_remaining <= 0) {
            schedule_in(sim, EVT_TNT_DISCOVERED, LOC_OVERWORLD, 1.0L / 18000000.0L, 0, 0, 0);
            break;
        }
        sim->active_tnt_source_remaining--;
        sim->tnt_staged++;
        sim->portal_stockpile.tnt++;
        sim->stats.useful_blocks_moved++;
        if (sim->active_tnt_source_kind == TNT_SOURCE_MANSION_ROOM) {
            sim->stats.mansion_tnt_hauled++;
        } else if (sim->active_tnt_source_kind == TNT_SOURCE_DESERT_TEMPLE) {
            sim->stats.desert_tnt_hauled++;
        }
        snprintf(note, sizeof(note),
                 "TNT staged near the portal route: %d / %d. Current source has %d TNT left.",
                 sim->tnt_staged, TNT_REQUIRED, sim->active_tnt_source_remaining);
        replay_add(sim, ev->type, ev->location, sim->active_tnt_source_kind, sim->tnt_staged, TNT_REQUIRED, note);
        if (sim->tnt_staged < TNT_REQUIRED) {
            if (sim->active_tnt_source_remaining > 0) {
                schedule_in(sim, EVT_TNT_HAULED, LOC_STRONGHOLD, 1.0L / 4000000.0L, sim->tnt_staged + 1, 0, 0);
            } else {
                sim->active_tnt_source_kind = TNT_SOURCE_NONE;
                schedule_in(sim, EVT_TNT_DISCOVERED, LOC_OVERWORLD, 1.0L / 18000000.0L, 0, 0, 0);
            }
        }
        maybe_schedule_end_entry(sim);
        break;

    case EVT_ROUTE_SEGMENT_OPENED:
        sim->route_segments_open++;
        sim->route_project.correctly_placed_blocks = (uint32_t)sim->route_segments_open;
        sim->stats.explosions++;
        snprintf(note, sizeof(note),
                 "Explosion opens route segment %d / 3 toward the completed portal room.",
                 sim->route_segments_open);
        replay_add(sim, ev->type, ev->location, 0, sim->route_segments_open, 3, note);
        if (sim->route_segments_open < 3) {
            schedule_in(sim, EVT_ROUTE_SEGMENT_OPENED, LOC_STRONGHOLD, 1.0L / 80000000.0L, sim->route_segments_open + 1, 0, 0);
        } else {
            sim->route_project.completed = true;
            replay_add(sim, ev->type, LOC_PORTAL_ROOM, 0, 12, 12,
                       "The portal room is reachable, and all twelve eyes were already generated.");
        }
        maybe_schedule_end_entry(sim);
        break;

    case EVT_ENTER_END:
        snprintf(note, sizeof(note),
                 "The first mob crosses the naturally completed End portal.");
        replay_add(sim, ev->type, LOC_END, 0, 1, 0, note);
        schedule_in(sim, EVT_TNT_TO_END, LOC_END, 1.0L / 2000000.0L, 1, 0, 0);
        schedule_next_crystal_supply(sim);
        break;

    case EVT_TNT_TO_END:
        if (sim->portal_stockpile.tnt > 0) {
            sim->portal_stockpile.tnt--;
        }
        sim->tnt_in_end++;
        sim->end_stockpile.tnt++;
        sim->stats.useful_blocks_moved++;
        sim->stats.tnt_delivered_to_end++;
        snprintf(note, sizeof(note),
                 "TNT delivered to the End: %d / %d.",
                 (int)sim->stats.tnt_delivered_to_end, TNT_REQUIRED);
        replay_add(sim, ev->type, ev->location, 0, sim->tnt_in_end, TNT_REQUIRED, note);
        if (sim->stats.tnt_delivered_to_end < TNT_REQUIRED) {
            schedule_in(sim, EVT_TNT_TO_END, LOC_END, 1.0L / 2000000.0L, (int)sim->stats.tnt_delivered_to_end + 1, 0, 0);
        }
        maybe_schedule_dragon_damage(sim);
        break;

    case EVT_END_BLOCK_DELIVERED: {
        int crystal = ev->a;
        if (crystal < 0 || crystal >= CRYSTAL_COUNT) {
            break;
        }
        Project *p = &sim->crystal_projects[crystal];
        uint32_t remaining = p->required_blocks - p->correctly_placed_blocks;
        uint32_t batch = (uint32_t)ev->b;
        if (batch > remaining) {
            batch = remaining;
        }
        p->correctly_placed_blocks += batch;
        sim->end_stockpile.end_blocks += batch;
        sim->stats.useful_blocks_moved += batch;
        sim->stats.useful_blocks_placed += batch;
        if (p->correctly_placed_blocks >= p->required_blocks) {
            sim->stats.crystal_routes_completed++;
            snprintf(note, sizeof(note),
                     "Random Enderman placements complete tower route %d using %u blocks.",
                     crystal + 1, p->required_blocks);
            replay_add(sim, EVT_CRYSTAL_ROUTE_COMPLETED, ev->location, 0,
                       crystal + 1, (int)p->required_blocks, note);
            schedule_in(sim, EVT_CRYSTAL_DESTROYED, LOC_END_TOWER, 1.0L / 15000000.0L, crystal, 0, 0);
        } else {
            schedule_next_crystal_supply(sim);
        }
        break;
    }

    case EVT_CRYSTAL_ROUTE_COMPLETED:
        break;

    case EVT_CRYSTAL_DESTROYED:
        if (ev->a < 0 || ev->a >= CRYSTAL_COUNT || sim->crystal_projects[ev->a].completed) {
            break;
        }
        sim->crystal_projects[ev->a].completed = true;
        sim->crystals_destroyed++;
        snprintf(note, sizeof(note),
                 "A snow-golem/skeleton line-up destroys End Crystal %d. Crystals left: %d.",
                 ev->a + 1, CRYSTAL_COUNT - sim->crystals_destroyed);
        replay_add(sim, ev->type, ev->location, 0, sim->crystals_destroyed, CRYSTAL_COUNT, note);
        sim->active_crystal++;
        if (sim->active_crystal < CRYSTAL_COUNT) {
            schedule_next_crystal_supply(sim);
        } else {
            replay_add(sim, ev->type, LOC_END, 0, CRYSTAL_COUNT, CRYSTAL_COUNT,
                       "All crystals are gone; dragon healing is disabled.");
            maybe_schedule_dragon_damage(sim);
        }
        break;

    case EVT_DRAGON_DAMAGE: {
        if (sim->dragon_dead || sim->crystals_destroyed < CRYSTAL_COUNT || sim->tnt_in_end <= 0) {
            break;
        }
        int used = rng_range(&sim->rng, 1, sim->tnt_in_end < 5 ? sim->tnt_in_end : 5);
        int damage = rng_range(&sim->rng, 18, 46) + used * rng_range(&sim->rng, 4, 9);
        sim->tnt_in_end -= used;
        sim->end_stockpile.tnt = (uint32_t)sim->tnt_in_end;
        sim->stats.explosions++;
        sim->stats.dragon_damage_events++;
        sim->stats.tnt_detonated_in_end += (uint64_t)used;
        sim->dragon_health -= damage;
        if (sim->dragon_health < 0) {
            sim->dragon_health = 0;
        }
        sim->stats.dragon_damage_dealt = (uint64_t)(DRAGON_MAX_HEALTH - sim->dragon_health);
        snprintf(note, sizeof(note),
                 "%d TNT detonates during a perch window for %d damage. Dragon health: %d / %d.",
                 used, damage, sim->dragon_health, DRAGON_MAX_HEALTH);
        replay_add(sim, ev->type, ev->location, 0, sim->dragon_health, DRAGON_MAX_HEALTH, note);
        if (sim->dragon_health <= 0) {
            schedule_in(sim, EVT_DRAGON_DEAD, LOC_END_CENTER, 1.0L / 1000.0L, 0, 0, 0);
        } else if (sim->tnt_in_end > 0) {
            maybe_schedule_dragon_damage(sim);
        } else {
            schedule_in(sim, EVT_TNT_TO_END, LOC_END, 1.0L / 2000000.0L, sim->tnt_in_end + 1, 0, 0);
        }
        break;
    }

    case EVT_DRAGON_DEAD:
        sim->dragon_dead = true;
        replay_add(sim, ev->type, ev->location, 0, 0, 0,
                   "The Ender Dragon dies. Minecraft has beaten itself.");
        break;

    case EVT_COUNT:
        break;
    }
}

static void usage(const char *argv0)
{
    printf("usage: %s [mode] [options]\n\n", argv0);
    printf("modes:\n");
    printf("  no mode              Run the coupled hybrid logistics chain toward dragon death.\n");
    printf("  --hybrid-chain       Same as no mode; kept for script compatibility.\n");
    printf("  --hybrid-pumpkin     Run only outpost pumpkin -> snow golem logistics.\n");
    printf("  --hybrid-tnt         Run only mansion TNT -> stronghold staging logistics.\n");
    printf("  --legacy-scheduler   Run the old milestone-scheduler prototype for comparison.\n\n");
    printf("common options:\n");
    printf("  --seed N             World-generation seed for biomes and structures.\n");
    printf("  --rng-seed N         Event RNG seed. Default: randomized each run.\n");
    printf("  --quiet              Print final summary only where supported.\n");
    printf("  --runtime-seconds N  Stop after about N real wall-clock seconds.\n");
    printf("  --seed-manifest PATH Use a vanilla seed manifest from MCP-Reborn exportMCMacroSeedManifest.\n");
    printf("  --rng-help N         Favorable-RNG assist from 0-100, default 0.\n");
    printf("                       100 means perfect assisted RNG: correct wandering, pickups,\n");
    printf("                       useful placements, and snow-golem survival where modeled.\n");
    printf("  --world-radius N     Effective generated-world radius for aggregate reports. Default: 60000000.\n");
    printf("  --structure-scale S  realistic or local. Default: realistic far-node outside world.\n");
    printf("  --replay PATH        Write replay TSV. Default: replay.tsv.\n");
    printf("  --replay-jsonl PATH  Write rich visualization replay ledger. Default: replay.jsonl.\n");
    printf("  --schem-dir DIR      Write lazy local-voxel .schem snapshots. Default: schems/schem.\n");
    printf("  --no-schems          Disable schematic snapshots.\n\n");
    printf("  --world-svg PATH     Write an SVG map of the generated macro world.\n");
    printf("  --world-only         Write requested world outputs, then exit.\n\n");
    printf("  --export-world       After the sim, export vanilla schematics and a Minecraft world\n");
    printf("                       folder for this seed under MCMacro/worlds/<name>.\n");
    printf("                       In RNG/seed-list batch mode, only the best run triggers this export.\n");
    printf("  --world-export-name NAME\n");
    printf("                       Folder name for --export-world. Default: sim_seed_<seed>[_rng_<rng>].\n\n");
    printf("  --export-example-schems\n");
    printf("                       Legacy illustrative exporter. For faithful vanilla terrain/structures,\n");
    printf("                       use MCP-Reborn-1.21: gradlew exportMCMacroVanillaExamples.\n\n");
    printf("  --seed-count N       Run N seeds, starting at --seed and incrementing by 1.\n");
    printf("  --seed-list PATH     Run candidate seeds from scanner JSONL or a plain seed list.\n");
    printf("  --rng-count N        Run N event histories on the same --seed; copy only the best replay/schems.\n");
    printf("  --jobs N             Parallel workers, max %d. By itself, runs N RNG histories on the same --seed.\n", MAX_BATCH_JOBS);
    printf("                       With --seed-list, this is only the worker count.\n");
    printf("  --batch-dir DIR      Output directory for multi-seed logs/artifacts. Default: batch_runs.\n\n");
    printf("  --calibration-report Print derived pickup-wait calibration and exit.\n\n");
    printf("hybrid options:\n");
    printf("  --hybrid-carriers N  Carrier recycling window. Default: 50,000,000 for chain.\n");
    printf("  --hybrid-tnt-target N\n");
    printf("                       TNT staging target. Default: 34 for TNT mode, 80 for chain.\n\n");
    printf("  --abstract-endgame   Continue through the old sampled End/dragon placeholder.\n");
    printf("                       Off by default so dragon kills are not over-claimed.\n\n");
    printf("legacy scheduler options:\n");
    printf("  --max-events N       Event queue cap. Default: 1,000,000.\n");
    printf("  --branches N         Milestone branching factor. Default: 1.\n");
    printf("  --boost X            Importance-sampling speed boost. Default: 1.\n");
}

static uint64_t parse_u64(const char *s, const char *name)
{
    char *end = NULL;
    errno = 0;
    uint64_t v = strtoull(s, &end, 10);
    if (errno || !end || *end) {
        fprintf(stderr, "invalid %s: %s\n", name, s);
        exit(2);
    }
    return v;
}

static uint64_t parse_seed_u64(const char *s)
{
    if (s && s[0] == '-') {
        char *end = NULL;
        errno = 0;
        int64_t v = strtoll(s, &end, 10);
        if (errno || !end || *end) {
            fprintf(stderr, "invalid seed: %s\n", s);
            exit(2);
        }
        return (uint64_t)v;
    }
    return parse_u64(s, "seed");
}

static long double parse_ld(const char *s, const char *name)
{
    char *end = NULL;
    errno = 0;
    long double v = strtold(s, &end);
    if (errno || !end || *end || v <= 0.0L) {
        fprintf(stderr, "invalid %s: %s\n", name, s);
        exit(2);
    }
    return v;
}

static uint64_t splitmix64(uint64_t *x);

static uint64_t default_event_rng_seed(uint64_t world_seed)
{
    uint64_t entropy = world_seed ^ UINT64_C(0x9e3779b97f4a7c15);
    entropy ^= (uint64_t)time(NULL) * UINT64_C(0xbf58476d1ce4e5b9);
    entropy ^= (uint64_t)clock() * UINT64_C(0x94d049bb133111eb);
    entropy ^= (uint64_t)(uintptr_t)&entropy;
#ifdef _WIN32
    LARGE_INTEGER counter;
    if (QueryPerformanceCounter(&counter)) {
        entropy ^= (uint64_t)counter.QuadPart;
    }
    entropy ^= (uint64_t)GetCurrentProcessId() << 32;
#endif
    return splitmix64(&entropy);
}

static SimConfig parse_args(int argc, char **argv)
{
    SimConfig cfg;
    cfg.seed = UINT64_C(0x4d434d6163726f21);
    cfg.rng_seed = 0;
    cfg.max_events = 1000000;
    cfg.branches = 1;
    cfg.boost = 1.0L;
    cfg.quiet = false;
    cfg.export_schem = true;
    cfg.hybrid_pumpkin = false;
    cfg.hybrid_tnt = false;
    cfg.hybrid_chain = false;
    cfg.legacy_scheduler = false;
    cfg.hybrid_tnt_target_set = false;
    cfg.hybrid_carriers_set = false;
    cfg.export_world_svg = false;
    cfg.world_only = false;
    cfg.abstract_endgame = false;
    cfg.realistic_structure_scale = true;
    cfg.calibration_report = false;
    cfg.export_example_schems = false;
    cfg.export_world = false;
    cfg.rng_seed_set = false;
    cfg.seed_count = 1;
    cfg.rng_count = 1;
    cfg.batch_jobs = 0;
    cfg.seed_list_path = NULL;
    cfg.replay_path = "replay.tsv";
    cfg.replay_jsonl_path = "replay.jsonl";
    cfg.schem_dir = "schems/schem";
    cfg.world_svg_path = "world.svg";
    cfg.batch_dir = "batch_runs";
    cfg.seed_manifest_path = NULL;
    cfg.world_export_name = NULL;
    cfg.hybrid_max_carriers = 200000;
    cfg.hybrid_tnt_target = TNT_REQUIRED;
    cfg.world_radius = 60000000;
    cfg.runtime_seconds = 0.0;
    cfg.rng_help = 0;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            usage(argv[0]);
            exit(0);
        } else if (!strcmp(argv[i], "--seed") && i + 1 < argc) {
            cfg.seed = parse_seed_u64(argv[++i]);
        } else if (!strcmp(argv[i], "--rng-seed") && i + 1 < argc) {
            cfg.rng_seed = parse_u64(argv[++i], "rng-seed");
            cfg.rng_seed_set = true;
        } else if (!strcmp(argv[i], "--branches") && i + 1 < argc) {
            uint64_t v = parse_u64(argv[++i], "branches");
            if (v == 0 || v > UINT32_MAX) {
                fprintf(stderr, "branches must be between 1 and %" PRIu32 "\n", UINT32_MAX);
                exit(2);
            }
            cfg.branches = (uint32_t)v;
        } else if (!strcmp(argv[i], "--boost") && i + 1 < argc) {
            cfg.boost = parse_ld(argv[++i], "boost");
        } else if (!strcmp(argv[i], "--quiet")) {
            cfg.quiet = true;
        } else if (!strcmp(argv[i], "--runtime-seconds") && i + 1 < argc) {
            cfg.runtime_seconds = (double)parse_ld(argv[++i], "runtime-seconds");
        } else if (!strcmp(argv[i], "--seed-manifest") && i + 1 < argc) {
            cfg.seed_manifest_path = argv[++i];
        } else if (!strcmp(argv[i], "--rng-help") && i + 1 < argc) {
            uint64_t v = parse_u64(argv[++i], "rng-help");
            if (v > 100) {
                fprintf(stderr, "rng-help must be between 0 and 100\n");
                exit(2);
            }
            cfg.rng_help = (uint32_t)v;
        } else if (!strcmp(argv[i], "--world-radius") && i + 1 < argc) {
            cfg.world_radius = parse_u64(argv[++i], "world-radius");
            if (cfg.world_radius < 1000) {
                fprintf(stderr, "world-radius must be at least 1000 blocks\n");
                exit(2);
            }
        } else if (!strcmp(argv[i], "--structure-scale") && i + 1 < argc) {
            const char *scale = argv[++i];
            if (!strcmp(scale, "local")) {
                cfg.realistic_structure_scale = false;
            } else if (!strcmp(scale, "realistic")) {
                cfg.realistic_structure_scale = true;
            } else {
                fprintf(stderr, "structure-scale must be local or realistic\n");
                exit(2);
            }
        } else if (!strcmp(argv[i], "--replay") && i + 1 < argc) {
            cfg.replay_path = argv[++i];
        } else if (!strcmp(argv[i], "--replay-jsonl") && i + 1 < argc) {
            cfg.replay_jsonl_path = argv[++i];
        } else if (!strcmp(argv[i], "--schem-dir") && i + 1 < argc) {
            cfg.schem_dir = argv[++i];
            cfg.export_schem = true;
        } else if (!strcmp(argv[i], "--no-schems")) {
            cfg.export_schem = false;
        } else if (!strcmp(argv[i], "--world-svg") && i + 1 < argc) {
            cfg.world_svg_path = argv[++i];
            cfg.export_world_svg = true;
        } else if (!strcmp(argv[i], "--world-only")) {
            cfg.world_only = true;
        } else if (!strcmp(argv[i], "--export-world")) {
            cfg.export_world = true;
        } else if (!strcmp(argv[i], "--world-export-name") && i + 1 < argc) {
            cfg.world_export_name = argv[++i];
            cfg.export_world = true;
        } else if (!strcmp(argv[i], "--seed-count") && i + 1 < argc) {
            uint64_t v = parse_u64(argv[++i], "seed-count");
            if (v == 0 || v > UINT32_MAX) {
                fprintf(stderr, "seed-count must be between 1 and %" PRIu32 "\n", UINT32_MAX);
                exit(2);
            }
            cfg.seed_count = (uint32_t)v;
        } else if (!strcmp(argv[i], "--seed-list") && i + 1 < argc) {
            cfg.seed_list_path = argv[++i];
        } else if (!strcmp(argv[i], "--rng-count") && i + 1 < argc) {
            uint64_t v = parse_u64(argv[++i], "rng-count");
            if (v == 0 || v > UINT32_MAX) {
                fprintf(stderr, "rng-count must be between 1 and %" PRIu32 "\n", UINT32_MAX);
                exit(2);
            }
            cfg.rng_count = (uint32_t)v;
        } else if (!strcmp(argv[i], "--jobs") && i + 1 < argc) {
            uint64_t v = parse_u64(argv[++i], "jobs");
            if (v == 0 || v > MAX_BATCH_JOBS) {
                fprintf(stderr, "jobs must be between 1 and %d\n", MAX_BATCH_JOBS);
                exit(2);
            }
            cfg.batch_jobs = (uint32_t)v;
        } else if (!strcmp(argv[i], "--batch-dir") && i + 1 < argc) {
            cfg.batch_dir = argv[++i];
        } else if (!strcmp(argv[i], "--calibration-report")) {
            cfg.calibration_report = true;
        } else if (!strcmp(argv[i], "--export-example-schems")) {
            cfg.export_example_schems = true;
            cfg.export_schem = true;
        } else if (!strcmp(argv[i], "--abstract-endgame")) {
            cfg.abstract_endgame = true;
        } else if (!strcmp(argv[i], "--hybrid-pumpkin")) {
            cfg.hybrid_pumpkin = true;
        } else if (!strcmp(argv[i], "--hybrid-tnt")) {
            cfg.hybrid_tnt = true;
        } else if (!strcmp(argv[i], "--hybrid-chain")) {
            cfg.hybrid_chain = true;
        } else if (!strcmp(argv[i], "--legacy-scheduler")) {
            cfg.legacy_scheduler = true;
        } else if (!strcmp(argv[i], "--hybrid-carriers") && i + 1 < argc) {
            cfg.hybrid_max_carriers = parse_u64(argv[++i], "hybrid-carriers");
            cfg.hybrid_carriers_set = true;
            if (cfg.hybrid_max_carriers == 0) {
                fprintf(stderr, "hybrid-carriers must be at least 1\n");
                exit(2);
            }
        } else if (!strcmp(argv[i], "--hybrid-tnt-target") && i + 1 < argc) {
            cfg.hybrid_tnt_target = parse_u64(argv[++i], "hybrid-tnt-target");
            cfg.hybrid_tnt_target_set = true;
            if (cfg.hybrid_tnt_target == 0) {
                fprintf(stderr, "hybrid-tnt-target must be at least 1\n");
                exit(2);
            }
        } else if (!strcmp(argv[i], "--max-events") && i + 1 < argc) {
            cfg.max_events = parse_u64(argv[++i], "max-events");
        } else {
            usage(argv[0]);
            exit(2);
        }
    }
    if (!cfg.legacy_scheduler && !cfg.hybrid_pumpkin && !cfg.hybrid_tnt &&
        !cfg.export_example_schems && !cfg.calibration_report && !cfg.world_only) {
        cfg.hybrid_chain = true;
    }
    if (cfg.legacy_scheduler && (cfg.hybrid_chain || cfg.hybrid_pumpkin || cfg.hybrid_tnt)) {
        fprintf(stderr, "--legacy-scheduler cannot be combined with hybrid modes\n");
        exit(2);
    }
    if (cfg.batch_jobs > 1 && cfg.seed_count == 1 && cfg.rng_count == 1 &&
        !cfg.seed_list_path &&
        !cfg.calibration_report && !cfg.world_only && !cfg.export_example_schems) {
        cfg.rng_count = cfg.batch_jobs;
    }
    if (cfg.seed_list_path && cfg.seed_count > 1) {
        fprintf(stderr, "--seed-list and --seed-count cannot be combined\n");
        exit(2);
    }
    if (cfg.seed_list_path && cfg.rng_count > 1) {
        fprintf(stderr, "--seed-list and --rng-count cannot be combined\n");
        exit(2);
    }
    if (cfg.seed_count > 1 && cfg.rng_count > 1) {
        fprintf(stderr, "--seed-count and --rng-count cannot be combined\n");
        exit(2);
    }
    if (cfg.hybrid_chain && !cfg.hybrid_tnt_target_set) {
        cfg.hybrid_tnt_target = 80;
    }
    if (cfg.hybrid_chain && !cfg.hybrid_carriers_set) {
        cfg.hybrid_max_carriers = 50000000;
    }
    if (!cfg.rng_seed_set) {
        cfg.rng_seed = default_event_rng_seed(cfg.seed);
    }
    return cfg;
}

static bool runtime_seconds_expired(const Sim *sim, double real_start)
{
    return sim->cfg.runtime_seconds > 0.0 &&
           wall_seconds_now() - real_start >= sim->cfg.runtime_seconds;
}

static void print_summary(const Sim *sim)
{
    int milestones = 0;
    milestones += sim->portal_stockpile.pumpkins > 0 ? 1 : 0;
    milestones += sim->snow_golem_project.completed ? 1 : 0;
    milestones += sim->stats.explosions > 0 ? 1 : 0;
    milestones += sim->tnt_staged >= TNT_REQUIRED ? 1 : 0;
    milestones += sim->route_project.completed ? 1 : 0;
    milestones += sim->end_entered ? 1 : 0;
    milestones += sim->crystals_destroyed >= CRYSTAL_COUNT ? 1 : 0;
    milestones += sim->stats.dragon_damage_events > 0 ? 1 : 0;
    milestones += sim->dragon_dead ? 1 : 0;

    const char *next_blocker = "none";
    if (sim->dragon_dead) {
        next_blocker = "dragon killed";
    } else if (sim->crystals_destroyed < CRYSTAL_COUNT) {
        next_blocker = "destroy remaining End crystals";
    } else if (sim->tnt_in_end <= 0) {
        next_blocker = "deliver more TNT to the End";
    } else if (!sim->end_entered) {
        next_blocker = "move mobs/resources through the completed portal";
    } else if (!sim->route_project.completed) {
        next_blocker = "open the stronghold route";
    } else if (sim->tnt_staged < TNT_REQUIRED) {
        next_blocker = "stage enough TNT near the portal";
    } else if (!sim->snow_golem_project.completed) {
        next_blocker = "assemble the first snow golem";
    } else if (sim->portal_stockpile.pumpkins == 0) {
        next_blocker = "extract a carved pumpkin";
    }

    printf("\n=== MCMacro summary ===\n");
    printf("configured world seed:      %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("world seed:                 %" PRIu64 "\n", sim->world_seed);
    printf("abstract seeds examined:    %" PRIu64 "\n", sim->abstract_seeds_examined);
    printf("simulated years:            %.3Lf\n", sim->stats.years);
    printf("real compute time:          %.6f seconds\n", sim->stats.real_seconds);
    printf("queue events processed:     %" PRIu64 "\n", sim->stats.queued_events_processed);
    printf("equivalent events:          %.3Le\n", sim->stats.equivalent_events);
    printf("failed milestone branches:  %.3Le\n", sim->stats.failed_timelines);
    printf("milestone progress:         %d / 9\n", milestones);
    printf("next blocker:               %s\n", next_blocker);
    printf("route segments opened:      %d / 3\n", sim->route_segments_open);
    printf("mansion TNT rooms:          %d total, %d undiscovered, %d TNT hauled\n",
           sim->mansion_tnt_rooms_total,
           sim->mansion_tnt_rooms_remaining,
           (int)sim->stats.mansion_tnt_hauled);
    printf("desert temples with TNT:    %d total, %d untried, %" PRIu64 " breach attempts\n",
           sim->desert_temples_total,
           sim->desert_temples_remaining,
           sim->stats.desert_temple_breach_attempts);
    printf("desert temple TNT:          %" PRIu64 " exposed, %d hauled, %" PRIu64 " destroyed by traps\n",
           sim->stats.desert_tnt_exposed,
           (int)sim->stats.desert_tnt_hauled,
           sim->stats.desert_tnt_lost);
    printf("theoretical TNT in sources: %d total, %d sealed/destructive, %d exposed, %d lost\n",
           sim->tnt_source_capacity_total,
           sim->desert_temples_total * DESERT_TEMPLE_TNT,
           sim->tnt_source_capacity_exposed,
           sim->tnt_source_capacity_lost);
    printf("accessible TNT staged:      %d / %d\n",
           sim->tnt_staged,
           TNT_REQUIRED);
    printf("TNT staged near portal:     %d / %d\n", sim->tnt_staged, TNT_REQUIRED);
    printf("TNT delivered to End:       %" PRIu64 " / %d\n", sim->stats.tnt_delivered_to_end, TNT_REQUIRED);
    printf("TNT currently in End:       %d\n", sim->tnt_in_end);
    printf("crystal routes completed:   %" PRIu64 " / %d\n", sim->stats.crystal_routes_completed, CRYSTAL_COUNT);
    printf("crystals destroyed:         %d / %d\n", sim->crystals_destroyed, CRYSTAL_COUNT);
    printf("dragon damage events:       %" PRIu64 "\n", sim->stats.dragon_damage_events);
    printf("dragon damage dealt:        %" PRIu64 " / %d\n", sim->stats.dragon_damage_dealt, DRAGON_MAX_HEALTH);
    printf("dragon health:              %d / %d\n", sim->dragon_health, DRAGON_MAX_HEALTH);
    printf("endermen born:              %.3Le\n", sim->stats.endermen_born);
    printf("mobs lived:                 %.3Le\n", sim->stats.mobs_lived);
    printf("random blocks moved:        %.3Le\n", sim->stats.random_blocks_moved);
    printf("useful blocks moved:        %" PRIu64 "\n", sim->stats.useful_blocks_moved);
    printf("useful blocks placed:       %" PRIu64 "\n", sim->stats.useful_blocks_placed);
    printf("explosions:                 %" PRIu64 "\n", sim->stats.explosions);
    printf("voxel arenas built:         %" PRIu64 "\n", sim->stats.voxel_arenas_built);
    printf("voxel blocks touched:       %" PRIu64 "\n", sim->stats.voxel_blocks_touched);
    printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
    printf("TNT detonated in End:       %" PRIu64 "\n", sim->stats.tnt_detonated_in_end);
    printf("replay events:              %zu\n", sim->replay.len);
    printf("replay file:                %s\n", sim->cfg.replay_path);
    if (sim->cfg.export_schem) {
        printf("schematic directory:        %s\n", sim->cfg.schem_dir);
    }
}

typedef enum {
    HR_OUTPOST_FEATURE,
    HR_OUTPOST_EXTERIOR,
    HR_PLAINS,
    HR_FOREST,
    HR_RIVERLAND,
    HR_MOUNTAIN_PASS,
    HR_SNOWFIELD_EDGE,
    HR_SNOWFIELD_ARENA,
    HR_MANSION_TNT_ROOM,
    HR_MANSION_INTERIOR,
    HR_DARK_FOREST,
    HR_CAVE_NETWORK,
    HR_STRONGHOLD_APPROACH,
    HR_STRONGHOLD_CORRIDOR,
    HR_STRONGHOLD_STAGING_ARENA,
    HR_COUNT
} HybridRegionId;

typedef enum {
    HRT_OUTPOST_FEATURE,
    HRT_OUTPOST,
    HRT_PLAINS,
    HRT_FOREST,
    HRT_RIVER,
    HRT_MOUNTAIN,
    HRT_SNOWFIELD,
    HRT_SNOW_ARENA,
    HRT_MANSION_ROOM,
    HRT_MANSION,
    HRT_CAVE,
    HRT_STRONGHOLD
} HybridRegionType;

typedef struct {
    int to;
    double distance;
    double traversal_cost;
    double hazard_rate;
} HybridEdge;

typedef struct {
    int id;
    HybridRegionType type;
    const char *name;
    int x;
    int z;
    HybridEdge edges[8];
    int edge_count;
    uint32_t aggregate_endermen;
} HybridRegion;

typedef struct {
    uint64_t id;
    uint64_t resource_id;
    int region;
    VBlock carried;
    double birth_year;
    double current_year;
    int path[512];
    int path_len;
    int moves;
    int failed_placement_opportunities;
    bool alive;
    bool replay_resource_tracked;
} HybridAgent;

typedef struct {
    uint64_t carriers_created;
    uint64_t aggregate_pickup_attempts;
    uint64_t failed_carriers;
    uint64_t carrier_deaths;
    uint64_t carrier_cap_compactions;
    uint64_t carrier_ids_recycled;
    uint64_t useless_placements;
    uint64_t region_moves;
    uint64_t snowfield_entries;
    uint64_t snowfield_place_attempts;
    uint64_t valid_pattern_checks;
    uint64_t golems_created;
    double simulated_years;
    double real_seconds;
    HybridAgent winner;
    bool success;
} HybridStats;

typedef struct {
    uint64_t mansion_rooms_examined;
    uint64_t aggregate_room_entry_attempts;
    uint64_t tnt_pickups;
    uint64_t mansion_tnt_pickups;
    uint64_t far_mansion_tnt_pickups;
    uint64_t loose_tnt_repicks;
    uint64_t tnt_pickup_competition_samples;
    long double compressed_non_tnt_pickups;
    long double tnt_pickup_wait_years;
    uint64_t failed_carriers;
    uint64_t carrier_deaths;
    uint64_t carrier_cap_compactions;
    uint64_t carrier_ids_recycled;
    uint64_t useless_placements;
    uint64_t loose_tnt_trigger_checks;
    uint64_t loose_tnt_triggered;
    uint64_t loose_tnt_destroyed;
    uint64_t loose_tnt_peak;
    uint64_t staged_tnt_repicked;
    uint64_t current_staged_tnt;
    uint64_t route_creeper_blasts;
    uint64_t route_tnt_chain_blasts;
    uint64_t outpost_pumpkin_pickups;
    uint64_t far_outpost_pumpkin_pickups;
    uint64_t loose_pumpkin_repicks;
    uint64_t pumpkin_pickups;
    uint64_t pumpkin_pickup_competition_samples;
    long double compressed_non_pumpkin_pickups;
    long double pumpkin_pickup_wait_years;
    long double tnt_pickup_mean_wait_years;
    long double pumpkin_pickup_mean_wait_years;
    uint64_t pumpkin_failed_carriers;
    uint64_t pumpkin_useless_placements;
    uint64_t pumpkin_golem_attempts;
    uint64_t snowy_biome_golem_attempts;
    uint64_t snowy_biome_golems_created;
    uint64_t regional_golems_alive;
    uint64_t regional_golem_moves;
    uint64_t regional_golem_hostile_encounters;
    uint64_t regional_golem_flame_arrow_checks;
    uint64_t regional_golem_creeper_close_calls;
    uint64_t regional_golem_flame_ignitions;
    uint64_t regional_golem_creeper_ignitions;
    uint64_t regional_golems_killed;
    uint64_t regional_golem_tnt_triggers;
    uint64_t rogue_fire_tnt_triggers;
    uint64_t stronghold_golems_created;
    uint64_t stronghold_golems_consumed;
    uint64_t current_stronghold_golems;
    uint64_t loose_pumpkin_peak;
    uint64_t region_moves;
    uint64_t macro_boundary_crossings;
    long double compressed_local_strolls;
    uint64_t staging_entries;
    uint64_t staging_place_attempts;
    uint64_t useful_staging_placements;
    uint64_t tnt_staged;
    uint64_t stronghold_blast_schematics;
    double simulated_years;
    double real_seconds;
    HybridAgent last_success;
    bool exported_first_pumpkin_pickup;
    bool exported_first_tnt_pickup;
    bool exported_first_snow_golem;
    bool success;
} HybridTntStats;

typedef struct {
    uint64_t ignition_attempts;
    uint64_t flame_arrow_checks;
    uint64_t creeper_close_calls;
    uint64_t flame_arrow_ignitions;
    uint64_t creeper_ignitions;
    uint64_t failed_local_encounters;
    uint64_t explosions;
    uint64_t tnt_consumed;
    uint64_t route_segments_opened;
    double simulated_years;
    bool success;
} HybridRouteStats;

typedef enum {
    IGNITION_NONE,
    IGNITION_FLAME_ARROW,
    IGNITION_CREEPER_BLAST
} IgnitionKind;

typedef struct {
    uint64_t local_encounters;
    uint64_t flame_arrow_checks;
    uint64_t creeper_close_calls;
    uint64_t flame_arrow_ignitions;
    uint64_t creeper_ignitions;
    uint64_t failed_local_encounters;
    uint64_t wasted_end_detonations;
    uint64_t misaligned_end_creeper_detonations;
    uint64_t successful_dragon_hits;
    uint64_t direct_creeper_dragon_hits;
    uint64_t direct_creeper_damage_dealt;
    uint64_t tnt_detonated;
    double simulated_years;
} HybridIgnitionStats;

typedef struct {
    bool ignited;
    bool useful;
    bool dragon_vulnerable;
    IgnitionKind kind;
    int tnt_used;
    int damage;
    double simulated_years;
} LocalIgnitionResult;

static bool build_stronghold_route_after_blast(LocalGrid *g, int open_segments,
                                               int tnt_on_pad, IgnitionKind kind,
                                               int used_tnt, Rng *rng,
                                               uint32_t *destroyed_blocks);

typedef enum {
    MB_PLAINS,
    MB_FOREST,
    MB_DARK_FOREST,
    MB_DESERT,
    MB_SNOWY,
    MB_OCEAN,
    MB_MOUNTAIN,
    MB_CAVE,
    MB_SWAMP,
    MB_FAR_WORLD,
    MB_COUNT
} MacroBiomeType;

typedef struct {
    int to;
    double distance;
    double traversal_cost;
    double hazard_rate;
} MacroEdge;

typedef struct {
    int id;
    MacroBiomeType type;
    int x;
    int z;
    MacroEdge edges[8];
    int edge_count;
    int span_blocks;
    bool active;
    char resolution[16];
} MacroBiomeNode;

typedef struct {
    MacroBiomeNode *nodes;
    int mansion_node;
    int stronghold_node;
    int outpost_node;
    int snow_node;
    long double far_node_area_blocks;
    long double explicit_area_blocks;
    int active_local_nodes;
    int min_x;
    int max_x;
    int min_z;
    int max_z;
    bool manifest_loaded;
    uint64_t manifest_seed;
    int portal_x;
    int portal_y;
    int portal_z;
    int manifest_mansion_nodes[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_mansion_tnt[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_mansion_x[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_mansion_y[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_mansion_z[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_mansion_count;
    int manifest_outpost_nodes[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_outpost_pumpkins[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_outpost_x[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_outpost_y[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_outpost_z[MAX_MANIFEST_STRUCTURE_SOURCES];
    int manifest_outpost_count;
    struct {
        int *nodes;
        long double *prefix_weights;
        int count;
        long double total_weight;
        int best_stronghold_node;
    } far_returns[MACRO_FAR_NODE_COUNT];
} MacroBiomeGraph;

static int macro_choose_edge(Sim *sim, const MacroBiomeGraph *graph, const MacroBiomeNode *node);
static bool macro_node_on_far_side(const MacroBiomeGraph *macro, int node_id, int far_node);

static void ledger_add_major_event(Sim *sim, const MacroBiomeGraph *macro,
                                   const char *name, const char *label,
                                   long double years, int node,
                                   const char *note);
static void ledger_add_major_event_coords(Sim *sim, const char *name,
                                          const char *label, long double years,
                                          int x, int y, int z, int node,
                                          const char *note);
static void end_crystal_approx_coords(int crystal_index, int *x, int *y, int *z);
static void print_major_event_table(const Sim *sim);

typedef struct {
    int node;
    int remaining_tnt;
    int x;
    int y;
    int z;
    bool has_coords;
    bool visited;
} MansionTntSource;

typedef struct {
    MansionTntSource *items;
    int count;
    int capacity;
    int remaining_tnt;
} MansionSourceSet;

typedef struct {
    uint64_t outposts;
    uint64_t pumpkins_remaining;
    uint64_t mansions;
    uint64_t mansion_tnt_remaining;
    uint64_t outposts_by_far_node[MACRO_FAR_NODE_COUNT];
    uint64_t pumpkins_by_far_node[MACRO_FAR_NODE_COUNT];
    uint64_t mansions_by_far_node[MACRO_FAR_NODE_COUNT];
    uint64_t mansion_tnt_by_far_node[MACRO_FAR_NODE_COUNT];
} FarFieldResources;

static const char *hybrid_region_name(int id)
{
    switch (id) {
    case HR_OUTPOST_FEATURE: return "outpost feature_targets";
    case HR_OUTPOST_EXTERIOR: return "pillager outpost exterior";
    case HR_PLAINS: return "open plains";
    case HR_FOREST: return "forest";
    case HR_RIVERLAND: return "riverland";
    case HR_MOUNTAIN_PASS: return "mountain pass";
    case HR_SNOWFIELD_EDGE: return "snowfield edge";
    case HR_SNOWFIELD_ARENA: return "snowfield voxel arena";
    case HR_MANSION_TNT_ROOM: return "woodland mansion TNT room";
    case HR_MANSION_INTERIOR: return "woodland mansion interior";
    case HR_DARK_FOREST: return "dark forest";
    case HR_CAVE_NETWORK: return "cave network";
    case HR_STRONGHOLD_APPROACH: return "stronghold approach";
    case HR_STRONGHOLD_CORRIDOR: return "stronghold corridor";
    case HR_STRONGHOLD_STAGING_ARENA: return "stronghold TNT staging arena";
    default: return "unknown";
    }
}

static const char *macro_biome_name(MacroBiomeType type)
{
    switch (type) {
    case MB_PLAINS: return "plains";
    case MB_FOREST: return "forest";
    case MB_DARK_FOREST: return "dark_oak_forest";
    case MB_DESERT: return "desert";
    case MB_SNOWY: return "snowy_plains";
    case MB_OCEAN: return "ocean";
    case MB_MOUNTAIN: return "mountains";
    case MB_CAVE: return "cave_region";
    case MB_SWAMP: return "swamp";
    case MB_FAR_WORLD: return "far_world";
    case MB_COUNT: break;
    }
    return "unknown_biome";
}

static bool macro_is_far_node(int node)
{
    return node >= MACRO_LOCAL_BIOME_COUNT && node < MACRO_BIOME_COUNT;
}

static long double macro_far_node_area_blocks(const SimConfig *cfg);
static long double macro_explicit_graph_area_blocks(void);
static long double macro_far_node_area_blocks_for_graph(const SimConfig *cfg, const MacroBiomeGraph *graph);
static double macro_node_distance(const MacroBiomeGraph *graph, int a, int b);
static double rng_help_fraction(const SimConfig *cfg);
static double rng_help_directional_factor(const SimConfig *cfg);
static long double rng_help_bias_chance(const SimConfig *cfg, long double base_chance);
static long double rng_help_golem_death_probability(const SimConfig *cfg,
                                                    long double base_death_p,
                                                    bool creeper_case);
static int run_vanilla_world_export(const SimConfig *cfg, uint64_t seed,
                                    uint64_t rng_seed, bool include_rng);

static int macro_node_span_blocks(const MacroBiomeGraph *graph, int node)
{
    if (node >= 0 && node < MACRO_BIOME_COUNT && graph->nodes[node].span_blocks > 0) {
        return graph->nodes[node].span_blocks;
    }
    return MACRO_NODE_SPAN_BLOCKS;
}

static long double macro_node_area_blocks_for_graph(const MacroBiomeGraph *graph, int node)
{
    if (macro_is_far_node(node)) {
        return graph->far_node_area_blocks > 0.0L
                   ? graph->far_node_area_blocks
                   : (long double)MACRO_NODE_SPAN_BLOCKS * (long double)MACRO_NODE_SPAN_BLOCKS;
    }
    int span = macro_node_span_blocks(graph, node);
    return (long double)span * (long double)span;
}

static bool macro_node_is_active(const MacroBiomeGraph *graph, int node)
{
    if (node < 0 || node >= MACRO_BIOME_COUNT) return false;
    return macro_is_far_node(node) || graph->nodes[node].active || !graph->manifest_loaded;
}

static int macro_far_index(int node)
{
    return macro_is_far_node(node) ? node - MACRO_LOCAL_BIOME_COUNT : -1;
}

static const char *macro_far_node_label(int node)
{
    switch (node) {
    case MACRO_FAR_NORTH: return "far_north";
    case MACRO_FAR_SOUTH: return "far_south";
    case MACRO_FAR_WEST: return "far_west";
    case MACRO_FAR_EAST: return "far_east";
    case MACRO_FAR_NORTH_WEST: return "far_north_west";
    case MACRO_FAR_NORTH_EAST: return "far_north_east";
    case MACRO_FAR_SOUTH_WEST: return "far_south_west";
    case MACRO_FAR_SOUTH_EAST: return "far_south_east";
    default: return "not_far";
    }
}

static uint64_t mix64(uint64_t x)
{
    x ^= x >> 30;
    x *= UINT64_C(0xbf58476d1ce4e5b9);
    x ^= x >> 27;
    x *= UINT64_C(0x94d049bb133111eb);
    x ^= x >> 31;
    return x;
}

static double macro_biome_cost(MacroBiomeType type)
{
    switch (type) {
    case MB_PLAINS: return 1.00;
    case MB_FOREST: return 1.28;
    case MB_DARK_FOREST: return 1.42;
    case MB_DESERT: return 1.12;
    case MB_SNOWY: return 1.35;
    case MB_OCEAN: return 4.80;
    case MB_MOUNTAIN: return 2.35;
    case MB_CAVE: return 2.05;
    case MB_SWAMP: return 2.00;
    case MB_FAR_WORLD: return 8.0;
    case MB_COUNT: break;
    }
    return 1.0;
}

static double macro_biome_hazard(MacroBiomeType type)
{
    (void)type;
    return 0.0;
/*
    switch (type) {
    case MB_PLAINS: return 0.00000;
    case MB_FOREST: return 0.00000;
    case MB_DARK_FOREST: return 0.00000;
    case MB_DESERT: return 0.00000;
    case MB_SNOWY: return 0.00000;
    case MB_OCEAN: return 0.00008;
    case MB_MOUNTAIN: return 0.00001;
    case MB_CAVE: return 0.00002;
    case MB_SWAMP: return 0.00004;
    case MB_COUNT: break;
    }
    return 0.0;
*/
}

static MacroBiomeType macro_pick_biome(uint64_t seed, int gx, int gz)
{
    uint64_t climate = mix64(seed ^ (uint64_t)(gx / 8 + 97) * UINT64_C(0x9e3779b185ebca87) ^
                             (uint64_t)(gz / 8 + 53) * UINT64_C(0xc2b2ae3d27d4eb4f));
    uint64_t patch = mix64(seed ^ (uint64_t)(gx / 3 + 211) * UINT64_C(0x165667b19e3779f9) ^
                           (uint64_t)(gz / 3 + 307) * UINT64_C(0xd6e8feb86659fd93));
    uint64_t local = mix64(seed ^ (uint64_t)(gx + 101) * UINT64_C(0x94d049bb133111eb) ^
                           (uint64_t)(gz + 233) * UINT64_C(0xbf58476d1ce4e5b9));
    int cold = (int)((climate ^ (patch >> 11)) % 100);
    int dry = (int)(((climate >> 17) ^ (local >> 9)) % 100);
    int roll = (int)((patch ^ (local >> 23)) % 100);
    if (cold < 18 || (cold < 31 && roll < 24)) return MB_SNOWY;
    if (dry < 18 || (dry < 34 && roll < 19)) return MB_DESERT;
    if (roll < 7) return MB_OCEAN;
    if (roll < 15) return MB_MOUNTAIN;
    if (roll < 23) return MB_CAVE;
    if (roll < 35) return MB_DARK_FOREST;
    if (roll < 61) return MB_FOREST;
    if (roll < 72) return MB_SWAMP;
    return MB_PLAINS;
}

static void macro_add_edge(MacroBiomeGraph *g, int from, int to, double distance)
{
    if (from < 0 || from >= MACRO_BIOME_COUNT || to < 0 || to >= MACRO_BIOME_COUNT) {
        return;
    }
    MacroBiomeNode *node = &g->nodes[from];
    if (node->edge_count >= ARRAY_LEN(node->edges)) {
        return;
    }
    MacroBiomeType dest_type = g->nodes[to].type;
    MacroEdge *e = &node->edges[node->edge_count++];
    e->to = to;
    e->distance = distance;
    e->traversal_cost = macro_biome_cost(dest_type);
    e->hazard_rate = macro_biome_hazard(dest_type);
}

static bool json_get_i64(const char *line, const char *key, int64_t *out)
{
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    const char *p = strstr(line, pattern);
    if (!p) return false;
    p += strlen(pattern);
    while (*p == ' ' || *p == '\t') ++p;
    char *end = NULL;
    errno = 0;
    long long v = strtoll(p, &end, 10);
    if (errno || end == p) return false;
    *out = (int64_t)v;
    return true;
}

static bool json_get_string(const char *line, const char *key, char *out, size_t cap)
{
    if (!cap) return false;
    char pattern[64];
    snprintf(pattern, sizeof(pattern), "\"%s\":\"", key);
    const char *p = strstr(line, pattern);
    if (!p) return false;
    p += strlen(pattern);
    size_t n = 0;
    while (*p && *p != '"' && n + 1 < cap) {
        if (*p == '\\' && p[1]) ++p;
        out[n++] = *p++;
    }
    out[n] = '\0';
    return n > 0;
}

static MacroBiomeType macro_type_from_manifest(const char *macro)
{
    if (!strcmp(macro, "forest")) return MB_FOREST;
    if (!strcmp(macro, "dark_forest")) return MB_DARK_FOREST;
    if (!strcmp(macro, "desert")) return MB_DESERT;
    if (!strcmp(macro, "snowy")) return MB_SNOWY;
    if (!strcmp(macro, "ocean")) return MB_OCEAN;
    if (!strcmp(macro, "mountain")) return MB_MOUNTAIN;
    if (!strcmp(macro, "cave")) return MB_CAVE;
    if (!strcmp(macro, "swamp")) return MB_SWAMP;
    if (!strcmp(macro, "far_world")) return MB_FAR_WORLD;
    return MB_PLAINS;
}

static void macro_reconnect_manifest_nodes(MacroBiomeGraph *g, const bool *active)
{
    int min_x = INT_MAX, max_x = INT_MIN, min_z = INT_MAX, max_z = INT_MIN;
    int *ids = (int *)malloc((size_t)MACRO_LOCAL_BIOME_COUNT * sizeof(int));
    int count = 0;
    for (int i = 0; i < MACRO_BIOME_COUNT; ++i) {
        g->nodes[i].edge_count = 0;
    }
    for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
        if (!active[i]) continue;
        MacroBiomeNode *node = &g->nodes[i];
        int span = macro_node_span_blocks(g, i);
        int half = span / 2;
        ids[count++] = i;
        g->explicit_area_blocks += (long double)span * (long double)span;
        if (node->x - half < min_x) min_x = node->x - half;
        if (node->x + half > max_x) max_x = node->x + half;
        if (node->z - half < min_z) min_z = node->z - half;
        if (node->z + half > max_z) max_z = node->z + half;
    }
    g->active_local_nodes = count;
    g->min_x = min_x;
    g->max_x = max_x;
    g->min_z = min_z;
    g->max_z = max_z;

    for (int ii = 0; ii < count; ++ii) {
        int from = ids[ii];
        double best_d[6];
        int best_id[6];
        for (int b = 0; b < 6; ++b) {
            best_d[b] = DBL_MAX;
            best_id[b] = -1;
        }
        int span_from = macro_node_span_blocks(g, from);
        for (int jj = 0; jj < count; ++jj) {
            if (ii == jj) continue;
            int to = ids[jj];
            int span_to = macro_node_span_blocks(g, to);
            double d = macro_node_distance(g, from, to);
            double limit = (double)(span_from + span_to) * 1.35;
            if (d > limit) continue;
            int slot = -1;
            for (int b = 0; b < 6; ++b) {
                if (d < best_d[b]) {
                    slot = b;
                    break;
                }
            }
            if (slot >= 0) {
                for (int b = 5; b > slot; --b) {
                    best_d[b] = best_d[b - 1];
                    best_id[b] = best_id[b - 1];
                }
                best_d[slot] = d;
                best_id[slot] = to;
            }
        }
        for (int b = 0; b < 6 && best_id[b] >= 0; ++b) {
            macro_add_edge(g, from, best_id[b], best_d[b]);
        }

        MacroBiomeNode *node = &g->nodes[from];
        int half = span_from / 2;
        int boundary_band = span_from * 2;
        if (node->x - half <= min_x + boundary_band) macro_add_edge(g, from, MACRO_FAR_WEST, (double)span_from);
        if (node->x + half >= max_x - boundary_band) macro_add_edge(g, from, MACRO_FAR_EAST, (double)span_from);
        if (node->z - half <= min_z + boundary_band) macro_add_edge(g, from, MACRO_FAR_NORTH, (double)span_from);
        if (node->z + half >= max_z - boundary_band) macro_add_edge(g, from, MACRO_FAR_SOUTH, (double)span_from);
    }
    free(ids);
}

static bool macro_load_seed_manifest(MacroBiomeGraph *g, const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    bool *active = (bool *)calloc((size_t)MACRO_LOCAL_BIOME_COUNT, sizeof(bool));
    if (!active) {
        fclose(f);
        fprintf(stderr, "failed to allocate seed manifest activity map\n");
        exit(2);
    }
    char line[4096];
    int first_outpost = -1, first_mansion = -1, first_snow = -1;
    for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
        g->nodes[i].active = false;
        g->nodes[i].span_blocks = MACRO_NODE_SPAN_BLOCKS;
        g->nodes[i].resolution[0] = '\0';
    }
    g->explicit_area_blocks = 0.0L;
    g->active_local_nodes = 0;
    while (fgets(line, sizeof(line), f)) {
        char kind[64];
        if (!json_get_string(line, "kind", kind, sizeof(kind))) continue;
        if (!strcmp(kind, "mcmacro_seed_manifest_header")) {
            int64_t seed = 0;
            if (json_get_i64(line, "seed", &seed)) g->manifest_seed = (uint64_t)seed;
        } else if (!strcmp(kind, "portal")) {
            int64_t x = 0, y = 0, z = 0, node = -1;
            json_get_i64(line, "x", &x);
            json_get_i64(line, "y", &y);
            json_get_i64(line, "z", &z);
            json_get_i64(line, "node", &node);
            g->portal_x = (int)x;
            g->portal_y = (int)y;
            g->portal_z = (int)z;
            g->stronghold_node = (node >= 0 && node < MACRO_LOCAL_BIOME_COUNT)
                                      ? (int)node
                                      : (MACRO_BIOME_H / 2) * MACRO_BIOME_W + (MACRO_BIOME_W / 2);
        } else if (!strcmp(kind, "node")) {
            int64_t id = -1, x = 0, z = 0, span = MACRO_NODE_SPAN_BLOCKS;
            char macro[64], resolution[16];
            resolution[0] = '\0';
            if (!json_get_i64(line, "id", &id) || !json_get_i64(line, "x", &x) ||
                !json_get_i64(line, "z", &z) || !json_get_string(line, "macro", macro, sizeof(macro))) {
                continue;
            }
            json_get_i64(line, "span_blocks", &span);
            json_get_string(line, "resolution", resolution, sizeof(resolution));
            if (id < 0 || id >= MACRO_LOCAL_BIOME_COUNT) continue;
            MacroBiomeNode *n = &g->nodes[(int)id];
            n->id = (int)id;
            n->type = macro_type_from_manifest(macro);
            n->x = (int)x;
            n->z = (int)z;
            n->span_blocks = span > 0 ? (int)span : MACRO_NODE_SPAN_BLOCKS;
            n->active = true;
            if (resolution[0]) {
                snprintf(n->resolution, sizeof(n->resolution), "%s", resolution);
            }
            active[(int)id] = true;
            if (n->type == MB_SNOWY && first_snow < 0) first_snow = (int)id;
        } else if (!strcmp(kind, "structure")) {
            int64_t node = -1, count = 0, x = 0, y = 64, z = 0;
            char type[64];
            if (!json_get_i64(line, "node", &node) || !json_get_i64(line, "resource_count", &count) ||
                !json_get_string(line, "type", type, sizeof(type))) {
                continue;
            }
            json_get_i64(line, "x", &x);
            json_get_i64(line, "surface_y", &y);
            json_get_i64(line, "z", &z);
            if (node < 0 || node >= MACRO_LOCAL_BIOME_COUNT || count <= 0) continue;
            if (!strcmp(type, "woodland_mansion") && g->manifest_mansion_count < MAX_MANIFEST_STRUCTURE_SOURCES) {
                int idx = g->manifest_mansion_count++;
                g->manifest_mansion_nodes[idx] = (int)node;
                g->manifest_mansion_tnt[idx] = (int)count;
                g->manifest_mansion_x[idx] = (int)x;
                g->manifest_mansion_y[idx] = (int)y;
                g->manifest_mansion_z[idx] = (int)z;
                if (first_mansion < 0) first_mansion = (int)node;
            } else if (!strcmp(type, "pillager_outpost") && g->manifest_outpost_count < MAX_MANIFEST_STRUCTURE_SOURCES) {
                int idx = g->manifest_outpost_count++;
                g->manifest_outpost_nodes[idx] = (int)node;
                g->manifest_outpost_pumpkins[idx] = (int)count;
                g->manifest_outpost_x[idx] = (int)x;
                g->manifest_outpost_y[idx] = (int)y;
                g->manifest_outpost_z[idx] = (int)z;
                if (first_outpost < 0) first_outpost = (int)node;
            }
        }
    }
    fclose(f);
    macro_reconnect_manifest_nodes(g, active);
    if (g->stronghold_node >= 0 && g->stronghold_node < MACRO_LOCAL_BIOME_COUNT) {
        g->nodes[g->stronghold_node].type = MB_SNOWY;
        g->nodes[g->stronghold_node].active = true;
    }
    free(active);
    g->manifest_loaded = true;
    if (first_mansion >= 0) g->mansion_node = first_mansion;
    if (first_outpost >= 0) g->outpost_node = first_outpost;
    if (first_snow >= 0) g->snow_node = first_snow;
    return true;
}

static void macro_generate_graph(MacroBiomeGraph *g, const SimConfig *cfg, uint64_t seed)
{
    memset(g, 0, sizeof(*g));
    g->far_node_area_blocks = macro_far_node_area_blocks(cfg);
    g->nodes = (MacroBiomeNode *)calloc((size_t)MACRO_BIOME_COUNT, sizeof(MacroBiomeNode));
    if (!g->nodes) {
        fprintf(stderr, "failed to allocate macro graph with %d nodes\n", MACRO_BIOME_COUNT);
        exit(2);
    }
    int idx = 0;
    for (int z = 0; z < MACRO_BIOME_H; ++z) {
        for (int x = 0; x < MACRO_BIOME_W; ++x, ++idx) {
            MacroBiomeNode *n = &g->nodes[idx];
            n->id = idx;
            n->type = macro_pick_biome(seed, x, z);
            n->x = (x - MACRO_BIOME_W / 2) * MACRO_NODE_SPAN_BLOCKS +
                   (int)(mix64(seed + (uint64_t)idx) % 600) - 300;
            n->z = (z - MACRO_BIOME_H / 2) * MACRO_NODE_SPAN_BLOCKS +
                   (int)(mix64(seed ^ (uint64_t)idx) % 600) - 300;
            n->span_blocks = MACRO_NODE_SPAN_BLOCKS;
            n->active = true;
            snprintf(n->resolution, sizeof(n->resolution), "default");
        }
    }

    int graph_half_w = (MACRO_BIOME_W * MACRO_NODE_SPAN_BLOCKS) / 2;
    int graph_half_h = (MACRO_BIOME_H * MACRO_NODE_SPAN_BLOCKS) / 2;
    g->nodes[MACRO_FAR_NORTH] = (MacroBiomeNode){MACRO_FAR_NORTH, MB_FAR_WORLD, 0,
                                                 -graph_half_h - MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    g->nodes[MACRO_FAR_SOUTH] = (MacroBiomeNode){MACRO_FAR_SOUTH, MB_FAR_WORLD, 0,
                                                 graph_half_h + MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    g->nodes[MACRO_FAR_WEST] = (MacroBiomeNode){MACRO_FAR_WEST, MB_FAR_WORLD,
                                                -graph_half_w - MACRO_NODE_SPAN_BLOCKS, 0, {{0}}, 0};
    g->nodes[MACRO_FAR_EAST] = (MacroBiomeNode){MACRO_FAR_EAST, MB_FAR_WORLD,
                                                graph_half_w + MACRO_NODE_SPAN_BLOCKS, 0, {{0}}, 0};
    g->nodes[MACRO_FAR_NORTH_WEST] = (MacroBiomeNode){MACRO_FAR_NORTH_WEST, MB_FAR_WORLD,
                                                      -graph_half_w - MACRO_NODE_SPAN_BLOCKS,
                                                      -graph_half_h - MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    g->nodes[MACRO_FAR_NORTH_EAST] = (MacroBiomeNode){MACRO_FAR_NORTH_EAST, MB_FAR_WORLD,
                                                      graph_half_w + MACRO_NODE_SPAN_BLOCKS,
                                                      -graph_half_h - MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    g->nodes[MACRO_FAR_SOUTH_WEST] = (MacroBiomeNode){MACRO_FAR_SOUTH_WEST, MB_FAR_WORLD,
                                                      -graph_half_w - MACRO_NODE_SPAN_BLOCKS,
                                                      graph_half_h + MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    g->nodes[MACRO_FAR_SOUTH_EAST] = (MacroBiomeNode){MACRO_FAR_SOUTH_EAST, MB_FAR_WORLD,
                                                      graph_half_w + MACRO_NODE_SPAN_BLOCKS,
                                                      graph_half_h + MACRO_NODE_SPAN_BLOCKS, {{0}}, 0};
    for (int i = MACRO_LOCAL_BIOME_COUNT; i < MACRO_BIOME_COUNT; ++i) {
        g->nodes[i].span_blocks = MACRO_NODE_SPAN_BLOCKS;
        g->nodes[i].active = true;
        snprintf(g->nodes[i].resolution, sizeof(g->nodes[i].resolution), "far");
    }
    g->explicit_area_blocks = macro_explicit_graph_area_blocks();
    g->active_local_nodes = MACRO_LOCAL_BIOME_COUNT;
    g->min_x = -graph_half_w;
    g->max_x = graph_half_w;
    g->min_z = -graph_half_h;
    g->max_z = graph_half_h;

    for (int z = 0; z < MACRO_BIOME_H; ++z) {
        for (int x = 0; x < MACRO_BIOME_W; ++x) {
            int from = z * MACRO_BIOME_W + x;
            if (x + 1 < MACRO_BIOME_W) {
                macro_add_edge(g, from, from + 1,
                               (double)MACRO_NODE_SPAN_BLOCKS * 0.94 + (double)(mix64(seed + from * 11u) % 520));
                macro_add_edge(g, from + 1, from,
                               (double)MACRO_NODE_SPAN_BLOCKS * 0.94 + (double)(mix64(seed + from * 13u) % 520));
            }
            if (z + 1 < MACRO_BIOME_H) {
                macro_add_edge(g, from, from + MACRO_BIOME_W,
                               (double)MACRO_NODE_SPAN_BLOCKS * 0.94 + (double)(mix64(seed + from * 17u) % 520));
                macro_add_edge(g, from + MACRO_BIOME_W, from,
                               (double)MACRO_NODE_SPAN_BLOCKS * 0.94 + (double)(mix64(seed + from * 19u) % 520));
            }
            if (x + 1 < MACRO_BIOME_W && z + 1 < MACRO_BIOME_H && (mix64(seed ^ (uint64_t)from) % 100) < 22) {
                macro_add_edge(g, from, from + MACRO_BIOME_W + 1, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
                macro_add_edge(g, from + MACRO_BIOME_W + 1, from, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
            if (x > 0 && z + 1 < MACRO_BIOME_H && (mix64(seed ^ (uint64_t)(from + 99)) % 100) < 18) {
                macro_add_edge(g, from, from + MACRO_BIOME_W - 1, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
                macro_add_edge(g, from + MACRO_BIOME_W - 1, from, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
            if (z == 0) {
                macro_add_edge(g, from, MACRO_FAR_NORTH, (double)MACRO_NODE_SPAN_BLOCKS);
            }
            if (z == MACRO_BIOME_H - 1) {
                macro_add_edge(g, from, MACRO_FAR_SOUTH, (double)MACRO_NODE_SPAN_BLOCKS);
            }
            if (x == 0) {
                macro_add_edge(g, from, MACRO_FAR_WEST, (double)MACRO_NODE_SPAN_BLOCKS);
            }
            if (x == MACRO_BIOME_W - 1) {
                macro_add_edge(g, from, MACRO_FAR_EAST, (double)MACRO_NODE_SPAN_BLOCKS);
            }
            if (x == 0 && z == 0) {
                macro_add_edge(g, from, MACRO_FAR_NORTH_WEST, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
            if (x == MACRO_BIOME_W - 1 && z == 0) {
                macro_add_edge(g, from, MACRO_FAR_NORTH_EAST, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
            if (x == 0 && z == MACRO_BIOME_H - 1) {
                macro_add_edge(g, from, MACRO_FAR_SOUTH_WEST, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
            if (x == MACRO_BIOME_W - 1 && z == MACRO_BIOME_H - 1) {
                macro_add_edge(g, from, MACRO_FAR_SOUTH_EAST, (double)MACRO_NODE_SPAN_BLOCKS * 1.42);
            }
        }
    }

    g->mansion_node = 3 * MACRO_BIOME_W + (MACRO_BIOME_W - 4);
    g->stronghold_node = (MACRO_BIOME_H / 2) * MACRO_BIOME_W + (MACRO_BIOME_W / 2);
    g->outpost_node = (MACRO_BIOME_H / 2) * MACRO_BIOME_W + 2;
    g->snow_node = 1 * MACRO_BIOME_W + (MACRO_BIOME_W / 2);
    g->nodes[g->mansion_node].type = MB_DARK_FOREST;
    g->nodes[g->stronghold_node].type = MB_SNOWY;
    g->nodes[g->outpost_node].type = MB_PLAINS;
    g->nodes[g->snow_node].type = MB_SNOWY;

    if (cfg->seed_manifest_path) {
        if (!macro_load_seed_manifest(g, cfg->seed_manifest_path)) {
            fprintf(stderr, "failed to load seed manifest: %s\n", cfg->seed_manifest_path);
            exit(2);
        }
        if (g->manifest_seed && g->manifest_seed != cfg->seed) {
            fprintf(stderr, "seed manifest seed %" PRIu64 " does not match --seed %" PRIu64 "\n",
                    g->manifest_seed, cfg->seed);
            exit(2);
        }
        g->far_node_area_blocks = macro_far_node_area_blocks_for_graph(cfg, g);
    }

    for (int f = 0; f < MACRO_FAR_NODE_COUNT; ++f) {
        int far_node = MACRO_LOCAL_BIOME_COUNT + f;
        int count = 0;
        for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
            if (macro_node_is_active(g, i) && macro_node_on_far_side(g, i, far_node)) {
                count++;
            }
        }
        g->far_returns[f].nodes = NULL;
        g->far_returns[f].prefix_weights = NULL;
        g->far_returns[f].count = count;
        g->far_returns[f].total_weight = 0.0L;
        g->far_returns[f].best_stronghold_node = -1;
        if (count == 0) {
            continue;
        }
        g->far_returns[f].nodes = (int *)malloc((size_t)count * sizeof(int));
        g->far_returns[f].prefix_weights = (long double *)malloc((size_t)count * sizeof(long double));
        if (!g->far_returns[f].nodes || !g->far_returns[f].prefix_weights) {
            fprintf(stderr, "out of memory while building far-return table\n");
            exit(2);
        }
        int pos = 0;
        long double accum = 0.0L;
        double best_dist = DBL_MAX;
        int best_node = -1;
        for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
            if (!macro_node_is_active(g, i) || !macro_node_on_far_side(g, i, far_node)) {
                continue;
            }
            accum += (long double)macro_node_span_blocks(g, i);
            g->far_returns[f].nodes[pos] = i;
            g->far_returns[f].prefix_weights[pos] = accum;
            pos++;
            if (g->stronghold_node >= 0) {
                double dx = (double)g->nodes[i].x - (double)g->nodes[g->stronghold_node].x;
                double dz = (double)g->nodes[i].z - (double)g->nodes[g->stronghold_node].z;
                double d = sqrt(dx * dx + dz * dz);
                if (d < best_dist) {
                    best_dist = d;
                    best_node = i;
                }
            }
        }
        g->far_returns[f].total_weight = accum;
        g->far_returns[f].best_stronghold_node = best_node;
    }
}

static void macro_free_graph(MacroBiomeGraph *g)
{
    for (int f = 0; f < MACRO_FAR_NODE_COUNT; ++f) {
        free(g->far_returns[f].nodes);
        free(g->far_returns[f].prefix_weights);
        g->far_returns[f].nodes = NULL;
        g->far_returns[f].prefix_weights = NULL;
        g->far_returns[f].count = 0;
        g->far_returns[f].total_weight = 0.0L;
        g->far_returns[f].best_stronghold_node = -1;
    }
    free(g->nodes);
    g->nodes = NULL;
}

static void print_hybrid_path_node(const MacroBiomeGraph *graph, int code)
{
    if (code >= MACRO_PATH_OFFSET) {
        int node = code - MACRO_PATH_OFFSET;
        if (node >= 0 && node < MACRO_BIOME_COUNT) {
            printf("%s_%d", macro_biome_name(graph->nodes[node].type), node);
            return;
        }
    }
    printf("%s", hybrid_region_name(code));
}

static double macro_node_distance(const MacroBiomeGraph *graph, int a, int b)
{
    double dx = (double)graph->nodes[a].x - (double)graph->nodes[b].x;
    double dz = (double)graph->nodes[a].z - (double)graph->nodes[b].z;
    return sqrt(dx * dx + dz * dz);
}

static uint64_t macro_graph_span_blocks(void)
{
    return (uint64_t)MACRO_BIOME_W * (uint64_t)MACRO_NODE_SPAN_BLOCKS;
}

static long double macro_explicit_graph_area_blocks(void)
{
    long double span = (long double)macro_graph_span_blocks();
    return span * span;
}

static long double macro_far_total_area_blocks(const SimConfig *cfg)
{
    long double r = (long double)cfg->world_radius;
    long double world_area = 3.14159265358979323846264338327950288L * r * r;
    long double explicit_area = macro_explicit_graph_area_blocks();
    if (world_area <= explicit_area) {
        return 0.0L;
    }
    return world_area - explicit_area;
}

static long double macro_far_node_area_blocks(const SimConfig *cfg)
{
    long double total = macro_far_total_area_blocks(cfg);
    return total > 0.0L ? total / (long double)MACRO_FAR_NODE_COUNT : 0.0L;
}

static long double macro_far_total_area_blocks_for_graph(const SimConfig *cfg, const MacroBiomeGraph *graph)
{
    long double r = (long double)cfg->world_radius;
    long double world_area = 3.14159265358979323846264338327950288L * r * r;
    long double explicit_area = graph && graph->explicit_area_blocks > 0.0L
                                    ? graph->explicit_area_blocks
                                    : macro_explicit_graph_area_blocks();
    if (world_area <= explicit_area) {
        return 0.0L;
    }
    return world_area - explicit_area;
}

static long double macro_far_node_area_blocks_for_graph(const SimConfig *cfg, const MacroBiomeGraph *graph)
{
    long double total = macro_far_total_area_blocks_for_graph(cfg, graph);
    return total > 0.0L ? total / (long double)MACRO_FAR_NODE_COUNT : 0.0L;
}

typedef enum {
    PICKUP_CAL_LOOSE_PUMPKIN,
    PICKUP_CAL_OUTPOST_LOCAL,
    PICKUP_CAL_OUTPOST_WORLD,
    PICKUP_CAL_LOOSE_TNT,
    PICKUP_CAL_MANSION_LOCAL,
    PICKUP_CAL_MANSION_WORLD
} PickupCalibrationKind;

typedef struct {
    const char *label;
    long double target_blocks;
    long double source_count;
    long double background_pickable_blocks;
    long double effective_endermen;
    long double any_holdable_probability;
    long double target_choice_probability;
    long double ordinary_pickup_interval_years;
    long double target_mean_wait_years;
} PickupCalibration;

static long double macro_node_area_blocks(void)
{
    return (long double)MACRO_NODE_SPAN_BLOCKS * (long double)MACRO_NODE_SPAN_BLOCKS;
}

static long double model_ticks_per_year(void)
{
    return 24000.0L * 365.0L;
}

static long double macro_biome_holdable_density(MacroBiomeType type)
{
    switch (type) {
    case MB_PLAINS: return 0.36L;
    case MB_FOREST: return 0.34L;
    case MB_DARK_FOREST: return 0.30L;
    case MB_DESERT: return 0.62L;
    case MB_SNOWY: return 0.34L;
    case MB_OCEAN: return 0.08L;
    case MB_MOUNTAIN: return 0.12L;
    case MB_CAVE: return 0.06L;
    case MB_SWAMP: return 0.24L;
    case MB_FAR_WORLD: return 0.28L;
    case MB_COUNT: break;
    }
    return 0.25L;
}

static long double macro_biome_enderman_traffic_multiplier(MacroBiomeType type)
{
    switch (type) {
    case MB_DESERT: return 0.78L;
    case MB_OCEAN: return 0.08L;
    case MB_MOUNTAIN: return 0.55L;
    case MB_CAVE: return 1.45L;
    case MB_SWAMP: return 0.42L;
    case MB_DARK_FOREST: return 0.85L;
    case MB_FAR_WORLD: return 1.0L;
    default: return 1.0L;
    }
}

static long double macro_effective_node_area_blocks(const SimConfig *cfg, const MacroBiomeGraph *macro, int node)
{
    if (macro_is_far_node(node)) {
        long double area = macro ? macro->far_node_area_blocks : macro_far_node_area_blocks(cfg);
        return area > 0.0L ? area : macro_node_area_blocks();
    }
    return macro ? macro_node_area_blocks_for_graph(macro, node) : macro_node_area_blocks();
}

static long double calibration_active_endermen_for_node(const SimConfig *cfg, const MacroBiomeGraph *macro, int node)
{
    if (node < 0 || node >= MACRO_BIOME_COUNT) {
        return 0.0L;
    }
    long double node_area = macro_effective_node_area_blocks(cfg, macro, node);
    long double active_hostile_density = 70.0L / (17.0L * 17.0L * 16.0L * 16.0L);
    long double enderman_share = 0.018L;
    return node_area * active_hostile_density * enderman_share *
           macro_biome_enderman_traffic_multiplier(macro->nodes[node].type);
}

static long double calibration_node_background_blocks(const SimConfig *cfg, const MacroBiomeGraph *macro, int node)
{
    if (node < 0 || node >= MACRO_BIOME_COUNT) {
        return macro_node_area_blocks() * 0.25L;
    }
    return macro_effective_node_area_blocks(cfg, macro, node) * macro_biome_holdable_density(macro->nodes[node].type);
}

static const char *pickup_calibration_label(PickupCalibrationKind kind)
{
    switch (kind) {
    case PICKUP_CAL_LOOSE_PUMPKIN: return "loose pumpkin in macro node";
    case PICKUP_CAL_OUTPOST_LOCAL: return "explicit outpost scarecrow pumpkins";
    case PICKUP_CAL_OUTPOST_WORLD: return "aggregate world outpost pumpkins";
    case PICKUP_CAL_LOOSE_TNT: return "loose TNT in macro node";
    case PICKUP_CAL_MANSION_LOCAL: return "explicit mansion TNT room";
    case PICKUP_CAL_MANSION_WORLD: return "aggregate world mansion TNT";
    }
    return "unknown pickup source";
}

static PickupCalibration calibrate_pickup_source(const SimConfig *cfg, const MacroBiomeGraph *macro,
                                                PickupCalibrationKind kind, int node,
                                                uint64_t target_blocks, uint64_t source_count)
{
    PickupCalibration c;
    memset(&c, 0, sizeof(c));
    c.label = pickup_calibration_label(kind);
    c.target_blocks = target_blocks ? (long double)target_blocks : 0.0L;
    c.source_count = source_count ? (long double)source_count : 1.0L;
    long double node_background = calibration_node_background_blocks(cfg, macro, node);
    long double node_endermen = calibration_active_endermen_for_node(cfg, macro, node);
    long double reachable_slots = macro_effective_node_area_blocks(cfg, macro, node) * 3.0L;
    long double source_access = 1.0L;
    long double line_of_sight = 0.70L;

    switch (kind) {
    case PICKUP_CAL_LOOSE_PUMPKIN:
        c.background_pickable_blocks = node_background;
        source_access = 0.12L;
        line_of_sight = 0.78L;
        break;
    case PICKUP_CAL_LOOSE_TNT:
        c.background_pickable_blocks = node_background;
        source_access = 0.10L;
        line_of_sight = 0.72L;
        break;
    case PICKUP_CAL_OUTPOST_LOCAL:
        c.background_pickable_blocks = 180.0L * c.source_count;
        source_access = (52.0L * 52.0L / macro_effective_node_area_blocks(cfg, macro, node)) * 0.035L * c.source_count;
        line_of_sight = 0.62L;
        reachable_slots = 52.0L * 52.0L * 3.0L * c.source_count;
        break;
    case PICKUP_CAL_MANSION_LOCAL:
        c.background_pickable_blocks = 240.0L * c.source_count;
        source_access = (32.0L * 32.0L / macro_effective_node_area_blocks(cfg, macro, node)) * 0.006L * c.source_count;
        line_of_sight = 0.52L;
        reachable_slots = 32.0L * 32.0L * 3.0L * c.source_count;
        break;
    case PICKUP_CAL_OUTPOST_WORLD:
        c.background_pickable_blocks = node_background;
        source_access = (52.0L * 52.0L / macro_effective_node_area_blocks(cfg, macro, node)) * 0.020L * c.source_count;
        line_of_sight = 0.62L;
        reachable_slots = 52.0L * 52.0L * 3.0L * c.source_count;
        break;
    case PICKUP_CAL_MANSION_WORLD:
        c.background_pickable_blocks = node_background;
        source_access = (32.0L * 32.0L / macro_effective_node_area_blocks(cfg, macro, node)) * 0.003L * c.source_count;
        line_of_sight = 0.52L;
        reachable_slots = 32.0L * 32.0L * 3.0L * c.source_count;
        break;
    }

    if (c.background_pickable_blocks < 1.0L) {
        c.background_pickable_blocks = 1.0L;
    }
    if (reachable_slots < c.background_pickable_blocks + c.target_blocks) {
        reachable_slots = c.background_pickable_blocks + c.target_blocks;
    }
    c.effective_endermen = node_endermen * source_access;
    if (c.effective_endermen < 1.0e-15L) {
        c.effective_endermen = 1.0e-15L;
    }
    c.any_holdable_probability = ((c.background_pickable_blocks + c.target_blocks) / reachable_slots) * line_of_sight;
    if (c.any_holdable_probability > 0.65L) {
        c.any_holdable_probability = 0.65L;
    }
    if (c.any_holdable_probability < 1.0e-18L) {
        c.any_holdable_probability = 1.0e-18L;
    }
    c.target_choice_probability = c.target_blocks / (c.target_blocks + c.background_pickable_blocks);
    if (c.target_choice_probability < 1.0e-18L) {
        c.target_choice_probability = 1.0e-18L;
    }
    long double pickup_goal_attempts_per_year = c.effective_endermen * model_ticks_per_year() / 20.0L;
    long double ordinary_rate = pickup_goal_attempts_per_year * c.any_holdable_probability;
    if (ordinary_rate < 1.0e-18L) {
        ordinary_rate = 1.0e-18L;
    }
    c.ordinary_pickup_interval_years = 1.0L / ordinary_rate;
    c.target_mean_wait_years = c.ordinary_pickup_interval_years / c.target_choice_probability;
    (void)cfg;
    return c;
}

static void mansion_sources_add_at(MansionSourceSet *sources, int node, int count,
                                   int x, int y, int z, bool has_coords)
{
    if (!sources->items) {
        sources->capacity = MAX_MANSION_SOURCES;
        sources->items = (MansionTntSource *)calloc((size_t)sources->capacity, sizeof(MansionTntSource));
        if (!sources->items) {
            fprintf(stderr, "failed to allocate structure source list\n");
            exit(2);
        }
    }
    if (sources->count >= sources->capacity) {
        return;
    }
    for (int i = 0; i < sources->count; ++i) {
        if (sources->items[i].node == node &&
            sources->items[i].has_coords == has_coords &&
            (!has_coords || (sources->items[i].x == x &&
                             sources->items[i].y == y &&
                             sources->items[i].z == z))) {
            sources->items[i].remaining_tnt += count;
            sources->remaining_tnt += count;
            return;
        }
    }
    MansionTntSource *src = &sources->items[sources->count++];
    src->node = node;
    src->remaining_tnt = count;
    src->x = x;
    src->y = y;
    src->z = z;
    src->has_coords = has_coords;
    src->visited = false;
    sources->remaining_tnt += count;
}

static void mansion_sources_add(MansionSourceSet *sources, int node, int count)
{
    mansion_sources_add_at(sources, node, count, 0, 64, 0, false);
}

static void mansion_sources_free(MansionSourceSet *sources)
{
    free(sources->items);
    sources->items = NULL;
    sources->count = 0;
    sources->capacity = 0;
    sources->remaining_tnt = 0;
}

static void generate_mansion_sources(const MacroBiomeGraph *graph, uint64_t seed, MansionSourceSet *sources)
{
    memset(sources, 0, sizeof(*sources));
    if (graph->manifest_loaded) {
        for (int i = 0; i < graph->manifest_mansion_count; ++i) {
            mansion_sources_add_at(sources, graph->manifest_mansion_nodes[i],
                                   graph->manifest_mansion_tnt[i],
                                   graph->manifest_mansion_x[i],
                                   graph->manifest_mansion_y[i],
                                   graph->manifest_mansion_z[i],
                                   true);
        }
        return;
    }
    for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
        if (graph->nodes[i].type != MB_DARK_FOREST) {
            continue;
        }
        uint64_t roll = mix64(seed ^ (uint64_t)i * UINT64_C(0x8cb92ba72f3d8dd7));
        if ((roll % 100) < 62) {
            mansion_sources_add(sources, i, MANSION_TNT_PER_ROOM);
        }
    }
    mansion_sources_add(sources, graph->mansion_node, MANSION_TNT_PER_ROOM);
}

static void generate_outpost_pumpkin_sources(const MacroBiomeGraph *graph, uint64_t seed, MansionSourceSet *sources)
{
    memset(sources, 0, sizeof(*sources));
    if (graph->manifest_loaded) {
        for (int i = 0; i < graph->manifest_outpost_count; ++i) {
            mansion_sources_add_at(sources, graph->manifest_outpost_nodes[i],
                                   graph->manifest_outpost_pumpkins[i],
                                   graph->manifest_outpost_x[i],
                                   graph->manifest_outpost_y[i],
                                   graph->manifest_outpost_z[i],
                                   true);
        }
        return;
    }
    for (int i = 0; i < MACRO_LOCAL_BIOME_COUNT; ++i) {
        MacroBiomeType type = graph->nodes[i].type;
        if (type != MB_PLAINS && type != MB_DESERT && type != MB_SNOWY) {
            continue;
        }
        uint64_t roll = mix64(seed ^ (uint64_t)i * UINT64_C(0xa24baed4963ee407));
        int chance = type == MB_SNOWY ? 24 : 33;
        if ((roll % 100) < chance) {
            mansion_sources_add(sources, i, OUTPOST_PUMPKINS_PER_SOURCE);
        }
    }
    mansion_sources_add(sources, graph->outpost_node, OUTPOST_PUMPKINS_PER_SOURCE);
}

static FarFieldResources generate_far_field_resources(const SimConfig *cfg, const MacroBiomeGraph *macro, uint64_t seed)
{
    FarFieldResources far_resources;
    memset(&far_resources, 0, sizeof(far_resources));
    if (!cfg->realistic_structure_scale) {
        return far_resources;
    }

    long double area = macro_far_total_area_blocks_for_graph(cfg, macro);
    if (area <= 0.0L) {
        return far_resources;
    }
    long double outposts = area / 140000000000.0L;
    long double mansions = area / 450000000000.0L;
    long double outpost_jitter = 0.86L + (long double)(mix64(seed ^ UINT64_C(0x5a7d3bd9088709ef)) % 2900) / 10000.0L;
    long double mansion_jitter = 0.82L + (long double)(mix64(seed ^ UINT64_C(0xdb13c6b957e2791d)) % 3600) / 10000.0L;
    far_resources.outposts = (uint64_t)(outposts * outpost_jitter);
    far_resources.mansions = (uint64_t)(mansions * mansion_jitter);
    if (far_resources.outposts < 1) far_resources.outposts = 1;
    if (far_resources.mansions < 1) far_resources.mansions = 1;
    far_resources.pumpkins_remaining = far_resources.outposts * OUTPOST_PUMPKINS_PER_SOURCE;
    far_resources.mansion_tnt_remaining = far_resources.mansions * MANSION_TNT_PER_ROOM;
    uint64_t outposts_left = far_resources.outposts;
    uint64_t mansions_left = far_resources.mansions;
    uint64_t weights[MACRO_FAR_NODE_COUNT];
    uint64_t total_weight = 0;
    for (int i = 0; i < MACRO_FAR_NODE_COUNT; ++i) {
        weights[i] = 850 + (mix64(seed ^ (uint64_t)(i + 1) * UINT64_C(0x9e3779b97f4a7c15)) % 350);
        total_weight += weights[i];
    }
    for (int i = 0; i < MACRO_FAR_NODE_COUNT; ++i) {
        uint64_t out = (i == MACRO_FAR_NODE_COUNT - 1) ? outposts_left :
            (uint64_t)(((long double)far_resources.outposts * (long double)weights[i]) / (long double)total_weight);
        if (out > outposts_left) out = outposts_left;
        far_resources.outposts_by_far_node[i] = out;
        far_resources.pumpkins_by_far_node[i] = out * OUTPOST_PUMPKINS_PER_SOURCE;
        outposts_left -= out;

        uint64_t mans = (i == MACRO_FAR_NODE_COUNT - 1) ? mansions_left :
            (uint64_t)(((long double)far_resources.mansions * (long double)weights[MACRO_FAR_NODE_COUNT - 1 - i]) /
                       (long double)total_weight);
        if (mans > mansions_left) mans = mansions_left;
        far_resources.mansions_by_far_node[i] = mans;
        far_resources.mansion_tnt_by_far_node[i] = mans * MANSION_TNT_PER_ROOM;
        mansions_left -= mans;
    }
    return far_resources;
}

static void ledger_add_world_manifest(Sim *sim, const MacroBiomeGraph *macro,
                                      const MansionSourceSet *mansion_sources,
                                      const MansionSourceSet *outpost_sources,
                                      const FarFieldResources *far_resources)
{
    if (sim->ledger_manifest_written) {
        return;
    }
    sim->ledger_manifest_written = true;
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"world_manifest\",\"version\":1,\"seed\":%" PRIu64
                   ",\"rng_seed\":%" PRIu64
                   ",\"macro_node_span_blocks\":%d,\"explicit_node_count\":%d,\"far_node_count\":%d"
                   ",\"explicit_graph_width_blocks\":%d,\"explicit_graph_height_blocks\":%d"
                   ",\"explicit_graph_area_blocks\":%.0Lf,\"effective_world_radius_blocks\":%" PRIu64
                   ",\"notable\":{\"mansion_node\":%d,\"outpost_node\":%d,\"snow_node\":%d,\"stronghold_node\":%d"
                   ",\"mansion_to_stronghold_blocks\":%.0f}",
                   sim->cfg.seed, sim->cfg.rng_seed, MACRO_NODE_SPAN_BLOCKS, macro->active_local_nodes,
                   MACRO_FAR_NODE_COUNT,
                   macro->max_x > macro->min_x ? macro->max_x - macro->min_x : (int)macro_graph_span_blocks(),
                   macro->max_z > macro->min_z ? macro->max_z - macro->min_z : (int)macro_graph_span_blocks(),
                   macro->explicit_area_blocks, sim->cfg.world_radius,
                   macro->mansion_node, macro->outpost_node, macro->snow_node, macro->stronghold_node,
                   macro_node_distance(macro, macro->mansion_node, macro->stronghold_node));
    ledger_appendf(ledger,
                   ",\"resources\":{\"explicit_mansions\":%d,\"explicit_mansion_tnt\":%d"
                   ",\"explicit_outposts\":%d,\"explicit_pumpkins\":%d"
                   ",\"far_outposts\":%" PRIu64 ",\"far_pumpkins\":%" PRIu64
                   ",\"far_mansions\":%" PRIu64 ",\"far_mansion_tnt\":%" PRIu64 "}",
                   mansion_sources ? mansion_sources->count : 0,
                   mansion_sources ? mansion_sources->remaining_tnt : 0,
                   outpost_sources ? outpost_sources->count : 0,
                   outpost_sources ? outpost_sources->remaining_tnt : 0,
                   far_resources ? far_resources->outposts : 0,
                   far_resources ? far_resources->pumpkins_remaining : 0,
                   far_resources ? far_resources->mansions : 0,
                   far_resources ? far_resources->mansion_tnt_remaining : 0);
    ledger_append_raw(ledger, ",\"structure_nodes\":{\"mansions\":[");
    if (mansion_sources) {
        for (int i = 0; i < mansion_sources->count; ++i) {
            if (i) ledger_append_raw(ledger, ",");
            ledger_appendf(ledger, "%d", mansion_sources->items[i].node);
        }
    }
    ledger_append_raw(ledger, "],\"outposts\":[");
    if (outpost_sources) {
        for (int i = 0; i < outpost_sources->count; ++i) {
            if (i) ledger_append_raw(ledger, ",");
            ledger_appendf(ledger, "%d", outpost_sources->items[i].node);
        }
    }
    ledger_append_raw(ledger, "]}");
    ledger_append_raw(ledger, ",\"far_nodes\":[");
    for (int i = 0; i < MACRO_FAR_NODE_COUNT; ++i) {
        int node_id = MACRO_LOCAL_BIOME_COUNT + i;
        if (i) ledger_append_raw(ledger, ",");
        ledger_appendf(ledger,
                       "{\"id\":%d,\"name\":\"%s\",\"outposts\":%" PRIu64
                       ",\"pumpkins\":%" PRIu64 ",\"mansions\":%" PRIu64
                       ",\"mansion_tnt\":%" PRIu64 "}",
                       node_id, macro_far_node_label(node_id),
                       far_resources ? far_resources->outposts_by_far_node[i] : 0,
                       far_resources ? far_resources->pumpkins_by_far_node[i] : 0,
                       far_resources ? far_resources->mansions_by_far_node[i] : 0,
                       far_resources ? far_resources->mansion_tnt_by_far_node[i] : 0);
    }
    ledger_append_raw(ledger, "],\"nodes\":[");
    bool first_node = true;
    for (int i = 0; i < MACRO_BIOME_COUNT; ++i) {
        const MacroBiomeNode *node = &macro->nodes[i];
        if (!macro_node_is_active(macro, i) || macro_is_far_node(i)) continue;
        if (!first_node) ledger_append_raw(ledger, ",");
        first_node = false;
        ledger_appendf(ledger, "{\"id\":%d,\"type\":\"%s\",\"x\":%d,\"z\":%d,\"span_blocks\":%d",
                       node->id, macro_biome_name(node->type), node->x, node->z,
                       macro_node_span_blocks(macro, i));
        if (node->resolution[0]) {
            ledger_appendf(ledger, ",\"resolution\":\"%s\"", node->resolution);
        }
        ledger_append_raw(ledger, "}");
    }
    ledger_append_raw(ledger, "]}\n");
}

static int mansion_sources_pick(Sim *sim, MansionSourceSet *sources)
{
    if (sources->remaining_tnt <= 0) {
        return -1;
    }
    int pick = rng_range(&sim->rng, 1, sources->remaining_tnt);
    for (int i = 0; i < sources->count; ++i) {
        if (sources->items[i].remaining_tnt <= 0) {
            continue;
        }
        pick -= sources->items[i].remaining_tnt;
        if (pick <= 0) {
            return i;
        }
    }
    return -1;
}

static void print_macro_scale_summary(const MacroBiomeGraph *macro)
{
    int width = macro->max_x > macro->min_x ? macro->max_x - macro->min_x : (int)macro_graph_span_blocks();
    int height = macro->max_z > macro->min_z ? macro->max_z - macro->min_z : (int)macro_graph_span_blocks();
    printf("explicit biome nodes:       %d\n", macro->active_local_nodes > 0 ? macro->active_local_nodes : MACRO_LOCAL_BIOME_COUNT);
    if (macro->manifest_loaded) {
        printf("macro node spans:           variable seed-derived cells\n");
    } else {
        printf("macro node span:            %d x %d blocks\n", MACRO_NODE_SPAN_BLOCKS, MACRO_NODE_SPAN_BLOCKS);
    }
    printf("explicit graph span:        %d x %d blocks\n", width, height);
    printf("explicit graph area:        %.0Lf blocks^2\n",
           macro->explicit_area_blocks > 0.0L ? macro->explicit_area_blocks : macro_explicit_graph_area_blocks());
}

static int macro_far_node_from_index(int idx)
{
    switch (idx) {
    case 0: return MACRO_FAR_NORTH;
    case 1: return MACRO_FAR_SOUTH;
    case 2: return MACRO_FAR_WEST;
    case 3: return MACRO_FAR_EAST;
    case 4: return MACRO_FAR_NORTH_WEST;
    case 5: return MACRO_FAR_NORTH_EAST;
    case 6: return MACRO_FAR_SOUTH_WEST;
    case 7: return MACRO_FAR_SOUTH_EAST;
    default: return MACRO_FAR_NORTH;
    }
}

static int far_resources_pick_pumpkin_node(Sim *sim, const FarFieldResources *resources)
{
    uint64_t total = resources ? resources->pumpkins_remaining : 0;
    if (total == 0) {
        return -1;
    }
    uint64_t pick = (uint64_t)(rng_unit(&sim->rng) * (long double)total);
    if (pick >= total) {
        pick = total - 1;
    }
    for (int i = 0; i < MACRO_FAR_NODE_COUNT; ++i) {
        if (pick < resources->pumpkins_by_far_node[i]) {
            return macro_far_node_from_index(i);
        }
        pick -= resources->pumpkins_by_far_node[i];
    }
    return MACRO_FAR_EAST;
}

static int far_resources_pick_tnt_node(Sim *sim, const FarFieldResources *resources)
{
    uint64_t total = resources ? resources->mansion_tnt_remaining : 0;
    if (total == 0) {
        return -1;
    }
    uint64_t pick = (uint64_t)(rng_unit(&sim->rng) * (long double)total);
    if (pick >= total) {
        pick = total - 1;
    }
    for (int i = 0; i < MACRO_FAR_NODE_COUNT; ++i) {
        if (pick < resources->mansion_tnt_by_far_node[i]) {
            return macro_far_node_from_index(i);
        }
        pick -= resources->mansion_tnt_by_far_node[i];
    }
    return MACRO_FAR_EAST;
}

static const char *macro_biome_color(MacroBiomeType type)
{
    switch (type) {
    case MB_PLAINS: return "#8ebf62";
    case MB_FOREST: return "#3f8f4b";
    case MB_DARK_FOREST: return "#1f5d3a";
    case MB_DESERT: return "#d8bf65";
    case MB_SNOWY: return "#dceef2";
    case MB_OCEAN: return "#4c85c5";
    case MB_MOUNTAIN: return "#8f8f8a";
    case MB_CAVE: return "#5a5064";
    case MB_SWAMP: return "#637a4a";
    case MB_FAR_WORLD: return "#d7d0c4";
    case MB_COUNT: break;
    }
    return "#cccccc";
}

static bool source_set_has_node(const MansionSourceSet *sources, int node)
{
    if (!sources) {
        return false;
    }
    for (int i = 0; i < sources->count; ++i) {
        if (sources->items[i].node == node) {
            return true;
        }
    }
    return false;
}

static void macro_project_svg_point(const MacroBiomeGraph *graph, int node, double *out_x, double *out_y)
{
    int min_x = graph->nodes[0].x;
    int max_x = graph->nodes[0].x;
    int min_z = graph->nodes[0].z;
    int max_z = graph->nodes[0].z;
    for (int i = 1; i < MACRO_BIOME_COUNT; ++i) {
        if (graph->nodes[i].x < min_x) min_x = graph->nodes[i].x;
        if (graph->nodes[i].x > max_x) max_x = graph->nodes[i].x;
        if (graph->nodes[i].z < min_z) min_z = graph->nodes[i].z;
        if (graph->nodes[i].z > max_z) max_z = graph->nodes[i].z;
    }
    double margin = 70.0;
    double width = 1280.0;
    double height = 980.0;
    double usable_w = width - margin * 2.0;
    double usable_h = height - margin * 2.0;
    double nx = (double)(graph->nodes[node].x - min_x) / (double)(max_x - min_x);
    double nz = (double)(graph->nodes[node].z - min_z) / (double)(max_z - min_z);
    *out_x = margin + nx * usable_w;
    *out_y = margin + nz * usable_h;
}

static void write_macro_world_svg(const Sim *sim, const MacroBiomeGraph *graph,
                                  const MansionSourceSet *mansion_sources,
                                  const MansionSourceSet *outpost_sources)
{
    if (!sim->cfg.export_world_svg) {
        return;
    }
    FILE *f = fopen(sim->cfg.world_svg_path, "wb");
    if (!f) {
        fprintf(stderr, "could not write world SVG: %s\n", sim->cfg.world_svg_path);
        return;
    }

    fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1280\" height=\"980\" viewBox=\"0 0 1280 980\">\n");
    fprintf(f, "<rect width=\"1280\" height=\"980\" fill=\"#f7f5ef\"/>\n");
    fprintf(f, "<text x=\"40\" y=\"34\" font-family=\"Consolas,monospace\" font-size=\"22\" fill=\"#2a2a2a\">MCMacro macro world seed %" PRIu64 "</text>\n", sim->cfg.seed);
    fprintf(f, "<text x=\"40\" y=\"58\" font-family=\"Consolas,monospace\" font-size=\"14\" fill=\"#555\">%d biome nodes, %d mansion TNT sources, %d pillager outpost pumpkin sources</text>\n",
            MACRO_BIOME_COUNT,
            mansion_sources ? mansion_sources->count : 0,
            outpost_sources ? outpost_sources->count : 0);

    for (int i = 0; i < MACRO_BIOME_COUNT; ++i) {
        double x1 = 0.0, y1 = 0.0;
        macro_project_svg_point(graph, i, &x1, &y1);
        for (int e = 0; e < graph->nodes[i].edge_count; ++e) {
            int to = graph->nodes[i].edges[e].to;
            if (to < i) {
                continue;
            }
            double x2 = 0.0, y2 = 0.0;
            macro_project_svg_point(graph, to, &x2, &y2);
            fprintf(f, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" stroke=\"#c7c0b3\" stroke-width=\"1\" opacity=\"0.55\"/>\n",
                    x1, y1, x2, y2);
        }
    }

    for (int i = 0; i < MACRO_BIOME_COUNT; ++i) {
        double x = 0.0, y = 0.0;
        macro_project_svg_point(graph, i, &x, &y);
        fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"7\" fill=\"%s\" stroke=\"#242424\" stroke-width=\"0.7\"><title>%s_%d (%d,%d)</title></circle>\n",
                x, y, macro_biome_color(graph->nodes[i].type),
                macro_biome_name(graph->nodes[i].type), i, graph->nodes[i].x, graph->nodes[i].z);
        if (source_set_has_node(mansion_sources, i)) {
            fprintf(f, "<rect x=\"%.1f\" y=\"%.1f\" width=\"12\" height=\"12\" fill=\"none\" stroke=\"#7b2cbf\" stroke-width=\"2\"><title>woodland mansion TNT source</title></rect>\n",
                    x - 6.0, y - 6.0);
        }
        if (source_set_has_node(outpost_sources, i)) {
            fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"12\" fill=\"none\" stroke=\"#d9480f\" stroke-width=\"2\"><title>pillager outpost pumpkin source</title></circle>\n",
                    x, y);
        }
    }

    struct {
        int node;
        const char *label;
        const char *color;
    } labels[] = {
        { graph->mansion_node, "Mansion", "#7b2cbf" },
        { graph->stronghold_node, "Stronghold", "#111111" },
        { graph->outpost_node, "Forced outpost", "#d9480f" },
        { graph->snow_node, "Snowfield", "#087f8c" },
    };
    for (int i = 0; i < ARRAY_LEN(labels); ++i) {
        double x = 0.0, y = 0.0;
        macro_project_svg_point(graph, labels[i].node, &x, &y);
        fprintf(f, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"16\" fill=\"none\" stroke=\"%s\" stroke-width=\"4\"/>\n",
                x, y, labels[i].color);
        fprintf(f, "<text x=\"%.1f\" y=\"%.1f\" font-family=\"Consolas,monospace\" font-size=\"13\" fill=\"%s\">%s_%d</text>\n",
                x + 18.0, y - 12.0, labels[i].color, labels[i].label, labels[i].node);
    }

    fprintf(f, "<g font-family=\"Consolas,monospace\" font-size=\"13\" fill=\"#333\">\n");
    fprintf(f, "<text x=\"40\" y=\"920\">Legend: colored dots = biomes, orange rings = outpost pumpkin sources, purple squares = mansion TNT sources, thick rings = forced key structures.</text>\n");
    fprintf(f, "</g>\n");
    fprintf(f, "</svg>\n");
    fclose(f);
    printf("world SVG written:          %s\n", sim->cfg.world_svg_path);
}

typedef struct {
    uint32_t counts[MACRO_BIOME_COUNT];
    uint64_t bit[MACRO_BIOME_COUNT + 1];
    uint64_t total;
} MacroNodePool;

static MacroNodePool *macro_pool_create(void)
{
    MacroNodePool *pool = (MacroNodePool *)calloc(1, sizeof(*pool));
    if (!pool) {
        fprintf(stderr, "out of memory while allocating macro node pool\n");
        exit(2);
    }
    return pool;
}

static void macro_pool_free(MacroNodePool *pool)
{
    free(pool);
}

static inline uint64_t macro_pool_total(const MacroNodePool *pool)
{
    return pool ? pool->total : 0;
}

static inline uint32_t macro_pool_get(const MacroNodePool *pool, int node)
{
    if (!pool || node < 0 || node >= MACRO_BIOME_COUNT) {
        return 0;
    }
    return pool->counts[node];
}

static inline void macro_pool_add(MacroNodePool *pool, int node, uint32_t delta)
{
    if (!pool || delta == 0 || node < 0 || node >= MACRO_BIOME_COUNT) {
        return;
    }
    pool->counts[node] += delta;
    pool->total += delta;
    for (int idx = node + 1; idx <= MACRO_BIOME_COUNT; idx += idx & -idx) {
        pool->bit[idx] += delta;
    }
}

static inline void macro_pool_sub(MacroNodePool *pool, int node, uint32_t delta)
{
    if (!pool || delta == 0 || node < 0 || node >= MACRO_BIOME_COUNT) {
        return;
    }
    if (delta > pool->counts[node]) {
        delta = pool->counts[node];
    }
    if (delta == 0) {
        return;
    }
    pool->counts[node] -= delta;
    pool->total -= delta;
    for (int idx = node + 1; idx <= MACRO_BIOME_COUNT; idx += idx & -idx) {
        pool->bit[idx] -= delta;
    }
}

static double hybrid_wait_for_tnt_pickup_competition(Sim *sim,
                                                     HybridTntStats *stats,
                                                     uint64_t tnt_candidates,
                                                     long double background_pickable_blocks,
                                                     double ordinary_pickup_interval_years)
{
    if (tnt_candidates == 0) {
        return 0.0;
    }
    if (background_pickable_blocks < 1.0L) {
        background_pickable_blocks = 1.0L;
    }
    long double p = (long double)tnt_candidates /
                    ((long double)tnt_candidates + background_pickable_blocks);
    if (p < 1.0e-18L) {
        p = 1.0e-18L;
    }
    p = rng_help_bias_chance(&sim->cfg, p);
    uint64_t attempts = sample_geometric_rare(&sim->rng, p);
    if (attempts == 0) {
        attempts = 1;
    }
    stats->tnt_pickup_competition_samples++;
    stats->compressed_non_tnt_pickups += (long double)(attempts - 1);
    stats->tnt_pickup_mean_wait_years += ordinary_pickup_interval_years / p;
    double wait_years = (double)sample_gamma_int(&sim->rng, attempts, (long double)ordinary_pickup_interval_years);
    stats->tnt_pickup_wait_years += (long double)wait_years;
    return wait_years;
}

static double hybrid_wait_for_pumpkin_pickup_competition(Sim *sim,
                                                         HybridTntStats *stats,
                                                         uint64_t pumpkin_candidates,
                                                         long double background_pickable_blocks,
                                                         double ordinary_pickup_interval_years)
{
    if (pumpkin_candidates == 0) {
        return 0.0;
    }
    if (background_pickable_blocks < 1.0L) {
        background_pickable_blocks = 1.0L;
    }
    long double p = (long double)pumpkin_candidates /
                    ((long double)pumpkin_candidates + background_pickable_blocks);
    if (p < 1.0e-18L) {
        p = 1.0e-18L;
    }
    p = rng_help_bias_chance(&sim->cfg, p);
    uint64_t attempts = sample_geometric_rare(&sim->rng, p);
    if (attempts == 0) {
        attempts = 1;
    }
    stats->pumpkin_pickup_competition_samples++;
    stats->compressed_non_pumpkin_pickups += (long double)(attempts - 1);
    stats->pumpkin_pickup_mean_wait_years += ordinary_pickup_interval_years / p;
    double wait_years = (double)sample_gamma_int(&sim->rng, attempts, (long double)ordinary_pickup_interval_years);
    stats->pumpkin_pickup_wait_years += (long double)wait_years;
    return wait_years;
}

static double hybrid_wait_for_tnt_pickup_calibrated(Sim *sim, const MacroBiomeGraph *macro,
                                                    HybridTntStats *stats,
                                                    PickupCalibrationKind kind, int node,
                                                    uint64_t tnt_candidates, uint64_t source_count)
{
    PickupCalibration c = calibrate_pickup_source(&sim->cfg, macro, kind, node, tnt_candidates, source_count);
    return hybrid_wait_for_tnt_pickup_competition(sim, stats, tnt_candidates,
                                                  c.background_pickable_blocks,
                                                  (double)c.ordinary_pickup_interval_years);
}

static double hybrid_wait_for_pumpkin_pickup_calibrated(Sim *sim, const MacroBiomeGraph *macro,
                                                        HybridTntStats *stats,
                                                        PickupCalibrationKind kind, int node,
                                                        uint64_t pumpkin_candidates, uint64_t source_count)
{
    PickupCalibration c = calibrate_pickup_source(&sim->cfg, macro, kind, node, pumpkin_candidates, source_count);
    return hybrid_wait_for_pumpkin_pickup_competition(sim, stats, pumpkin_candidates,
                                                      c.background_pickable_blocks,
                                                      (double)c.ordinary_pickup_interval_years);
}

static int macro_pool_pick(Sim *sim, const MacroNodePool *pool)
{
    uint64_t total = macro_pool_total(pool);
    if (total == 0) {
        return -1;
    }
    uint64_t pick = (uint64_t)(rng_unit(&sim->rng) * (long double)total);
    if (pick >= total) {
        pick = total - 1;
    }
    int pos = 0;
    for (int bit_mask = 1 << 15; bit_mask > 0; bit_mask >>= 1) {
        int next = pos + bit_mask;
        if (next <= MACRO_BIOME_COUNT && pool->bit[next] <= pick) {
            pick -= pool->bit[next];
            pos = next;
        }
    }
    return pos < MACRO_BIOME_COUNT ? pos : (MACRO_BIOME_COUNT - 1);
}

static void macro_consume_loose_tnt_at_node(Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
                                            MacroNodePool *loose_tnt, uint32_t *current_staged_tnt,
                                            int node, uint32_t max_use)
{
    uint32_t at_node = macro_pool_get(loose_tnt, node);
    if (at_node == 0) {
        return;
    }
    uint32_t used = at_node < max_use ? at_node : max_use;
    if (used == 0) {
        used = 1;
    }
    if (used > 1) {
        used = (uint32_t)rng_range(&sim->rng, 1, (int)used);
    }
    uint32_t staged_used = 0;
    if (node == macro->stronghold_node && current_staged_tnt && *current_staged_tnt > 0) {
        uint32_t before = at_node;
        for (uint32_t i = 0; i < used && *current_staged_tnt > 0 && before > 0; ++i) {
            long double staged_share = (long double)(*current_staged_tnt) / (long double)before;
            if (rng_unit(&sim->rng) < staged_share) {
                (*current_staged_tnt)--;
                (void)ledger_take_staged_tnt_resource(sim);
                staged_used++;
            }
            before--;
        }
        if (staged_used > 0) {
            stats->current_staged_tnt = *current_staged_tnt;
        }
    }
    macro_pool_sub(loose_tnt, node, used);
    stats->loose_tnt_triggered += used;
    stats->loose_tnt_destroyed += used;
}

static void macro_maybe_trigger_rogue_fire(Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
                                           MacroNodePool *loose_tnt, uint32_t *current_staged_tnt)
{
    uint64_t total = macro_pool_total(loose_tnt);
    if (total == 0) {
        return;
    }
    long double p = 0.000000000012L * (long double)total;
    if (p > 0.0000008L) {
        p = 0.0000008L;
    }
    if (rng_unit(&sim->rng) >= p) {
        return;
    }
    int node = macro_pool_pick(sim, loose_tnt);
    if (node < 0) {
        return;
    }
    macro_consume_loose_tnt_at_node(sim, macro, stats, loose_tnt, current_staged_tnt, node, 1);
    stats->rogue_fire_tnt_triggers++;
}

static void macro_tick_regional_snow_golems(Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
                                            MacroNodePool *regional_golems, MacroNodePool *loose_tnt,
                                            uint32_t *current_staged_tnt, uint32_t *current_stronghold_golems)
{
    macro_maybe_trigger_rogue_fire(sim, macro, stats, loose_tnt, current_staged_tnt);

    uint64_t total_golems = macro_pool_total(regional_golems);
    if (total_golems == 0) {
        return;
    }

    long double active_p = 0.018L * (long double)total_golems;
    if (active_p > 0.72L) {
        active_p = 0.72L;
    }
    if (rng_unit(&sim->rng) >= active_p) {
        return;
    }

    int node = macro_pool_pick(sim, regional_golems);
    uint32_t golems_here = macro_pool_get(regional_golems, node);
    if (node < 0 || golems_here == 0) {
        return;
    }

    const MacroBiomeNode *biome = &macro->nodes[node];
    double encounter_weight = biome->type == MB_SNOWY ? 0.48 : 0.64;
    double move_weight = biome->edge_count > 0 ? 0.22 : 0.0;
    double total = encounter_weight + move_weight + 0.14;
    double pick = (double)rng_unit(&sim->rng) * total;

    if ((pick -= encounter_weight) <= 0.0) {
        stats->regional_golem_hostile_encounters++;
        stats->loose_tnt_trigger_checks++;

        bool creeper_case = rng_unit(&sim->rng) < 0.70L;
        if (creeper_case) {
            stats->regional_golem_creeper_close_calls++;
        } else {
            stats->regional_golem_flame_arrow_checks++;
        }

        if (macro_pool_get(loose_tnt, node) > 0) {
            long double trigger_p = creeper_case ? 0.045L : 0.0025L;
            if (rng_unit(&sim->rng) < trigger_p) {
                macro_consume_loose_tnt_at_node(sim, macro, stats, loose_tnt, current_staged_tnt, node,
                                                creeper_case ? 3U : 1U);
                stats->regional_golem_tnt_triggers++;
                if (creeper_case) {
                    stats->regional_golem_creeper_ignitions++;
                } else {
                    stats->regional_golem_flame_ignitions++;
                }
            }
        }

        long double death_p = rng_help_golem_death_probability(&sim->cfg,
                                                               creeper_case ? 0.95L : 0.78L,
                                                               creeper_case);
        if (rng_unit(&sim->rng) < death_p) {
            (void)replay_take_regional_golem_pumpkin(sim, node, golems_here, NULL);
            macro_pool_sub(regional_golems, node, 1);
            stats->regional_golems_killed++;
            stats->regional_golems_alive = macro_pool_total(regional_golems);
        }
        return;
    }

    if ((pick -= move_weight) <= 0.0 && biome->edge_count > 0) {
        int edge_idx = macro_choose_edge(sim, macro, biome);
        if (edge_idx < 0) {
            return;
        }
        int dest = biome->edges[edge_idx].to;
        ReplayGolemPumpkin moved_pumpkin;
        bool moved_has_pumpkin = replay_take_regional_golem_pumpkin(sim, node, golems_here,
                                                                    &moved_pumpkin);
        macro_pool_sub(regional_golems, node, 1);
        if (dest == macro->stronghold_node) {
            (*current_stronghold_golems)++;
            if (moved_has_pumpkin) {
                replay_store_stronghold_golem_pumpkin(sim, &moved_pumpkin, dest, 0);
            }
            stats->stronghold_golems_created++;
            stats->current_stronghold_golems = *current_stronghold_golems;
        } else {
            macro_pool_add(regional_golems, dest, 1);
            if (moved_has_pumpkin) {
                replay_store_regional_golem_pumpkin(sim, dest, 0, &moved_pumpkin);
            }
        }
        stats->regional_golem_moves++;
        stats->regional_golems_alive = macro_pool_total(regional_golems);
    }
}

static void macro_advance_regional_snow_golems_during_end(
    Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
    MacroNodePool *regional_golems, MacroNodePool *loose_tnt,
    uint32_t *current_staged_tnt, uint32_t *current_stronghold_golems)
{
    uint64_t total = macro_pool_total(regional_golems);
    int event_budget = 1 + (int)(total / 32U);
    if (event_budget > 64) {
        event_budget = 64;
    }
    for (int i = 0; i < event_budget; ++i) {
        macro_tick_regional_snow_golems(sim, macro, stats, regional_golems,
                                        loose_tnt, current_staged_tnt,
                                        current_stronghold_golems);
    }
}

static void compact_carrier_window(HybridTntStats *stats, uint64_t *carrier_id, uint64_t carrier_cap)
{
    if (carrier_cap == 0 || *carrier_id <= carrier_cap) {
        return;
    }
    stats->carrier_cap_compactions++;
    stats->carrier_ids_recycled += *carrier_id - 1;
    *carrier_id = 1;
}

static void stronghold_maybe_creeper_or_tnt_blast(Sim *sim, const MacroBiomeGraph *macro,
                                                  HybridTntStats *tstats, HybridRouteStats *route,
                                                  MacroNodePool *loose_tnt, uint32_t *current_staged_tnt,
                                                  uint32_t *current_stronghold_golems,
                                                  double current_year)
{
    if (route->route_segments_opened >= 3) {
        return;
    }
    if (*current_stronghold_golems == 0) {
        tstats->current_stronghold_golems = 0;
        return;
    }

    route->ignition_attempts++;
    long double encounter_p = *current_staged_tnt > 0 ? 0.00055L : 0.00010L;
    if (rng_unit(&sim->rng) >= encounter_p) {
        route->failed_local_encounters++;
        return;
    }

    bool creeper_case = rng_unit(&sim->rng) < 0.78L;
    bool tnt_chained = false;
    int used_tnt = 0;
    uint64_t exploded_tnt_ids[8] = {0};
    int exploded_tnt_id_count = 0;
    uint64_t involved_golem_ordinal = tstats->stronghold_golems_consumed + 1;
    ReplayGolemPumpkin involved_pumpkin;
    memset(&involved_pumpkin, 0, sizeof(involved_pumpkin));
    bool has_involved_pumpkin = false;
    route->creeper_close_calls += creeper_case ? 1 : 0;
    route->flame_arrow_checks += creeper_case ? 0 : 1;

    long double route_geometry_p = rng_help_bias_chance(
        &sim->cfg, *current_staged_tnt > 0 ? 0.11L : 0.025L);
    if (rng_unit(&sim->rng) >= route_geometry_p) {
        long double failed_death_p = rng_help_golem_death_probability(&sim->cfg, 0.72L, false);
        if (!creeper_case && *current_stronghold_golems > 0 && rng_unit(&sim->rng) < failed_death_p) {
            has_involved_pumpkin = replay_take_stronghold_golem_pumpkin(sim, *current_stronghold_golems,
                                                                        &involved_pumpkin);
            (*current_stronghold_golems)--;
            tstats->stronghold_golems_consumed++;
            tstats->current_stronghold_golems = *current_stronghold_golems;
        }
        route->failed_local_encounters++;
        return;
    }

    if (*current_staged_tnt > 0) {
        long double chain_p = creeper_case ? 0.70L : 0.025L;
        if (rng_unit(&sim->rng) < chain_p) {
            tnt_chained = true;
            int max_use = *current_staged_tnt < 5 ? (int)*current_staged_tnt : 5;
            used_tnt = rng_range(&sim->rng, 1, max_use);
            uint32_t sh_loose = macro_pool_get(loose_tnt, macro->stronghold_node);
            if ((uint32_t)used_tnt > sh_loose) {
                used_tnt = (int)sh_loose;
            }
            if (used_tnt > 0) {
                macro_pool_sub(loose_tnt, macro->stronghold_node, (uint32_t)used_tnt);
                *current_staged_tnt -= (uint32_t)used_tnt;
                tstats->current_staged_tnt = *current_staged_tnt;
                route->tnt_consumed += (uint64_t)used_tnt;
                route->explosions++;
                tstats->route_tnt_chain_blasts++;
                for (int i = 0; i < used_tnt && i < (int)ARRAY_LEN(exploded_tnt_ids); ++i) {
                    exploded_tnt_ids[exploded_tnt_id_count++] = ledger_take_staged_tnt_resource(sim);
                }
                if (creeper_case) route->creeper_ignitions++;
                else route->flame_arrow_ignitions++;
            } else {
                tnt_chained = false;
            }
        }
    }

    if (!tnt_chained && creeper_case) {
        route->explosions++;
        tstats->route_creeper_blasts++;
    }
    if (!tnt_chained && !creeper_case) {
        long double failed_death_p = rng_help_golem_death_probability(&sim->cfg, 0.72L, false);
        if (*current_stronghold_golems > 0 && rng_unit(&sim->rng) < failed_death_p) {
            has_involved_pumpkin = replay_take_stronghold_golem_pumpkin(sim, *current_stronghold_golems,
                                                                        &involved_pumpkin);
            (*current_stronghold_golems)--;
            tstats->stronghold_golems_consumed++;
            tstats->current_stronghold_golems = *current_stronghold_golems;
        }
        route->failed_local_encounters++;
        return;
    }

    /*
     * Pick the golem responsible for this actual blast independently of whether
     * it survives. Golem state is aggregated, so this binds the encounter to a
     * retained representative pumpkin provenance record for replay.
     */
    has_involved_pumpkin =
        replay_select_stronghold_golem_pumpkin(sim, &involved_pumpkin);
    if (has_involved_pumpkin) {
        involved_golem_ordinal = involved_pumpkin.pumpkin_id;
    }

    long double blast_death_p = rng_help_golem_death_probability(&sim->cfg,
                                                                 creeper_case ? 0.95L : 0.78L,
                                                                 creeper_case);
    if (*current_stronghold_golems > 0 && rng_unit(&sim->rng) < blast_death_p) {
        if (has_involved_pumpkin) {
            replay_remove_stronghold_golem_pumpkin(sim, involved_pumpkin.pumpkin_id);
        } else {
            (void)replay_take_stronghold_golem_pumpkin(sim, *current_stronghold_golems, NULL);
        }
        (*current_stronghold_golems)--;
        tstats->stronghold_golems_consumed++;
    }
    tstats->current_stronghold_golems = *current_stronghold_golems;

    long double open_p = tnt_chained
        ? 1.0L - powl(creeper_case ? 0.78L : 0.84L, (long double)(used_tnt > 0 ? used_tnt : 1))
        : 0.055L;
    open_p = rng_help_bias_chance(&sim->cfg, open_p);
    bool opens_route = rng_unit(&sim->rng) < open_p;
    LocalGrid blast_grid = grid_create(21, 8, 21, "MCMacro Stronghold Route Voxel Blast", "minecraft:dripstone_caves");
    uint32_t destroyed = 0;
    bool connected = build_stronghold_route_after_blast(&blast_grid, (int)route->route_segments_opened,
                                                        (int)*current_staged_tnt,
                                                        creeper_case ? IGNITION_CREEPER_BLAST : IGNITION_FLAME_ARROW,
                                                        used_tnt, &sim->rng, &destroyed);
    uint64_t blast_index = ++tstats->stronghold_blast_schematics;
    if (opens_route && connected) {
        route->route_segments_opened++;
        char major_note[NOTE_LEN];
        snprintf(major_note, sizeof(major_note),
                 "segment=%" PRIu64 "/3; golem=%" PRIu64 "; ignition=%s; tnt_used=%d",
                 route->route_segments_opened, involved_golem_ordinal,
                 creeper_case ? "creeper" : "flame_arrow", used_tnt);
        if (route->route_segments_opened == 1) {
            ledger_add_major_event(sim, macro, "first_stronghold_route_blast",
                                   "First stronghold route blast",
                                   (long double)current_year, macro->stronghold_node,
                                   major_note);
        } else if (route->route_segments_opened == 3) {
            ledger_add_major_event(sim, macro, "stronghold_route_completed",
                                   "Stronghold route completed",
                                   (long double)current_year, macro->stronghold_node,
                                   major_note);
        }
        ledger_add_golem_route_event(sim, current_year, involved_golem_ordinal,
                                     route->route_segments_opened, creeper_case,
                                     tnt_chained, used_tnt);
        if (has_involved_pumpkin) {
            replay_golem_pumpkin_append_node(&involved_pumpkin, macro->stronghold_node);
            ledger_add_pumpkin_route_resource_event(sim, current_year, involved_pumpkin.pumpkin_id,
                                                    macro->stronghold_node, involved_golem_ordinal,
                                                    route->route_segments_opened, creeper_case,
                                                    tnt_chained, used_tnt,
                                                    &involved_pumpkin,
                                                    macro->portal_x, macro->portal_y, macro->portal_z);
        }
        char file_name[96];
        snprintf(file_name, sizeof(file_name), "chain_04_stronghold_explosion_%04" PRIu64 "_opened_segment_%02" PRIu64 ".schem",
                 blast_index, route->route_segments_opened);
        export_grid_if_enabled(sim, &blast_grid, file_name);
    } else {
        char file_name[96];
        snprintf(file_name, sizeof(file_name), "chain_04_stronghold_explosion_%04" PRIu64 "_near_miss.schem",
                 blast_index);
        export_grid_if_enabled(sim, &blast_grid, file_name);
        route->failed_local_encounters++;
    }
    for (int i = 0; i < exploded_tnt_id_count; ++i) {
        if (exploded_tnt_ids[i] != 0) {
            ledger_add_tnt_explosion_resource_event(sim, current_year, exploded_tnt_ids[i],
                                                    macro->stronghold_node,
                                                    involved_golem_ordinal,
                                                    route->route_segments_opened,
                                                    used_tnt, opens_route && connected);
        }
    }
    sim->stats.voxel_arenas_built++;
    sim->stats.voxel_blocks_touched += (uint64_t)blast_grid.sx * (uint64_t)blast_grid.sy * (uint64_t)blast_grid.sz;
    (void)destroyed;
    grid_free(&blast_grid);
}

static void hybrid_add_edge(HybridRegion *regions, int from, int to, double distance, double cost, double hazard)
{
    HybridRegion *r = &regions[from];
    if (r->edge_count >= ARRAY_LEN(r->edges)) {
        return;
    }
    HybridEdge *e = &r->edges[r->edge_count++];
    e->to = to;
    e->distance = distance;
    e->traversal_cost = cost;
    e->hazard_rate = hazard;
}

static void hybrid_add_bidir(HybridRegion *regions, int a, int b, double distance, double cost, double hazard)
{
    hybrid_add_edge(regions, a, b, distance, cost, hazard);
    hybrid_add_edge(regions, b, a, distance, cost, hazard);
}

static void hybrid_build_graph(HybridRegion *regions)
{
    memset(regions, 0, sizeof(HybridRegion) * HR_COUNT);
    regions[HR_OUTPOST_FEATURE] = (HybridRegion){HR_OUTPOST_FEATURE, HRT_OUTPOST_FEATURE, "outpost feature_targets", -3200, 900, {{0}}, 0, 18};
    regions[HR_OUTPOST_EXTERIOR] = (HybridRegion){HR_OUTPOST_EXTERIOR, HRT_OUTPOST, "pillager outpost exterior", -3190, 900, {{0}}, 0, 46};
    regions[HR_PLAINS] = (HybridRegion){HR_PLAINS, HRT_PLAINS, "open plains", -2600, 700, {{0}}, 0, 140};
    regions[HR_FOREST] = (HybridRegion){HR_FOREST, HRT_FOREST, "forest", -1800, 400, {{0}}, 0, 92};
    regions[HR_RIVERLAND] = (HybridRegion){HR_RIVERLAND, HRT_RIVER, "riverland", -900, 100, {{0}}, 0, 55};
    regions[HR_MOUNTAIN_PASS] = (HybridRegion){HR_MOUNTAIN_PASS, HRT_MOUNTAIN, "mountain pass", -250, -300, {{0}}, 0, 38};
    regions[HR_SNOWFIELD_EDGE] = (HybridRegion){HR_SNOWFIELD_EDGE, HRT_SNOWFIELD, "snowfield edge", 350, -700, {{0}}, 0, 74};
    regions[HR_SNOWFIELD_ARENA] = (HybridRegion){HR_SNOWFIELD_ARENA, HRT_SNOW_ARENA, "snowfield voxel arena", 420, -760, {{0}}, 0, 22};
    regions[HR_MANSION_TNT_ROOM] = (HybridRegion){HR_MANSION_TNT_ROOM, HRT_MANSION_ROOM, "woodland mansion TNT room", 5200, -3600, {{0}}, 0, 6};
    regions[HR_MANSION_INTERIOR] = (HybridRegion){HR_MANSION_INTERIOR, HRT_MANSION, "woodland mansion interior", 5190, -3600, {{0}}, 0, 24};
    regions[HR_DARK_FOREST] = (HybridRegion){HR_DARK_FOREST, HRT_FOREST, "dark forest", 5000, -3400, {{0}}, 0, 68};
    regions[HR_CAVE_NETWORK] = (HybridRegion){HR_CAVE_NETWORK, HRT_CAVE, "cave network", 3800, -2600, {{0}}, 0, 44};
    regions[HR_STRONGHOLD_APPROACH] = (HybridRegion){HR_STRONGHOLD_APPROACH, HRT_STRONGHOLD, "stronghold approach", 2100, -1500, {{0}}, 0, 32};
    regions[HR_STRONGHOLD_CORRIDOR] = (HybridRegion){HR_STRONGHOLD_CORRIDOR, HRT_STRONGHOLD, "stronghold corridor", 1980, -1470, {{0}}, 0, 18};
    regions[HR_STRONGHOLD_STAGING_ARENA] = (HybridRegion){HR_STRONGHOLD_STAGING_ARENA, HRT_STRONGHOLD, "stronghold TNT staging arena", 1950, -1460, {{0}}, 0, 10};

    hybrid_add_bidir(regions, HR_OUTPOST_FEATURE, HR_OUTPOST_EXTERIOR, 16.0, 0.8, 0.001);
    hybrid_add_bidir(regions, HR_OUTPOST_EXTERIOR, HR_PLAINS, 740.0, 1.0, 0.010);
    hybrid_add_bidir(regions, HR_PLAINS, HR_FOREST, 920.0, 1.35, 0.014);
    hybrid_add_bidir(regions, HR_PLAINS, HR_RIVERLAND, 1250.0, 1.8, 0.030);
    hybrid_add_bidir(regions, HR_FOREST, HR_RIVERLAND, 820.0, 1.4, 0.018);
    hybrid_add_bidir(regions, HR_FOREST, HR_MOUNTAIN_PASS, 1550.0, 2.4, 0.030);
    hybrid_add_bidir(regions, HR_RIVERLAND, HR_MOUNTAIN_PASS, 980.0, 2.8, 0.055);
    hybrid_add_bidir(regions, HR_MOUNTAIN_PASS, HR_SNOWFIELD_EDGE, 920.0, 1.9, 0.022);
    hybrid_add_bidir(regions, HR_SNOWFIELD_EDGE, HR_SNOWFIELD_ARENA, 80.0, 0.9, 0.004);

    hybrid_add_bidir(regions, HR_MANSION_TNT_ROOM, HR_MANSION_INTERIOR, 18.0, 1.6, 0.006);
    hybrid_add_bidir(regions, HR_MANSION_INTERIOR, HR_DARK_FOREST, 90.0, 1.3, 0.012);
    hybrid_add_bidir(regions, HR_DARK_FOREST, HR_CAVE_NETWORK, 1260.0, 1.7, 0.018);
    hybrid_add_bidir(regions, HR_DARK_FOREST, HR_PLAINS, 2200.0, 1.9, 0.020);
    hybrid_add_bidir(regions, HR_CAVE_NETWORK, HR_STRONGHOLD_APPROACH, 1600.0, 2.1, 0.030);
    hybrid_add_bidir(regions, HR_PLAINS, HR_STRONGHOLD_APPROACH, 2800.0, 2.2, 0.024);
    hybrid_add_bidir(regions, HR_STRONGHOLD_APPROACH, HR_STRONGHOLD_CORRIDOR, 120.0, 1.4, 0.010);
    hybrid_add_bidir(regions, HR_STRONGHOLD_CORRIDOR, HR_STRONGHOLD_STAGING_ARENA, 32.0, 1.0, 0.004);
}

static void build_outpost_targets_arena(LocalGrid *g, bool pumpkin_removed)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_GRASS_BLOCK);
    grid_set(g, 1, 1, 2, VB_HAY_BLOCK);
    grid_set(g, 1, 1, 4, VB_HAY_BLOCK);
    if (!pumpkin_removed) {
        grid_set(g, 1, 2, 2, VB_CARVED_PUMPKIN);
        grid_set(g, 1, 2, 4, VB_CARVED_PUMPKIN);
    }
    grid_add_entity(g, VE_ENDERMAN, 1.5, 1.0, 3.5, 40);
}

static void build_hybrid_snowfield(LocalGrid *g, bool spawned, int *base_x, int *base_y, int *base_z)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_DIRT);
    grid_box(g, 0, 1, 0, g->sx - 1, 1, g->sz - 1, VB_SNOW_BLOCK);
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            if ((x * 7 + z * 3) % 5 != 0) {
                grid_set(g, x, 2, z, VB_SNOW_LAYER);
            }
        }
    }

    int sites[][2] = {{4, 4}, {11, 5}, {7, 10}, {13, 12}, {3, 13}, {9, 3}};
    for (int i = 0; i < ARRAY_LEN(sites); ++i) {
        int x = sites[i][0];
        int z = sites[i][1];
        grid_set(g, x, 2, z, VB_SNOW_BLOCK);
        grid_set(g, x, 3, z, VB_SNOW_BLOCK);
        grid_set(g, x, 4, z, VB_AIR);
    }

    *base_x = sites[1][0];
    *base_y = 2;
    *base_z = sites[1][1];
    if (spawned) {
        grid_set(g, *base_x, 2, *base_z, VB_AIR);
        grid_set(g, *base_x, 3, *base_z, VB_AIR);
        grid_set(g, *base_x, 4, *base_z, VB_AIR);
        grid_add_entity(g, VE_SNOW_GOLEM, (double)*base_x + 0.5, 2.0, (double)*base_z + 0.5, 4);
    }
}

static void build_mansion_tnt_room(LocalGrid *g, int remaining_tnt)
{
    snprintf(g->source, sizeof(g->source), "%s", "woodland_mansion_tnt_room_fallback");
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_DARK_OAK_PLANKS);
    grid_box(g, 0, 7, 0, g->sx - 1, 7, g->sz - 1, VB_DARK_OAK_PLANKS);
    grid_box(g, 0, 1, 0, g->sx - 1, 6, g->sz - 1, VB_AIR);
    grid_box(g, 0, 1, 0, 0, 6, g->sz - 1, VB_DARK_OAK_PLANKS);
    grid_box(g, g->sx - 1, 1, 0, g->sx - 1, 6, g->sz - 1, VB_DARK_OAK_PLANKS);
    grid_box(g, 0, 1, 0, g->sx - 1, 6, 0, VB_DARK_OAK_PLANKS);
    grid_box(g, 0, 1, g->sz - 1, g->sx - 1, 6, g->sz - 1, VB_DARK_OAK_PLANKS);
    grid_box(g, 1, 1, 1, 1, 5, 1, VB_DARK_OAK_LOG);
    grid_box(g, g->sx - 2, 1, 1, g->sx - 2, 5, 1, VB_DARK_OAK_LOG);
    grid_box(g, 1, 1, g->sz - 2, 1, 5, g->sz - 2, VB_DARK_OAK_LOG);
    grid_box(g, g->sx - 2, 1, g->sz - 2, g->sx - 2, 5, g->sz - 2, VB_DARK_OAK_LOG);
    grid_box(g, 1, 1, 3, 1, 3, 11, VB_BOOKSHELF);
    grid_box(g, g->sx - 2, 1, 3, g->sx - 2, 3, 11, VB_BOOKSHELF);
    grid_set(g, 3, 1, 7, VB_DARK_OAK_PLANKS);
    grid_set(g, 3, 2, 7, VB_COBWEB);
    grid_set(g, 3, 3, 7, VB_COBWEB);
    grid_set(g, 3, 2, 3, VB_TORCH);
    grid_set(g, 3, 2, 11, VB_TORCH);
    if (remaining_tnt >= 1) {
        grid_set(g, 2, 1, 7, VB_TNT);
    }
    if (remaining_tnt >= 2) {
        grid_set(g, 4, 1, 7, VB_TNT);
    }
}

static void grid_set_dark_oak_stairs(LocalGrid *g, int x, int y, int z, const char *facing)
{
    char state[128];
    snprintf(state, sizeof(state),
             "minecraft:dark_oak_stairs[facing=%s,half=bottom,shape=straight,waterlogged=false]",
             facing);
    grid_set_state(g, x, y, z, VB_DARK_OAK_STAIRS, state);
}

static void grid_set_glass_pane(LocalGrid *g, int x, int y, int z, bool north_south)
{
    grid_set_state(g, x, y, z, VB_GLASS_PANE,
                   north_south
                       ? "minecraft:glass_pane[east=false,north=true,south=true,waterlogged=false,west=false]"
                       : "minecraft:glass_pane[east=true,north=false,south=false,waterlogged=false,west=true]");
}

static void build_dark_forest_terrain(LocalGrid *g, uint64_t seed, int base_y)
{
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            double broad = scene_value_noise(seed ^ UINT64_C(0x4d4a41), x, z, 36);
            double tight = scene_value_noise(seed ^ UINT64_C(0x1905b33f), x, z, 13);
            int h = base_y + (int)floor(((broad - 0.5) * 0.75 + (tight - 0.5) * 0.25) * 8.0);
            if (h < 2) h = 2;
            if (h > g->sy - 12) h = g->sy - 12;
            for (int y = 0; y < h; ++y) {
                grid_set(g, x, y, z, VB_DIRT);
            }
            grid_set(g, x, h, z, VB_GRASS_BLOCK);
        }
    }
}

static bool mansion_cell_present(int floor, int gx, int gz)
{
    static const char *floor0[] = {
        "00011111000",
        "00111111100",
        "01111111110",
        "11111111110",
        "11111111111",
        "11111111110",
        "01111111100",
        "00111111000",
        "00011100000"
    };
    static const char *floor2[] = {
        "00000000000",
        "00001110000",
        "00011111000",
        "00111111000",
        "00111110000",
        "00011100000",
        "00000000000",
        "00000000000",
        "00000000000"
    };
    if (gx < 0 || gx >= 11 || gz < 0 || gz >= 9) {
        return false;
    }
    if (floor >= 2) {
        return floor2[gz][gx] == '1';
    }
    return floor0[gz][gx] == '1';
}

static void grade_mansion_footprint(LocalGrid *g, int x0, int z0, int cell, int base_y)
{
    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(0, gx, gz)) {
                continue;
            }
            int cx = x0 + gx * cell + cell / 2;
            int cz = z0 + gz * cell + cell / 2;
            for (int z = cz - cell / 2 - 3; z <= cz + cell / 2 + 3; ++z) {
                for (int x = cx - cell / 2 - 3; x <= cx + cell / 2 + 3; ++x) {
                    if (!grid_in_bounds(g, x, 0, z)) {
                        continue;
                    }
                    int dx = abs(x - cx);
                    int dz = abs(z - cz);
                    int d = dx > dz ? dx : dz;
                    int old_h = grid_surface_y_at(g, x, z);
                    int h = base_y;
                    if (d > cell / 2) {
                        double t = (double)(d - cell / 2) / 4.0;
                        if (t > 1.0) t = 1.0;
                        h = (int)floor((double)base_y * (1.0 - t) + (double)old_h * t + 0.5);
                    }
                    grid_set_terrain_height(g, x, z, h, VB_GRASS_BLOCK, VB_DIRT);
                }
            }
        }
    }
}

static void mansion_cell_bounds(int x0, int z0, int cell, int gx, int gz,
                                int *ax, int *az, int *bx, int *bz)
{
    *ax = x0 + gx * cell;
    *az = z0 + gz * cell;
    *bx = *ax + cell - 1;
    *bz = *az + cell - 1;
}

static void build_mansion_cell_floor(LocalGrid *g, int ax, int az, int bx, int bz,
                                     int y, bool corridor)
{
    grid_box(g, ax, y, az, bx, y, bz, corridor ? VB_BIRCH_PLANKS : VB_DARK_OAK_PLANKS);
    if (corridor) {
        int mx = (ax + bx) / 2;
        int mz = (az + bz) / 2;
        grid_box(g, mx - 1, y + 1, az + 1, mx + 1, y + 1, bz - 1, VB_RED_CARPET);
        grid_box(g, ax + 1, y + 1, mz - 1, bx - 1, y + 1, mz + 1, VB_WHITE_CARPET);
    }
}

static void build_mansion_boundary_wall(LocalGrid *g, int ax, int az, int bx, int bz,
                                        int y, char side)
{
    bool ns = side == 'n' || side == 's';
    int len0 = ns ? ax : az;
    int len1 = ns ? bx : bz;
    int fixed = side == 'n' ? az : side == 's' ? bz : side == 'w' ? ax : bx;
    for (int p = len0; p <= len1; ++p) {
        for (int yy = y + 1; yy <= y + 7; ++yy) {
            int x = ns ? p : fixed;
            int z = ns ? fixed : p;
            VBlock block = (p == len0 || p == len1 || yy == y + 1 || yy == y + 7) ? VB_DARK_OAK_LOG : VB_DARK_OAK_PLANKS;
            grid_set(g, x, yy, z, block);
        }
    }
    int mid = (len0 + len1) / 2;
    for (int p = mid - 1; p <= mid + 1; ++p) {
        for (int yy = y + 3; yy <= y + 4; ++yy) {
            int x = ns ? p : fixed;
            int z = ns ? fixed : p;
            grid_set_glass_pane(g, x, yy, z, !ns);
        }
    }
}

static bool mansion_cell_corridor(int gx, int gz)
{
    return gx == 5 || gz == 4 || (gz == 2 && gx >= 3 && gx <= 7);
}

static void build_mansion_internal_wall(LocalGrid *g, int ax, int az, int bx, int bz,
                                        int y, char side, bool doorway)
{
    bool ns = side == 'n' || side == 's';
    int len0 = ns ? ax : az;
    int len1 = ns ? bx : bz;
    int fixed = side == 'n' ? az : side == 's' ? bz : side == 'w' ? ax : bx;
    int mid = (len0 + len1) / 2;
    for (int p = len0; p <= len1; ++p) {
        for (int yy = y + 1; yy <= y + 6; ++yy) {
            if (doorway && p >= mid - 1 && p <= mid + 1 && yy <= y + 3) {
                int x = ns ? p : fixed;
                int z = ns ? fixed : p;
                grid_set(g, x, yy, z, VB_AIR);
                continue;
            }
            int x = ns ? p : fixed;
            int z = ns ? fixed : p;
            VBlock block = (p == len0 || p == len1 || yy == y + 6) ? VB_DARK_OAK_LOG : VB_DARK_OAK_PLANKS;
            grid_set(g, x, yy, z, block);
        }
    }
}

static void build_mansion_internal_walls(LocalGrid *g, int x0, int z0, int cell, int y, int floor)
{
    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(floor, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            bool corridor = mansion_cell_corridor(gx, gz);
            if (mansion_cell_present(floor, gx + 1, gz)) {
                bool other = mansion_cell_corridor(gx + 1, gz);
                if (!(corridor && other)) {
                    build_mansion_internal_wall(g, ax, az, bx, bz, y, 'e', corridor != other);
                }
            }
            if (mansion_cell_present(floor, gx, gz + 1)) {
                bool other = mansion_cell_corridor(gx, gz + 1);
                if (!(corridor && other)) {
                    build_mansion_internal_wall(g, ax, az, bx, bz, y, 's', corridor != other);
                }
            }
        }
    }
}

static void build_mansion_floor_shell(LocalGrid *g, int x0, int z0, int cell, int y, int floor)
{
    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(floor, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            bool corridor = mansion_cell_corridor(gx, gz);
            build_mansion_cell_floor(g, ax, az, bx, bz, y, corridor);
            if (!mansion_cell_present(floor, gx, gz - 1)) {
                build_mansion_boundary_wall(g, ax, az, bx, bz, y, 'n');
            }
            if (!mansion_cell_present(floor, gx, gz + 1)) {
                build_mansion_boundary_wall(g, ax, az, bx, bz, y, 's');
            }
            if (!mansion_cell_present(floor, gx - 1, gz)) {
                build_mansion_boundary_wall(g, ax, az, bx, bz, y, 'w');
            }
            if (!mansion_cell_present(floor, gx + 1, gz)) {
                build_mansion_boundary_wall(g, ax, az, bx, bz, y, 'e');
            }
        }
    }
}

static void build_mansion_roof(LocalGrid *g, int x0, int z0, int cell, int y, int floor)
{
    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(floor, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            grid_box(g, ax, y, az, bx, y, bz, VB_DARK_OAK_PLANKS);
            grid_box(g, ax + 1, y + 1, az + 1, bx - 1, y + 1, bz - 1, VB_DARK_OAK_SLAB);
            if (!mansion_cell_present(floor, gx, gz - 1)) {
                for (int x = ax; x <= bx; ++x) grid_set_dark_oak_stairs(g, x, y, az - 1, "north");
            }
            if (!mansion_cell_present(floor, gx, gz + 1)) {
                for (int x = ax; x <= bx; ++x) grid_set_dark_oak_stairs(g, x, y, bz + 1, "south");
            }
            if (!mansion_cell_present(floor, gx - 1, gz)) {
                for (int z = az; z <= bz; ++z) grid_set_dark_oak_stairs(g, ax - 1, y, z, "west");
            }
            if (!mansion_cell_present(floor, gx + 1, gz)) {
                for (int z = az; z <= bz; ++z) grid_set_dark_oak_stairs(g, bx + 1, y, z, "east");
            }
        }
    }
}

static void build_mansion_upper_support(LocalGrid *g, int x0, int z0, int cell, int lower_y, int upper_y)
{
    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(2, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            grid_box(g, ax, upper_y - 1, az, bx, upper_y - 1, bz, VB_DARK_OAK_PLANKS);
            for (int y = lower_y; y < upper_y; ++y) {
                if (!mansion_cell_present(2, gx, gz - 1)) {
                    grid_box(g, ax, y, az, bx, y, az, VB_DARK_OAK_PLANKS);
                }
                if (!mansion_cell_present(2, gx, gz + 1)) {
                    grid_box(g, ax, y, bz, bx, y, bz, VB_DARK_OAK_PLANKS);
                }
                if (!mansion_cell_present(2, gx - 1, gz)) {
                    grid_box(g, ax, y, az, ax, y, bz, VB_DARK_OAK_PLANKS);
                }
                if (!mansion_cell_present(2, gx + 1, gz)) {
                    grid_box(g, bx, y, az, bx, y, bz, VB_DARK_OAK_PLANKS);
                }
            }
        }
    }
}

static void build_mansion_stairwell(LocalGrid *g, int x0, int z0, int cell, int base_y)
{
    int sx = x0 + 5 * cell + 2;
    int sz = z0 + 4 * cell + 1;
    for (int y = base_y + 1; y <= base_y + 18; ++y) {
        grid_box(g, sx - 1, y, sz - 1, sx + 4, y, sz + 8, VB_AIR);
    }
    for (int i = 0; i < 8; ++i) {
        grid_set_dark_oak_stairs(g, sx + 1, base_y + 1 + i, sz + i, "south");
        grid_set(g, sx + 2, base_y + 1 + i, sz + i, VB_DARK_OAK_PLANKS);
    }
    for (int i = 0; i < 8; ++i) {
        grid_set_dark_oak_stairs(g, sx + 3, base_y + 9 + i, sz + 7 - i, "north");
        grid_set(g, sx + 2, base_y + 9 + i, sz + 7 - i, VB_DARK_OAK_PLANKS);
    }
    grid_box(g, sx - 1, base_y + 1, sz - 1, sx - 1, base_y + 17, sz + 8, VB_DARK_OAK_FENCE);
    grid_box(g, sx + 4, base_y + 1, sz - 1, sx + 4, base_y + 17, sz + 8, VB_DARK_OAK_FENCE);
}

static void build_mansion_entrance(LocalGrid *g, int x0, int z0, int cell, int floor_y)
{
    int gx = 5;
    int gz = 8;
    int ax, az, bx, bz;
    mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
    int cx = (ax + bx) / 2;
    for (int x = cx - 2; x <= cx + 2; ++x) {
        for (int y = floor_y + 1; y <= floor_y + 4; ++y) {
            grid_set(g, x, y, bz, VB_AIR);
            grid_set(g, x, y, bz + 1, VB_AIR);
        }
    }
    grid_box(g, cx - 4, floor_y + 1, bz + 1, cx + 4, floor_y + 1, bz + 6, VB_BIRCH_PLANKS);
    grid_box(g, cx - 4, floor_y + 2, bz + 2, cx - 4, floor_y + 4, bz + 6, VB_DARK_OAK_FENCE);
    grid_box(g, cx + 4, floor_y + 2, bz + 2, cx + 4, floor_y + 4, bz + 6, VB_DARK_OAK_FENCE);
    for (int z = bz + 1; z <= bz + 6; ++z) {
        grid_set_dark_oak_stairs(g, cx - 3, floor_y + 1, z, "south");
        grid_set_dark_oak_stairs(g, cx + 3, floor_y + 1, z, "south");
    }
    grid_box(g, cx - 5, floor_y, bz + 6, cx + 5, floor_y, bz + 9, VB_COBBLESTONE);
}

static void decorate_dark_forest_edges(LocalGrid *g, uint64_t seed, int mansion_x0, int mansion_z0, int mansion_x1, int mansion_z1)
{
    for (int z = 2; z < g->sz - 2; ++z) {
        for (int x = 2; x < g->sx - 2; ++x) {
            if (x >= mansion_x0 - 10 && x <= mansion_x1 + 10 && z >= mansion_z0 - 10 && z <= mansion_z1 + 14) {
                continue;
            }
            int y = grid_surface_y_at(g, x, z);
            if (grid_get(g, x, y, z) != VB_GRASS_BLOCK || grid_get(g, x, y + 1, z) != VB_AIR) {
                continue;
            }
            uint32_t h = scene_hash(seed ^ UINT64_C(0xddf0ae57), x, z);
            if ((h % 29U) == 0U && x + 2 < g->sx && z + 2 < g->sz) {
                add_dark_oak_tree(g, x, z, y, h);
            } else if ((h % 6U) == 0U) {
                grid_set(g, x, y + 1, z, VB_SHORT_GRASS);
            }
        }
    }
}

static void build_woodland_mansion_replay_scene(LocalGrid *g, uint64_t seed)
{
    int terrain_base = 8;
    int floor_y = 12;
    int cell = 8;
    int x0 = 22;
    int z0 = 18;
    int x1 = x0 + 11 * cell - 1;
    int z1 = z0 + 9 * cell - 1;

    build_dark_forest_terrain(g, seed ^ UINT64_C(0x6d41535), terrain_base);
    grade_mansion_footprint(g, x0, z0, cell, terrain_base);
    for (int z = z0 - 2; z <= z1 + 8; ++z) {
        for (int x = x0 - 2; x <= x1 + 2; ++x) {
            for (int y = terrain_base + 1; y < g->sy; ++y) {
                grid_set(g, x, y, z, VB_AIR);
            }
        }
    }

    for (int gz = 0; gz < 9; ++gz) {
        for (int gx = 0; gx < 11; ++gx) {
            if (!mansion_cell_present(0, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            grid_box(g, ax, terrain_base + 1, az, bx, floor_y - 1, bz, VB_COBBLESTONE);
        }
    }

    int second_y = floor_y + 8;
    int second_roof_y = floor_y + 16;
    int third_y = floor_y + 19;
    build_mansion_floor_shell(g, x0, z0, cell, floor_y, 0);
    build_mansion_floor_shell(g, x0, z0, cell, second_y, 1);
    build_mansion_roof(g, x0, z0, cell, second_roof_y, 1);
    build_mansion_upper_support(g, x0, z0, cell, second_roof_y + 1, third_y);
    build_mansion_floor_shell(g, x0, z0, cell, third_y, 2);
    build_mansion_roof(g, x0, z0, cell, third_y + 8, 2);

    for (int gz = 2; gz <= 6; ++gz) {
        for (int gx = 3; gx <= 7; ++gx) {
            if (!mansion_cell_present(0, gx, gz)) {
                continue;
            }
            int ax, az, bx, bz;
            mansion_cell_bounds(x0, z0, cell, gx, gz, &ax, &az, &bx, &bz);
            if (gx == 5 || gz == 4) {
                (void)paste_structure_file(g, "../Resources/woodland_mansion/corridor_floor.nbt",
                                           "corridor_floor", g->biome, ax, floor_y + 1, az);
                (void)paste_structure_file(g, "../Resources/woodland_mansion/corridor_floor.nbt",
                                           "corridor_floor_second", g->biome, ax, second_y + 1, az);
            }
        }
    }

    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x1_a1.nbt",
                               "mansion_room_a1", g->biome, x0 + 2 * cell + 1, floor_y + 1, z0 + 3 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x1_a2.nbt",
                               "mansion_room_a2", g->biome, x0 + 8 * cell + 1, floor_y + 1, z0 + 3 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x1_a3.nbt",
                               "mansion_room_a3", g->biome, x0 + 2 * cell + 1, floor_y + 1, z0 + 6 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x2_a4.nbt",
                               "mansion_room_1x2_a4", g->biome, x0 + 7 * cell + 1, floor_y + 1, z0 + 5 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x1_b2.nbt",
                               "mansion_room_b2", g->biome, x0 + 2 * cell + 1, second_y + 1, z0 + 3 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x2_b3.nbt",
                               "mansion_room_1x2_b3", g->biome, x0 + 7 * cell + 1, second_y + 1, z0 + 3 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/2x2_b1.nbt",
                               "mansion_room_2x2", g->biome, x0 + 3 * cell + 1, second_y + 1, z0 + 2 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x2_s1.nbt",
                               "mansion_secret_neighbor", g->biome, x0 + 7 * cell + 1, second_y + 1, z0 + 5 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x1_as1.nbt",
                               "mansion_third_room", g->biome, x0 + 5 * cell + 1, third_y + 1, z0 + 3 * cell + 1);
    (void)paste_structure_file(g, "../Resources/woodland_mansion/1x2_s2.nbt",
                               "actual_tnt_room", g->biome, x0 + 6 * cell + 1, floor_y + 1, z0 + 5 * cell + 1);

    build_mansion_internal_walls(g, x0, z0, cell, floor_y, 0);
    build_mansion_internal_walls(g, x0, z0, cell, second_y, 1);
    build_mansion_internal_walls(g, x0, z0, cell, third_y, 2);
    build_mansion_stairwell(g, x0, z0, cell, floor_y);
    build_mansion_entrance(g, x0, z0, cell, floor_y);
    decorate_dark_forest_edges(g, seed, x0, z0, x1, z1);
    snprintf(g->source, sizeof(g->source), "%s", "woodland_mansion_grid_shell_with_actual_1x2_s2_tnt_room");
}

static void build_stronghold_staging_grid(LocalGrid *g)
{
    snprintf(g->source, sizeof(g->source), "%s", "stronghold_portal_room_staging_fallback");
    grid_patterned_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1);
    grid_patterned_box(g, 0, 5, 0, g->sx - 1, 5, g->sz - 1);
    grid_box(g, 0, 1, 0, g->sx - 1, 4, g->sz - 1, VB_AIR);
    grid_patterned_box(g, 0, 1, 0, 0, 4, g->sz - 1);
    grid_patterned_box(g, g->sx - 1, 1, 0, g->sx - 1, 4, g->sz - 1);
    grid_patterned_box(g, 0, 1, 0, g->sx - 1, 4, 0);
    grid_patterned_box(g, 0, 1, g->sz - 1, g->sx - 1, 4, g->sz - 1);

    grid_box(g, 8, 1, 8, 12, 1, 12, VB_STONE_BRICKS);
    grid_box(g, 9, 1, 9, 11, 1, 11, VB_LAVA);
    grid_set(g, 8, 2, 8, VB_END_PORTAL_FRAME);
    grid_set(g, 9, 2, 8, VB_END_PORTAL_FRAME);
    grid_set(g, 10, 2, 8, VB_END_PORTAL_FRAME);
    grid_set(g, 11, 2, 8, VB_END_PORTAL_FRAME);
    grid_set(g, 12, 2, 8, VB_END_PORTAL_FRAME);
    grid_set(g, 8, 2, 12, VB_END_PORTAL_FRAME);
    grid_set(g, 9, 2, 12, VB_END_PORTAL_FRAME);
    grid_set(g, 10, 2, 12, VB_END_PORTAL_FRAME);
    grid_set(g, 11, 2, 12, VB_END_PORTAL_FRAME);
    grid_set(g, 12, 2, 12, VB_END_PORTAL_FRAME);
    grid_set(g, 8, 2, 9, VB_END_PORTAL_FRAME);
    grid_set(g, 8, 2, 10, VB_END_PORTAL_FRAME);
    grid_set(g, 8, 2, 11, VB_END_PORTAL_FRAME);
    grid_set(g, 12, 2, 9, VB_END_PORTAL_FRAME);
    grid_set(g, 12, 2, 10, VB_END_PORTAL_FRAME);
    grid_set(g, 12, 2, 11, VB_END_PORTAL_FRAME);
    grid_box(g, 9, 2, 9, 11, 2, 11, VB_END_PORTAL);

    grid_patterned_box(g, 1, 1, 9, 7, 1, 11);
    grid_box(g, 1, 2, 9, 7, 4, 11, VB_AIR);
    grid_patterned_box(g, 13, 1, 9, 19, 1, 11);
    grid_box(g, 13, 2, 9, 19, 4, 11, VB_AIR);
    grid_patterned_box(g, 16, 1, 8, 19, 4, 12);
    grid_box(g, 16, 2, 9, 19, 4, 11, VB_AIR);
    grid_set(g, 5, 2, 8, VB_IRON_BARS);
    grid_set(g, 5, 3, 8, VB_IRON_BARS);
    grid_set(g, 5, 2, 12, VB_IRON_BARS);
    grid_set(g, 5, 3, 12, VB_IRON_BARS);
}

static void build_stronghold_route_grid(LocalGrid *g, int open_segments, int tnt_on_pad)
{
    build_stronghold_staging_grid(g);
    grid_patterned_box(g, 16, 1, 8, 19, 4, 12);
    for (int seg = 0; seg < open_segments && seg < 3; ++seg) {
        int x0 = 16 + seg;
        grid_box(g, x0, 1, 9, x0, 4, 11, VB_AIR);
    }
    int placed = 0;
    for (int z = 8; z <= 12 && placed < tnt_on_pad; ++z) {
        for (int x = 8; x <= 12 && placed < tnt_on_pad; ++x) {
            grid_set(g, x, 2, z, VB_TNT);
            placed++;
        }
    }
}

static void export_first_pumpkin_pickup_if_needed(Sim *sim, HybridTntStats *stats, int source_node)
{
    if (stats->exported_first_pumpkin_pickup) {
        return;
    }
    OutpostReplayBiome replay_biome = choose_outpost_replay_biome(sim->cfg.seed, source_node);
    LocalGrid g = grid_create(160, 70, 160,
                              "MCMacro Chain First Carved Pumpkin Pickup",
                              outpost_replay_biome_id(replay_biome));
    uint64_t terrain_seed = sim->cfg.seed ^ UINT64_C(0xa11ce001);
    build_seeded_outpost_terrain(&g, terrain_seed, replay_biome);

    int tower_y = grid_surface_y_at(&g, 80, 80);
    grade_outpost_footprint(&g, replay_biome, 80, 80, 20, 20, 9, tower_y);
    (void)paste_structure_file(&g, "../Resources/pillager_outpost/base_plate.nbt",
                               "base_plate", g.biome, 64, tower_y, 64);
    bool loaded_tower = paste_structure_file(&g, "../Resources/pillager_outpost/watchtower.nbt",
                                             "watchtower", g.biome, 68, tower_y + 1, 68);

    int target_y = grid_surface_y_at(&g, 58, 104);
    grade_outpost_footprint(&g, replay_biome, 58, 104, 11, 9, 6, target_y);
    (void)paste_structure_file(&g, "../Resources/pillager_outpost/feature_plate.nbt",
                               "feature_plate_targets", g.biome, 47, target_y + 1, 94);
    (void)paste_structure_file(&g, "../Resources/pillager_outpost/feature_targets.nbt",
                               "feature_targets", g.biome, 52, target_y + 2, 97);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_tent1.nbt",
                              "feature_tent1", 35, 111, 45, 119, 9, 8, 5, 1);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_tent2.nbt",
                              "feature_tent2", 41, 50, 50, 58, 9, 8, 5, 1);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_cage1.nbt",
                              "feature_cage1", 101, 94, 108, 101, 8, 8, 5, 1);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_cage2.nbt",
                              "feature_cage2", 107, 57, 114, 64, 8, 8, 5, 1);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_cage_with_allays.nbt",
                              "feature_cage_allays", 28, 76, 36, 84, 8, 8, 5, 1);
    (void)paste_outpost_piece(&g, replay_biome,
                              "../Resources/pillager_outpost/feature_logs.nbt",
                              "feature_logs", 91, 43, 98, 49, 8, 7, 5, 1);
    if (!loaded_tower) {
        build_outpost_scarecrow(&g, false);
    }

    int px = 60, py = 18, pz = 105;
    if (!grid_remove_scarecrow_pumpkin_near(&g, 60, 105, &px, &py, &pz)) {
        (void)grid_remove_first_block(&g, VB_CARVED_PUMPKIN, &px, &py, &pz);
    }
    decorate_outpost_terrain(&g, terrain_seed ^ UINT64_C(0x5eed), replay_biome);
    int ex = px + (px < g.sx / 2 ? -2 : 2);
    int ez = pz + 1;
    if (ex < 1) ex = px + 2;
    if (ex >= g.sx - 1) ex = px - 2;
    if (ez >= g.sz - 1) ez = pz - 1;
    int ey = grid_surface_y_at(&g, ex, ez) + 1;
    grid_add_enderman_carrying(&g, (double)ex + 0.5, (double)ey, (double)ez + 0.5, VB_CARVED_PUMPKIN);
    snprintf(g.source, sizeof(g.source), "pumpkin_source_node_%d_%s", source_node, outpost_replay_biome_id(replay_biome));
    export_grid_if_enabled(sim, &g, "chain_01_first_carved_pumpkin_picked_up.schem");
    grid_free(&g);
    stats->exported_first_pumpkin_pickup = true;
}

static void export_first_tnt_pickup_if_needed(Sim *sim, HybridTntStats *stats, int source_node)
{
    if (stats->exported_first_tnt_pickup) {
        return;
    }
    LocalGrid g = grid_create(144, 56, 120,
                              "MCMacro Chain First TNT Pickup",
                              "minecraft:dark_forest");
    build_woodland_mansion_replay_scene(&g, sim->cfg.seed ^ UINT64_C(0x7a117a11));
    if (grid_count_block(&g, VB_TNT) == 0) {
        build_mansion_tnt_room(&g, MANSION_TNT_PER_ROOM);
    }
    int tx = g.sx / 2, ty = 12, tz = g.sz / 2;
    (void)grid_remove_first_block(&g, VB_TNT, &tx, &ty, &tz);
    int ex = tx + 2;
    int ez = tz + 1;
    if (ex >= g.sx - 2) ex = tx - 2;
    int ey = ty;
    if (ey < 1) ey = grid_surface_y_at(&g, ex, ez) + 1;
    grid_add_enderman_carrying(&g, (double)ex + 0.5, (double)ey, (double)ez + 0.5, VB_TNT);
    snprintf(g.source, sizeof(g.source), "tnt_source_node_%d", source_node);
    export_grid_if_enabled(sim, &g, "chain_02_first_tnt_picked_up.schem");
    grid_free(&g);
    stats->exported_first_tnt_pickup = true;
}

static double agent_macro_path_distance(const MacroBiomeGraph *macro, const HybridAgent *agent)
{
    double dist = 0.0;
    int prev = -1;
    for (int i = 0; i < agent->path_len; ++i) {
        int code = agent->path[i];
        if (code < MACRO_PATH_OFFSET || code >= MACRO_PATH_OFFSET + MACRO_BIOME_COUNT) {
            continue;
        }
        int node = code - MACRO_PATH_OFFSET;
        if (prev >= 0) {
            dist += macro_node_distance(macro, prev, node);
        }
        prev = node;
    }
    return dist;
}

static void macro_node_label(const MacroBiomeGraph *macro, int node, char *buf, size_t len)
{
    if (node >= 0 && node < MACRO_BIOME_COUNT) {
        snprintf(buf, len, "%s_%d", macro_biome_name(macro->nodes[node].type), node);
    } else {
        snprintf(buf, len, "unknown");
    }
}

static bool macro_node_world_position(const MacroBiomeGraph *macro, int node, int *x, int *y, int *z)
{
    if (!macro) {
        return false;
    }
    if (node == macro->stronghold_node && macro->manifest_loaded) {
        if (x) *x = macro->portal_x;
        if (y) *y = macro->portal_y;
        if (z) *z = macro->portal_z;
        return true;
    }
    if (node >= 0 && node < MACRO_BIOME_COUNT) {
        if (x) *x = macro->nodes[node].x;
        if (y) *y = 64;
        if (z) *z = macro->nodes[node].z;
        return true;
    }
    return false;
}

static void ledger_add_major_event_coords(Sim *sim, const char *name,
                                          const char *label, long double years,
                                          int x, int y, int z, int node,
                                          const char *note)
{
    if (!sim || !name || !label) {
        return;
    }
    if (sim->major_event_count < MAJOR_EVENT_CAP) {
        MajorEventRecord *rec = &sim->major_events[sim->major_event_count++];
        snprintf(rec->name, sizeof(rec->name), "%s", name);
        snprintf(rec->label, sizeof(rec->label), "%s", label);
        rec->years = years;
        rec->x = x;
        rec->y = y;
        rec->z = z;
        rec->node = node;
        snprintf(rec->note, sizeof(rec->note), "%s", note ? note : "");
    }

    ReplayLedger *ledger = &sim->ledger;
    ledger_append_raw(ledger, "{\"kind\":\"major_event\",\"event\":");
    ledger_append_json_string(ledger, name);
    ledger_append_raw(ledger, ",\"label\":");
    ledger_append_json_string(ledger, label);
    ledger_appendf(ledger,
                   ",\"time_years\":%.6Lf,\"x\":%d,\"y\":%d,\"z\":%d,\"node\":%d,\"note\":",
                   years, x, y, z, node);
    ledger_append_json_string(ledger, note ? note : "");
    ledger_append_raw(ledger, "}\n");
}

static void ledger_add_major_event(Sim *sim, const MacroBiomeGraph *macro,
                                   const char *name, const char *label,
                                   long double years, int node,
                                   const char *note)
{
    int x = 0;
    int y = 64;
    int z = 0;
    if (!macro_node_world_position(macro, node, &x, &y, &z)) {
        node = -1;
    }
    ledger_add_major_event_coords(sim, name, label, years, x, y, z, node, note);
}

static void end_crystal_approx_coords(int crystal_index, int *x, int *y, int *z)
{
    static const int tower_x[CRYSTAL_COUNT] = {42, 32, 13, -13, -32, -42, -32, -13, 13, 32};
    static const int tower_z[CRYSTAL_COUNT] = {0, 27, 40, 40, 27, 0, -27, -40, -40, -27};
    static const int tower_y[CRYSTAL_COUNT] = {82, 89, 96, 103, 110, 82, 89, 96, 103, 110};
    int i = crystal_index;
    if (i < 0) i = 0;
    if (i >= CRYSTAL_COUNT) i = CRYSTAL_COUNT - 1;
    if (x) *x = tower_x[i];
    if (y) *y = tower_y[i];
    if (z) *z = tower_z[i];
}

static bool major_event_exists(const Sim *sim, const char *name)
{
    if (!sim || !name) {
        return false;
    }
    for (uint32_t i = 0; i < sim->major_event_count; ++i) {
        if (!strcmp(sim->major_events[i].name, name)) {
            return true;
        }
    }
    return false;
}

static void print_major_event_table(const Sim *sim)
{
    if (!sim || sim->major_event_count == 0) {
        return;
    }
    printf("major event timeline:\n");
    for (uint32_t i = 0; i < sim->major_event_count; ++i) {
        const MajorEventRecord *rec = &sim->major_events[i];
        printf("  %-34s %.6Lf years at {%d, %d, %d}",
               rec->label, rec->years, rec->x, rec->y, rec->z);
        if (rec->note[0]) {
            printf(" - %s", rec->note);
        }
        printf("\n");
    }
}

static bool ledger_should_capture_ordinal(uint64_t ordinal)
{
    return ordinal <= 8 || ledger_is_power_of_two(ordinal) || (ordinal % 100000ULL) == 0ULL;
}

static uint64_t ledger_next_resource_id(Sim *sim, ReplayResourceKind kind)
{
    if (kind == REPLAY_RESOURCE_PUMPKIN) {
        return ++sim->next_pumpkin_replay_resource_id;
    }
    return ++sim->next_tnt_replay_resource_id;
}

static const char *ledger_resource_kind_name(ReplayResourceKind kind)
{
    return kind == REPLAY_RESOURCE_PUMPKIN ? "carved_pumpkin" : "tnt";
}

static int ledger_count_tracked_resources_at_node(const Sim *sim, ReplayResourceKind kind, int node)
{
    int count = 0;
    for (uint32_t i = 0; i < sim->replay_resource_count; ++i) {
        const ReplayTrackedResource *r = &sim->replay_resources[i];
        if (r->active && r->kind == kind && r->node == node) {
            count++;
        }
    }
    return count;
}

static int ledger_pick_tracked_resource_at_node(Sim *sim, ReplayResourceKind kind, int node, int tracked_count)
{
    if (tracked_count <= 0) {
        return -1;
    }
    int chosen = rng_range(&sim->rng, 0, tracked_count - 1);
    for (uint32_t i = 0; i < sim->replay_resource_count; ++i) {
        ReplayTrackedResource *r = &sim->replay_resources[i];
        if (r->active && r->kind == kind && r->node == node) {
            if (chosen == 0) {
                return (int)i;
            }
            chosen--;
        }
    }
    return -1;
}

static uint64_t ledger_begin_resource_pickup(Sim *sim, ReplayResourceKind kind,
                                             int node, uint64_t loose_count,
                                             bool from_new_source, bool capture_pickup,
                                             bool *tracked_out)
{
    if (tracked_out) {
        *tracked_out = capture_pickup;
    }
    if (!from_new_source && loose_count > 0) {
        int tracked_count = ledger_count_tracked_resources_at_node(sim, kind, node);
        long double tracked_share = (long double)tracked_count / (long double)loose_count;
        if (tracked_count > 0 && rng_unit(&sim->rng) < tracked_share) {
            int idx = ledger_pick_tracked_resource_at_node(sim, kind, node, tracked_count);
            if (idx >= 0) {
                ReplayTrackedResource *r = &sim->replay_resources[idx];
                r->active = false;
                r->pickups++;
                if (tracked_out) {
                    *tracked_out = true;
                }
                return r->id;
            }
        }
    }
    return ledger_next_resource_id(sim, kind);
}

static void ledger_track_loose_resource(Sim *sim, ReplayResourceKind kind, uint64_t resource_id, int node)
{
    if (resource_id == 0) {
        return;
    }
    for (uint32_t i = 0; i < sim->replay_resource_count; ++i) {
        ReplayTrackedResource *r = &sim->replay_resources[i];
        if (!r->active) {
            r->kind = kind;
            r->id = resource_id;
            r->node = node;
            r->active = true;
            return;
        }
    }
    if (sim->replay_resource_count < REPLAY_TRACKED_RESOURCE_CAP) {
        ReplayTrackedResource *r = &sim->replay_resources[sim->replay_resource_count++];
        r->kind = kind;
        r->id = resource_id;
        r->node = node;
        r->pickups = 1;
        r->active = true;
        return;
    }

    uint32_t idx = (uint32_t)(resource_id % REPLAY_TRACKED_RESOURCE_CAP);
    sim->replay_resources[idx].kind = kind;
    sim->replay_resources[idx].id = resource_id;
    sim->replay_resources[idx].node = node;
    sim->replay_resources[idx].pickups = 1;
    sim->replay_resources[idx].active = true;
}

static int agent_first_macro_node(const HybridAgent *agent)
{
    for (int i = 0; i < agent->path_len; ++i) {
        int code = agent->path[i];
        if (code >= MACRO_PATH_OFFSET && code < MACRO_PATH_OFFSET + MACRO_BIOME_COUNT) {
            return code - MACRO_PATH_OFFSET;
        }
    }
    return -1;
}

static void ledger_add_resource_pickup(Sim *sim, const MacroBiomeGraph *macro,
                                       const char *resource, uint64_t resource_id,
                                       uint64_t carrier_id, uint64_t ordinal,
                                       int node, double years, const char *source,
                                       bool story_tracked)
{
    if (ordinal == 1 &&
        strcmp(resource, "carved_pumpkin") == 0 &&
        !major_event_exists(sim, "first_carved_pumpkin_picked_up")) {
        char note[NOTE_LEN];
        snprintf(note, sizeof(note), "resource_id=%" PRIu64 "; carrier=%" PRIu64 "; source=%s",
                 resource_id, carrier_id, source ? source : "unknown");
        ledger_add_major_event(sim, macro, "first_carved_pumpkin_picked_up",
                               "First carved pumpkin picked up",
                               (long double)years, node, note);
    } else if (ordinal == 1 &&
               strcmp(resource, "tnt") == 0 &&
               !major_event_exists(sim, "first_tnt_picked_up")) {
        char note[NOTE_LEN];
        snprintf(note, sizeof(note), "resource_id=%" PRIu64 "; carrier=%" PRIu64 "; source=%s",
                 resource_id, carrier_id, source ? source : "unknown");
        ledger_add_major_event(sim, macro, "first_tnt_picked_up",
                               "First TNT picked up",
                               (long double)years, node, note);
    }
    if (!ledger_should_capture_ordinal(ordinal) || sim->ledger_resource_events > 260) {
        return;
    }
    sim->ledger_resource_events++;
    char label[64];
    macro_node_label(macro, node, label, sizeof(label));
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"resource_event\",\"event\":\"pickup\",\"time_years\":%.6f"
                   ",\"resource\":\"%s\",\"resource_id\":%" PRIu64
                   ",\"carrier_id\":%" PRIu64 ",\"ordinal\":%" PRIu64
                   ",\"story_tracked\":%s,\"node\":%d,\"node_label\":",
                   years, resource, resource_id, carrier_id, ordinal,
                   story_tracked ? "true" : "false", node);
    ledger_append_json_string(ledger, label);
    ledger_append_raw(ledger, ",\"source\":");
    ledger_append_json_string(ledger, source);
    ledger_append_raw(ledger, "}\n");
}

static bool ledger_should_capture_failure(Sim *sim, uint64_t ordinal)
{
    if (sim->ledger_almost_events >= 120) {
        return false;
    }
    return ordinal <= 10 || ledger_is_power_of_two(ordinal) || (ordinal % 250000ULL) == 0ULL;
}

static void ledger_add_carrier_outcome(Sim *sim, const MacroBiomeGraph *macro,
                                       const HybridAgent *agent, const char *resource,
                                       const char *outcome, uint64_t ordinal,
                                       bool force, const char *note)
{
    bool failure = !force;
    if (failure && !ledger_should_capture_failure(sim, ordinal)) {
        return;
    }
    if (failure) {
        sim->ledger_almost_events++;
    }
    char from_label[64];
    char to_label[64];
    int from_node = agent_first_macro_node(agent);
    macro_node_label(macro, from_node, from_label, sizeof(from_label));
    macro_node_label(macro, agent->region, to_label, sizeof(to_label));
    double distance = agent_macro_path_distance(macro, agent);
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"resource_event\",\"event\":\"%s\",\"time_years\":%.6f"
                   ",\"resource\":\"%s\",\"resource_id\":%" PRIu64
                   ",\"carrier_id\":%" PRIu64
                   ",\"from_node\":%d,\"from_label\":",
                   outcome, agent->current_year, resource,
                   agent->resource_id ? agent->resource_id : agent->id,
                   agent->id, from_node);
    ledger_append_json_string(ledger, from_label);
    ledger_appendf(ledger, ",\"to_node\":%d,\"to_label\":", agent->region);
    ledger_append_json_string(ledger, to_label);
    ledger_append_raw(ledger, ",\"path_nodes\":[");
    bool wrote_path_node = false;
    for (int i = 0; i < agent->path_len; ++i) {
        int code = agent->path[i];
        if (code < MACRO_PATH_OFFSET || code >= MACRO_PATH_OFFSET + MACRO_BIOME_COUNT) {
            continue;
        }
        int node = code - MACRO_PATH_OFFSET;
        if (wrote_path_node) {
            ledger_append_raw(ledger, ",");
        }
        ledger_appendf(ledger, "%d", node);
        wrote_path_node = true;
    }
    if (!wrote_path_node && from_node >= 0) {
        ledger_appendf(ledger, "%d", from_node);
    }
    ledger_append_raw(ledger, "]");
    ledger_appendf(ledger,
                   ",\"moves\":%d,\"distance_blocks\":%.0f,\"elapsed_years\":%.6f"
                   ",\"failed_placements\":%d,\"ordinal\":%" PRIu64 ",\"note\":",
                   agent->moves, distance, agent->current_year - agent->birth_year,
                   agent->failed_placement_opportunities, ordinal);
    ledger_append_json_string(ledger, note);
    ledger_append_raw(ledger, "}\n");
}

static void ledger_add_counter_keyframe(Sim *sim, const char *stage, double years,
                                        const HybridTntStats *tnt,
                                        const HybridRouteStats *route,
                                        int crystals, int dragon_health)
{
    if (sim->ledger_counter_events > 300) {
        return;
    }
    sim->ledger_counter_events++;
    ReplayLedger *ledger = &sim->ledger;
    ledger_appendf(ledger,
                   "{\"kind\":\"counter_keyframe\",\"time_years\":%.6f,\"stage\":",
                   years);
    ledger_append_json_string(ledger, stage);
    ledger_appendf(ledger,
                   ",\"pumpkin_pickups\":%" PRIu64 ",\"pumpkin_useless_placements\":%" PRIu64
                   ",\"snowy_biome_golems\":%" PRIu64 ",\"stronghold_golems\":%" PRIu64
                   ",\"tnt_pickups\":%" PRIu64 ",\"tnt_useless_placements\":%" PRIu64
                   ",\"tnt_useful_placements\":%" PRIu64 ",\"loose_tnt_triggered\":%" PRIu64
                   ",\"route_segments_opened\":%" PRIu64 ",\"crystals_destroyed\":%d"
                   ",\"dragon_health\":%d}\n",
                   tnt ? tnt->pumpkin_pickups : 0,
                   tnt ? tnt->pumpkin_useless_placements : 0,
                   tnt ? tnt->snowy_biome_golems_created : 0,
                   tnt ? tnt->stronghold_golems_created : 0,
                   tnt ? tnt->tnt_pickups : 0,
                   tnt ? tnt->useless_placements : 0,
                   tnt ? tnt->tnt_staged : 0,
                   tnt ? tnt->loose_tnt_triggered : 0,
                   route ? route->route_segments_opened : 0,
                   crystals,
                   dragon_health);
}

static void export_first_snow_golem_if_needed(Sim *sim, HybridTntStats *stats,
                                              const MacroBiomeGraph *macro,
                                              const HybridAgent *agent,
                                              bool stronghold_region)
{
    if (stats->exported_first_snow_golem) {
        return;
    }
    LocalGrid g = grid_create(64, 28, 64,
                              stronghold_region
                                  ? "MCMacro Chain First Stronghold Snow Golem"
                                  : "MCMacro Chain First Regional Snow Golem",
                              stronghold_region ? "minecraft:snowy_plains" : "minecraft:snowy_taiga");
    build_seeded_terrain(&g, sim->cfg.seed ^ UINT64_C(0x5100f13d), true, 7, 6);
    int x = 32;
    int z = 32;
    int y = scene_terrain_height(sim->cfg.seed ^ UINT64_C(0x5100f13d), x, z, 7, 6);
    if (y < 2) y = 2;
    if (y + 4 >= g.sy) y = g.sy - 5;
    for (int zz = z - 14; zz <= z + 14; ++zz) {
        for (int xx = x - 14; xx <= x + 14; ++xx) {
            if (!grid_in_bounds(&g, xx, 0, zz)) {
                continue;
            }
            int dx = xx - x;
            int dz = zz - z;
            int d2 = dx * dx + dz * dz;
            if (d2 > 14 * 14) {
                continue;
            }
            int th = scene_terrain_height(sim->cfg.seed ^ UINT64_C(0x5100f13d), xx, zz, 7, 6);
            if (th < 2) th = 2;
            if (th + 3 >= g.sy) th = g.sy - 4;
            grid_set(&g, xx, th - 1, zz, VB_DIRT);
            grid_set(&g, xx, th, zz, VB_SNOW_BLOCK);
            if (d2 < 10 * 10 || (scene_hash(sim->cfg.seed ^ UINT64_C(0xd33f), xx, zz) % 3U) != 0U) {
                grid_set(&g, xx, th + 1, zz, VB_SNOW_BLOCK);
            }
        }
    }
    grid_set(&g, x, y - 1, z, VB_DIRT);
    for (int yy = y + 1; yy < g.sy; ++yy) {
        grid_set(&g, x, yy, z, VB_AIR);
    }
    grid_set(&g, x, y, z, VB_AIR);
    grid_set(&g, x, y + 1, z, VB_AIR);
    grid_set(&g, x, y + 2, z, VB_AIR);
    grid_add_entity(&g, VE_SNOW_GOLEM, (double)x + 0.5, (double)y, (double)z + 0.5, 4);
    grid_add_entity(&g, VE_ENDERMAN, (double)x + 4.5, (double)y, (double)z + 1.5, 40);
    snprintf(g.source, sizeof(g.source), "%s",
             stronghold_region ? "stronghold_snow_pumpkin_placement" : "snowy_biome_pumpkin_placement");
    export_grid_if_enabled(sim, &g, "chain_03_first_snow_golem_created.schem");
    grid_free(&g);

    char start_label[64];
    char end_label[64];
    int start_node = -1;
    for (int i = 0; i < agent->path_len; ++i) {
        if (agent->path[i] >= MACRO_PATH_OFFSET && agent->path[i] < MACRO_PATH_OFFSET + MACRO_BIOME_COUNT) {
            start_node = agent->path[i] - MACRO_PATH_OFFSET;
            break;
        }
    }
    macro_node_label(macro, start_node, start_label, sizeof(start_label));
    macro_node_label(macro, agent->region, end_label, sizeof(end_label));
    char note[NOTE_LEN];
    double path_distance = agent_macro_path_distance(macro, agent);
    snprintf(note, sizeof(note),
             "first_golem carrier=%" PRIu64 "; from=%s; to=%s; pos=(%d,%d,%d); moves=%d; dist=%.0fblk; years=%.3f; consumed=2snow+pumpkin",
             agent->id, start_label, end_label, x, y, z,
             agent->moves, path_distance, agent->current_year - agent->birth_year);
    ledger_add_major_event(sim, macro, "first_snow_golem_created",
                           "First snow golem created",
                           (long double)agent->current_year, agent->region,
                           note);
    long double old_years = sim->stats.years;
    sim->stats.years = (long double)agent->current_year;
    replay_add(sim, EVT_SNOW_GOLEM_FORMED,
               stronghold_region ? LOC_STRONGHOLD : LOC_SNOWFIELD,
               replay_actor_u64(agent->id),
               agent->moves,
               path_distance > 2147483647.0 ? 2147483647 : (int)path_distance,
               note);
    sim->stats.years = old_years;
    stats->exported_first_snow_golem = true;
}

static bool build_stronghold_route_after_blast(LocalGrid *g, int open_segments,
                                               int tnt_on_pad, IgnitionKind kind,
                                               int used_tnt, Rng *rng,
                                               uint32_t *destroyed_blocks)
{
    build_stronghold_route_grid(g, open_segments, tnt_on_pad);
    int seg = open_segments < 3 ? open_segments : 2;
    double jitter_x = ((double)rng_range(rng, -2, 2)) * 0.20;
    double jitter_z = ((double)rng_range(rng, -2, 2)) * 0.20;
    double cx = 16.5 + (double)seg + jitter_x;
    double cy = 2.4;
    double cz = 10.5 + jitter_z;
    double radius = kind == IGNITION_CREEPER_BLAST ? 2.35 : 1.95;
    if (used_tnt > 0) {
        radius += 0.28 * (double)used_tnt;
    }
    uint32_t destroyed = grid_apply_explosion(g, cx, cy, cz, radius);
    if (destroyed_blocks) {
        *destroyed_blocks = destroyed;
    }
    int target_x = 16 + seg;
    if (target_x >= g->sx) {
        target_x = g->sx - 2;
    }
    return grid_air_connected(g, 10, 2, 10, target_x, 2, 10);
}

static double dist2_2d(double ax, double az, double bx, double bz)
{
    double dx = ax - bx;
    double dz = az - bz;
    return dx * dx + dz * dz;
}

static double point_segment_dist2_2d(double px, double pz, double ax, double az, double bx, double bz)
{
    double vx = bx - ax;
    double vz = bz - az;
    double wx = px - ax;
    double wz = pz - az;
    double len2 = vx * vx + vz * vz;
    double t = len2 > 0.0 ? (wx * vx + wz * vz) / len2 : 0.0;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    double cx = ax + vx * t;
    double cz = az + vz * t;
    return dist2_2d(px, pz, cx, cz);
}

static bool projectile_line_intersects_tnt(const LocalGrid *g,
                                           double ax, double az,
                                           double bx, double bz,
                                           double radius)
{
    double r2 = radius * radius;
    for (int y = 0; y < g->sy; ++y) {
        for (int z = 0; z < g->sz; ++z) {
            for (int x = 0; x < g->sx; ++x) {
                if (grid_get(g, x, y, z) == VB_TNT) {
                    if (point_segment_dist2_2d((double)x + 0.5, (double)z + 0.5,
                                               ax, az, bx, bz) <= r2) {
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

static void build_route_ignition_arena(LocalGrid *g, int open_segments, int tnt_on_pad, IgnitionKind kind)
{
    build_stronghold_route_grid(g, open_segments, tnt_on_pad);
    grid_add_entity(g, VE_SNOW_GOLEM, 16.5, 1.0, 10.5, 4);
    if (kind == IGNITION_CREEPER_BLAST) {
        grid_add_entity(g, VE_CREEPER, 13.5, 1.0, 10.5, 20);
    } else {
        grid_add_entity(g, VE_SKELETON, 4.5, 1.0, 10.5, 20);
    }
}

static void build_end_ignition_arena(LocalGrid *g, int tnt_on_pad, IgnitionKind kind, bool dragon_vulnerable)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_END_STONE);
    grid_box(g, 0, 1, 0, g->sx - 1, 6, g->sz - 1, VB_AIR);
    grid_box(g, 9, 1, 9, 15, 1, 15, VB_OBSIDIAN);
    int placed = 0;
    for (int z = 10; z <= 14 && placed < tnt_on_pad; ++z) {
        for (int x = 10; x <= 14 && placed < tnt_on_pad; ++x) {
            grid_set(g, x, 2, z, VB_TNT);
            placed++;
        }
    }
    grid_add_entity(g, VE_SNOW_GOLEM, 18.5, 1.0, 12.5, 4);
    if (kind == IGNITION_CREEPER_BLAST) {
        grid_add_entity(g, VE_CREEPER, 15.5, 1.0, 12.5, 20);
    } else {
        grid_add_entity(g, VE_SKELETON, 4.5, 1.0, 12.5, 20);
    }
    grid_add_entity(g, VE_DRAGON, dragon_vulnerable ? 12.5 : 23.5, dragon_vulnerable ? 5.0 : 9.0, 12.5, DRAGON_MAX_HEALTH);
}

static void build_end_crystal_tower_grid(LocalGrid *g, int crystal_index,
                                         int required_blocks, int useful_blocks,
                                         bool destroyed, bool include_skeleton)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_END_STONE);
    int cx = g->sx / 2;
    int cz = g->sz / 2;
    int tower_height = 34 + (crystal_index % 5) * 7;
    if (tower_height > g->sy - 8) {
        tower_height = g->sy - 8;
    }
    grid_box(g, cx - 2, 1, cz - 2, cx + 2, tower_height, cz + 2, VB_OBSIDIAN);
    grid_box(g, cx - 1, tower_height + 1, cz - 1, cx + 1, tower_height + 1, cz + 1, VB_BEDROCK);
    if (!destroyed) {
        grid_add_entity(g, VE_END_CRYSTAL, (double)cx + 0.5, (double)tower_height + 3.0, (double)cz + 0.5, 1);
    }

    int max_blocks = useful_blocks;
    if (max_blocks > required_blocks) {
        max_blocks = required_blocks;
    }
    if (max_blocks < 0) {
        max_blocks = 0;
    }
    for (int i = 0; i < max_blocks; ++i) {
        int y = 1 + (i * tower_height) / (required_blocks > 0 ? required_blocks : 1);
        int side = i % 4;
        int step = (i / 4) % 5;
        int x = cx;
        int z = cz;
        if (side == 0) {
            x = cx - 4 + step;
            z = cz - 4;
        } else if (side == 1) {
            x = cx + 4;
            z = cz - 4 + step;
        } else if (side == 2) {
            x = cx + 4 - step;
            z = cz + 4;
        } else {
            x = cx - 4;
            z = cz + 4 - step;
        }
        grid_set(g, x, y, z, VB_END_STONE);
        if (i % 5 == 0 && y + 1 < g->sy) {
            grid_set(g, x, y + 1, z, VB_END_STONE);
        }
    }

    grid_add_entity(g, VE_SNOW_GOLEM, (double)cx - 5.5, (double)tower_height + 2.0, (double)cz + 0.5, 4);
    if (include_skeleton) {
        grid_add_entity(g, VE_SKELETON, (double)cx + 5.5, (double)tower_height + 2.0, (double)cz + 0.5, 20);
    }
}

static void export_end_crystal_tower_if_enabled(Sim *sim, int crystal_index,
                                                int required_blocks, int useful_blocks,
                                                bool destroyed, bool include_skeleton,
                                                const char *stage)
{
    if (!sim->cfg.export_schem) {
        return;
    }
    LocalGrid g = grid_create(19, 72, 19,
                              destroyed ? "MCMacro End Crystal Destroyed" : "MCMacro End Crystal Route",
                              "minecraft:the_end");
    build_end_crystal_tower_grid(&g, crystal_index, required_blocks, useful_blocks,
                                 destroyed, include_skeleton);
    char file_name[128];
    snprintf(file_name, sizeof(file_name), "chain_04_crystal_%02d_%s.schem",
             crystal_index + 1, stage);
    export_grid_if_enabled(sim, &g, file_name);
    sim->stats.voxel_arenas_built++;
    sim->stats.voxel_blocks_touched += (uint64_t)g.sx * (uint64_t)g.sy * (uint64_t)g.sz;
    grid_free(&g);
}

static void build_end_arrival_scene(LocalGrid *g)
{
    grid_box(g, 0, 0, 0, g->sx - 1, 0, g->sz - 1, VB_END_STONE);
    int cx = g->sx / 2;
    int cz = g->sz / 2;
    for (int z = 0; z < g->sz; ++z) {
        for (int x = 0; x < g->sx; ++x) {
            int dx = x - cx;
            int dz = z - cz;
            int d2 = dx * dx + dz * dz;
            if (d2 > 22 * 22) {
                grid_set(g, x, 0, z, VB_AIR);
            } else if (d2 > 18 * 18 && ((x + z) & 1)) {
                grid_set(g, x, 0, z, VB_AIR);
            }
        }
    }
    grid_box(g, cx - 4, 1, cz - 4, cx + 4, 1, cz + 4, VB_OBSIDIAN);
    grid_add_enderman_carrying(g, (double)cx - 2.5, 2.0, (double)cz + 0.5, VB_DIRT);
    grid_add_enderman_carrying(g, (double)cx + 2.5, 2.0, (double)cz + 0.5, VB_TNT);
    grid_add_entity(g, VE_SNOW_GOLEM, (double)cx + 0.5, 2.0, (double)cz - 2.5, 4);
    grid_add_entity(g, VE_SKELETON, (double)cx + 0.5, 2.0, (double)cz + 3.5, 20);
    snprintf(g->source, sizeof(g->source), "%s", "distilled_end_arrival_platform");
}

static void write_example_manifest(const Sim *sim)
{
    ensure_dir(sim->cfg.schem_dir);
    char path[512];
    snprintf(path, sizeof(path), "%s/example_manifest.json", sim->cfg.schem_dir);
    FILE *f = fopen(path, "wb");
    if (!f) {
        fprintf(stderr, "failed to write example manifest: %s\n", path);
        return;
    }
    fprintf(f,
            "{\n"
            "  \"kind\": \"mcmacro_example_schematic_catalog\",\n"
            "  \"world_seed\": %" PRIu64 ",\n"
            "  \"minecraft_truth_source\": \"MCP-Reborn-1.21 / Minecraft 1.21.4 source and provided vanilla NBT templates\",\n"
            "  \"accuracy_note\": \"Outpost and mansion scenes paste provided vanilla structure template NBT pieces into seeded local terrain. Stronghold, snow, End, explosion, crystal, and dragon scenes are distilled local arenas until the Java world-capture backend is added.\",\n"
            "  \"schematics_written\": %" PRIu64 ",\n"
            "  \"moments\": [\n"
            "    {\"file\":\"chain_01_first_carved_pumpkin_picked_up.schem\",\"moment\":\"first carved pumpkin pickup\",\"status\":\"vanilla-template-backed outpost pieces plus seeded terrain deformation\"},\n"
            "    {\"file\":\"chain_02_first_tnt_picked_up.schem\",\"moment\":\"first mansion TNT pickup\",\"status\":\"vanilla-template-backed mansion room pieces inside distilled mansion shell\"},\n"
            "    {\"file\":\"chain_03_first_snow_golem_created.schem\",\"moment\":\"first snow golem creation\",\"status\":\"distilled snowy terrain; consumes two snow blocks and the pumpkin\"},\n"
            "    {\"file\":\"example_04_stronghold_creeper_encounter.schem\",\"moment\":\"snow golem provokes creeper near stronghold route\",\"status\":\"distilled stronghold portal-route arena\"},\n"
            "    {\"file\":\"example_05_stronghold_tnt_ignition.schem\",\"moment\":\"snow golem plus skeleton flame-arrow TNT ignition\",\"status\":\"distilled stronghold portal-route arena\"},\n"
            "    {\"file\":\"example_06_stronghold_route_opened.schem\",\"moment\":\"explosion opens route toward portal room\",\"status\":\"distilled voxel explosion/connectivity result\"},\n"
            "    {\"file\":\"example_07_portal_room_access.schem\",\"moment\":\"completed portal room accessible\",\"status\":\"distilled stronghold portal room with twelve filled frames\"},\n"
            "    {\"file\":\"example_08_end_arrival.schem\",\"moment\":\"life and carried blocks enter the End\",\"status\":\"distilled End spawn platform\"},\n"
            "    {\"file\":\"example_09_end_crystal_reachable.schem\",\"moment\":\"End crystal route becomes reachable\",\"status\":\"distilled obsidian tower and Enderman block route\"},\n"
            "    {\"file\":\"example_10_end_crystal_destroyed.schem\",\"moment\":\"End crystal destroyed\",\"status\":\"distilled obsidian tower after crystal removal\"},\n"
            "    {\"file\":\"example_11_end_tnt_ignition.schem\",\"moment\":\"End TNT ignition near dragon\",\"status\":\"distilled End combat arena\"},\n"
            "    {\"file\":\"example_12_dragon_tnt_hit.schem\",\"moment\":\"dragon takes lethal TNT damage\",\"status\":\"distilled End combat arena\"}\n"
            "  ]\n"
            "}\n",
            sim->cfg.seed, sim->stats.schematics_written);
    fclose(f);
}

static int run_example_schematic_mode(Sim *sim)
{
    sim->cfg.export_schem = true;
    ensure_dir(sim->cfg.schem_dir);

    MacroBiomeGraph macro;
    macro_generate_graph(&macro, &sim->cfg, sim->cfg.seed ^ UINT64_C(0x71d7b33f4a2c90e1));
    HybridTntStats stats;
    memset(&stats, 0, sizeof(stats));

    export_first_pumpkin_pickup_if_needed(sim, &stats, macro.outpost_node);
    export_first_tnt_pickup_if_needed(sim, &stats, macro.mansion_node);

    HybridAgent golem_agent;
    memset(&golem_agent, 0, sizeof(golem_agent));
    golem_agent.id = 1;
    golem_agent.resource_id = 1;
    golem_agent.region = macro.stronghold_node;
    golem_agent.birth_year = 0.0;
    golem_agent.current_year = 812345.0;
    golem_agent.moves = 7;
    golem_agent.path[golem_agent.path_len++] = HR_OUTPOST_FEATURE;
    golem_agent.path[golem_agent.path_len++] = HR_OUTPOST_EXTERIOR;
    golem_agent.path[golem_agent.path_len++] = MACRO_PATH_OFFSET + macro.outpost_node;
    golem_agent.path[golem_agent.path_len++] = MACRO_PATH_OFFSET + macro.snow_node;
    golem_agent.path[golem_agent.path_len++] = MACRO_PATH_OFFSET + macro.stronghold_node;
    export_first_snow_golem_if_needed(sim, &stats, &macro, &golem_agent, true);

    LocalGrid route_creeper = grid_create(21, 8, 21,
                                          "MCMacro Example Stronghold Creeper Encounter",
                                          "minecraft:dripstone_caves");
    build_route_ignition_arena(&route_creeper, 0, 0, IGNITION_CREEPER_BLAST);
    export_grid_if_enabled(sim, &route_creeper, "example_04_stronghold_creeper_encounter.schem");
    grid_free(&route_creeper);

    LocalGrid route_tnt = grid_create(21, 8, 21,
                                      "MCMacro Example Stronghold TNT Ignition",
                                      "minecraft:dripstone_caves");
    build_route_ignition_arena(&route_tnt, 1, 6, IGNITION_FLAME_ARROW);
    export_grid_if_enabled(sim, &route_tnt, "example_05_stronghold_tnt_ignition.schem");
    grid_free(&route_tnt);

    LocalGrid route_open = grid_create(21, 8, 21,
                                       "MCMacro Example Stronghold Route Opened",
                                       "minecraft:dripstone_caves");
    uint32_t destroyed = 0;
    Rng blast_rng = {sim->cfg.seed ^ UINT64_C(0x5b1a57)};
    (void)build_stronghold_route_after_blast(&route_open, 3, 4, IGNITION_FLAME_ARROW, 4, &blast_rng, &destroyed);
    export_grid_if_enabled(sim, &route_open, "example_06_stronghold_route_opened.schem");
    grid_free(&route_open);

    LocalGrid portal = grid_create(21, 8, 21,
                                   "MCMacro Example Completed Stronghold Portal Room",
                                   "minecraft:dripstone_caves");
    build_stronghold_route_grid(&portal, 3, 0);
    grid_add_entity(&portal, VE_ENDERMAN, 15.5, 2.0, 10.5, 40);
    grid_add_entity(&portal, VE_SNOW_GOLEM, 13.5, 2.0, 10.5, 4);
    export_grid_if_enabled(sim, &portal, "example_07_portal_room_access.schem");
    grid_free(&portal);

    LocalGrid end_arrival = grid_create(48, 16, 48,
                                        "MCMacro Example End Arrival",
                                        "minecraft:the_end");
    build_end_arrival_scene(&end_arrival);
    export_grid_if_enabled(sim, &end_arrival, "example_08_end_arrival.schem");
    grid_free(&end_arrival);

    LocalGrid crystal_route = grid_create(19, 72, 19,
                                          "MCMacro Example End Crystal Reachable",
                                          "minecraft:the_end");
    build_end_crystal_tower_grid(&crystal_route, 0, 64, 64, false, true);
    export_grid_if_enabled(sim, &crystal_route, "example_09_end_crystal_reachable.schem");
    grid_free(&crystal_route);

    LocalGrid crystal_dead = grid_create(19, 72, 19,
                                         "MCMacro Example End Crystal Destroyed",
                                         "minecraft:the_end");
    build_end_crystal_tower_grid(&crystal_dead, 0, 64, 64, true, true);
    export_grid_if_enabled(sim, &crystal_dead, "example_10_end_crystal_destroyed.schem");
    grid_free(&crystal_dead);

    LocalGrid end_ignite = grid_create(25, 10, 25,
                                       "MCMacro Example End TNT Ignition",
                                       "minecraft:the_end");
    build_end_ignition_arena(&end_ignite, 16, IGNITION_FLAME_ARROW, false);
    export_grid_if_enabled(sim, &end_ignite, "example_11_end_tnt_ignition.schem");
    grid_free(&end_ignite);

    LocalGrid dragon_hit = grid_create(25, 10, 25,
                                       "MCMacro Example Dragon TNT Hit",
                                       "minecraft:the_end");
    build_end_ignition_arena(&dragon_hit, 25, IGNITION_CREEPER_BLAST, true);
    export_grid_if_enabled(sim, &dragon_hit, "example_12_dragon_tnt_hit.schem");
    grid_free(&dragon_hit);

    write_replay(sim);
    write_example_manifest(sim);

    printf("\n=== MCMacro example schematic export ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
    printf("schematic directory:        %s\n", sim->cfg.schem_dir);
    printf("manifest:                   %s/example_manifest.json\n", sim->cfg.schem_dir);
    printf("truth-source status:        outpost/mansion use provided vanilla NBT templates; terrain/stronghold/End are distilled until Java world capture is added\n");
    return 0;
}

static void update_end_ignition_dragon_pose(LocalGrid *g, bool dragon_vulnerable, bool blast_aligned)
{
    if (dragon_vulnerable && blast_aligned) {
        (void)grid_entity_set_position(g, VE_DRAGON, 12.5, 5.0, 12.5);
    } else if (dragon_vulnerable) {
        (void)grid_entity_set_position(g, VE_DRAGON, 20.5, 5.0, 12.5);
    } else {
        (void)grid_entity_set_position(g, VE_DRAGON, 23.5, 9.0, 12.5);
    }
}

static LocalIgnitionResult simulate_local_tnt_ignition(Sim *sim,
                                                       HybridIgnitionStats *stats,
                                                       bool end_arena,
                                                       int available_tnt,
                                                       int open_segments,
                                                       LocalGrid *snapshot)
{
    LocalIgnitionResult result;
    memset(&result, 0, sizeof(result));
    if (available_tnt <= 0) {
        return result;
    }

    int max_encounters = end_arena ? 40 : 72;
    for (int encounter = 0; encounter < max_encounters; ++encounter) {
        stats->local_encounters++;
        result.simulated_years += (double)sample_exp(&sim->rng, end_arena ? 1.0 / 36000000.0 : 1.0 / 9000000.0);

        bool skeleton_case = rng_unit(&sim->rng) < (end_arena ? 0.52L : 0.42L);
        if (skeleton_case) {
            stats->flame_arrow_checks++;
            bool has_flame_bow = rng_unit(&sim->rng) < (end_arena ? 0.018L : 0.015L);
            bool retaliates = rng_unit(&sim->rng) < (end_arena ? 0.70L : 0.78L);
            bool misses_golem = rng_unit(&sim->rng) < (end_arena ? 0.12L : 0.16L);

            LocalGrid arena = end_arena
                ? grid_create(25, 10, 25, "MCMacro End TNT Flame Arrow Ignition", "minecraft:the_end")
                : grid_create(21, 8, 21, "MCMacro Stronghold TNT Flame Arrow Ignition", "minecraft:dripstone_caves");
            if (end_arena) {
                build_end_ignition_arena(&arena, available_tnt > 25 ? 25 : available_tnt,
                                         IGNITION_FLAME_ARROW, true);
            } else {
                build_route_ignition_arena(&arena, open_segments,
                                           available_tnt > 25 ? 25 : available_tnt,
                                           IGNITION_FLAME_ARROW);
            }

            bool line_hits_tnt = end_arena
                ? projectile_line_intersects_tnt(&arena, 4.5, 12.5, 18.5, 12.5, 0.65)
                : projectile_line_intersects_tnt(&arena, 4.5, 10.5, 16.5, 10.5, 0.65);

            if (has_flame_bow && retaliates && misses_golem && line_hits_tnt) {
                stats->flame_arrow_ignitions++;
                result.ignited = true;
                result.kind = IGNITION_FLAME_ARROW;
                *snapshot = arena;
                break;
            }
            grid_free(&arena);
        } else {
            stats->creeper_close_calls++;
            bool provoked = rng_unit(&sim->rng) < 0.84L;
            bool gets_close = rng_unit(&sim->rng) < (end_arena ? 0.055L : 0.24L);
            bool detonates = rng_unit(&sim->rng) < (end_arena ? 0.55L : 0.78L);

            LocalGrid arena = end_arena
                ? grid_create(25, 10, 25, "MCMacro End TNT Creeper Ignition", "minecraft:the_end")
                : grid_create(21, 8, 21, "MCMacro Stronghold TNT Creeper Ignition", "minecraft:dripstone_caves");
            if (end_arena) {
                build_end_ignition_arena(&arena, available_tnt > 25 ? 25 : available_tnt,
                                         IGNITION_CREEPER_BLAST, true);
            } else {
                build_route_ignition_arena(&arena, open_segments,
                                           available_tnt > 25 ? 25 : available_tnt,
                                           IGNITION_CREEPER_BLAST);
            }

            bool blast_reaches_tnt = end_arena
                ? dist2_2d(15.5, 12.5, 12.5, 12.5) <= 16.0
                : dist2_2d(13.5, 10.5, 10.5, 10.5) <= 16.0;

            if (provoked && gets_close && detonates && blast_reaches_tnt) {
                stats->creeper_ignitions++;
                result.ignited = true;
                result.kind = IGNITION_CREEPER_BLAST;
                *snapshot = arena;
                break;
            }
            grid_free(&arena);
        }
        stats->failed_local_encounters++;
    }

    if (result.ignited) {
        int tnt_blast_cap = end_arena ? 3 : 5;
        int max_used = available_tnt < tnt_blast_cap ? available_tnt : tnt_blast_cap;
        result.tnt_used = rng_range(&sim->rng, 1, max_used);
        result.dragon_vulnerable = end_arena &&
            rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.075L);
        bool blast_aligned = true;
        if (end_arena && result.kind == IGNITION_CREEPER_BLAST) {
            blast_aligned =
                rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.38L);
            if (!blast_aligned) {
                stats->misaligned_end_creeper_detonations++;
            }
        }
        if (end_arena) {
            update_end_ignition_dragon_pose(snapshot, result.dragon_vulnerable, blast_aligned);
        }
        if (end_arena && result.dragon_vulnerable && blast_aligned) {
            result.damage = rng_range(&sim->rng, 6, 18) + result.tnt_used * rng_range(&sim->rng, 2, 5);
            result.useful = true;
            stats->successful_dragon_hits++;
        } else if (!end_arena) {
            long double open_p = 1.0L - powl(result.kind == IGNITION_CREEPER_BLAST ? 0.78L : 0.84L,
                                             (long double)result.tnt_used);
            open_p = rng_help_bias_chance(&sim->cfg, open_p);
            result.useful = rng_unit(&sim->rng) < open_p;
        } else {
            stats->wasted_end_detonations++;
        }
        stats->tnt_detonated += (uint64_t)result.tnt_used;
    }

    return result;
}

static LocalIgnitionResult simulate_end_direct_creeper_dragon_blast(Sim *sim,
                                                                    HybridIgnitionStats *stats,
                                                                    LocalGrid *snapshot)
{
    LocalIgnitionResult result;
    memset(&result, 0, sizeof(result));
    stats->local_encounters++;
    stats->creeper_close_calls++;

    result.simulated_years = (double)sample_exp(&sim->rng, 1.0 / 8500000.0);

    long double provoked_p = rng_help_bias_chance(&sim->cfg, 0.84L);
    long double gets_close_p = rng_help_bias_chance(&sim->cfg, 0.075L);
    long double detonates_p = rng_help_bias_chance(&sim->cfg, 0.55L);
    bool provoked = rng_unit(&sim->rng) < provoked_p;
    bool gets_close = rng_unit(&sim->rng) < gets_close_p;
    bool detonates = rng_unit(&sim->rng) < detonates_p;
    if (!provoked || !gets_close || !detonates) {
        stats->failed_local_encounters++;
        return result;
    }

    stats->creeper_ignitions++;
    result.ignited = true;
    result.kind = IGNITION_CREEPER_BLAST;
    result.tnt_used = 0;

    long double dragon_vulnerable_p = rng_help_bias_chance(&sim->cfg, 0.035L);
    long double blast_aligned_p = rng_help_bias_chance(&sim->cfg, 0.20L);
    result.dragon_vulnerable = rng_unit(&sim->rng) < dragon_vulnerable_p;
    bool blast_aligned = rng_unit(&sim->rng) < blast_aligned_p;
    if (!blast_aligned) {
        stats->misaligned_end_creeper_detonations++;
    }

    *snapshot = grid_create(25, 10, 25, "MCMacro End Direct Creeper Blast", "minecraft:the_end");
    build_end_ignition_arena(snapshot, 0, IGNITION_CREEPER_BLAST, result.dragon_vulnerable);
    update_end_ignition_dragon_pose(snapshot, result.dragon_vulnerable, blast_aligned);

    if (result.dragon_vulnerable && blast_aligned) {
        result.damage = rng_range(&sim->rng, 2, 9);
        result.useful = true;
        stats->successful_dragon_hits++;
        stats->direct_creeper_dragon_hits++;
        stats->direct_creeper_damage_dealt += (uint64_t)result.damage;
    } else {
        stats->wasted_end_detonations++;
    }

    return result;
}

static HybridRouteStats hybrid_open_stronghold_route(Sim *sim, int staged_tnt, LocalGrid *after_grid)
{
    HybridRouteStats stats;
    memset(&stats, 0, sizeof(stats));
    int remaining_tnt = staged_tnt;
    int open_segments = 0;
    while (open_segments < 3 && remaining_tnt > 0) {
        HybridIgnitionStats local_stats;
        memset(&local_stats, 0, sizeof(local_stats));
        LocalGrid ignition_snapshot;
        memset(&ignition_snapshot, 0, sizeof(ignition_snapshot));
        LocalIgnitionResult ignition = simulate_local_tnt_ignition(sim, &local_stats, false,
                                                                   remaining_tnt, open_segments,
                                                                   &ignition_snapshot);
        stats.ignition_attempts += local_stats.local_encounters;
        stats.flame_arrow_checks += local_stats.flame_arrow_checks;
        stats.creeper_close_calls += local_stats.creeper_close_calls;
        stats.flame_arrow_ignitions += local_stats.flame_arrow_ignitions;
        stats.creeper_ignitions += local_stats.creeper_ignitions;
        stats.failed_local_encounters += local_stats.failed_local_encounters;
        stats.simulated_years += ignition.simulated_years;
        if (!ignition.ignited) {
            grid_free(&ignition_snapshot);
            break;
        }

        remaining_tnt -= ignition.tnt_used;
        stats.tnt_consumed += (uint64_t)ignition.tnt_used;
        stats.explosions++;
        if (ignition.useful) {
            open_segments++;
            stats.route_segments_opened = (uint64_t)open_segments;
        }
        grid_free(&ignition_snapshot);
    }
    stats.success = open_segments >= 3;
    *after_grid = grid_create(21, 8, 21, "MCMacro Hybrid Stronghold Route After Explosions", "minecraft:dripstone_caves");
    build_stronghold_route_grid(after_grid, open_segments, remaining_tnt > 25 ? 25 : remaining_tnt);
    return stats;
}

static int hybrid_choose_edge(Sim *sim, const HybridRegion *r)
{
    double weights[8];
    double total = 0.0;
    for (int i = 0; i < r->edge_count; ++i) {
        const HybridEdge *e = &r->edges[i];
        double affinity = 1.0;
        if (e->to == HR_RIVERLAND) {
            affinity *= 0.55; /* Endermen dislike water-heavy regions. */
        }
        if (e->to == HR_MOUNTAIN_PASS) {
            affinity *= 0.75;
        }
        weights[i] = affinity / e->traversal_cost;
        total += weights[i];
    }
    if (total <= 0.0) {
        return -1;
    }
    double pick = (double)rng_unit(&sim->rng) * total;
    for (int i = 0; i < r->edge_count; ++i) {
        pick -= weights[i];
        if (pick <= 0.0) {
            return i;
        }
    }
    return r->edge_count - 1;
}

static int macro_choose_edge(Sim *sim, const MacroBiomeGraph *graph, const MacroBiomeNode *node)
{
    double weights[8];
    double total = 0.0;
    double current_portal_distance = 0.0;
    double best_progress_weight = -1.0;
    int best_progress_edge = -1;
    bool bias_toward_portal = sim->cfg.rng_help > 0 &&
                              graph->stronghold_node >= 0 &&
                              graph->stronghold_node < MACRO_BIOME_COUNT &&
                              node->id >= 0 &&
                              node->id < MACRO_BIOME_COUNT;
    if (bias_toward_portal) {
        current_portal_distance = macro_node_distance(graph, node->id, graph->stronghold_node);
    }
    for (int i = 0; i < node->edge_count; ++i) {
        const MacroEdge *e = &node->edges[i];
        MacroBiomeType type = graph->nodes[e->to].type;
        double affinity = 1.0;
        if (type == MB_OCEAN) affinity *= 0.05;
        if (type == MB_SWAMP) affinity *= 0.45;
        if (type == MB_MOUNTAIN) affinity *= 0.55;
        if (type == MB_CAVE) affinity *= 0.72;
        if (type == MB_DARK_FOREST || type == MB_FOREST) affinity *= 1.12;
        if (bias_toward_portal) {
            double next_portal_distance = macro_node_distance(graph, e->to, graph->stronghold_node);
            if (next_portal_distance < current_portal_distance) {
                double directional = rng_help_directional_factor(&sim->cfg);
                double progress = (current_portal_distance - next_portal_distance) /
                                  fmax(current_portal_distance, 1.0);
                double scaled = 1.0 + (directional - 1.0) * fmax(0.25, fmin(1.0, progress * 8.0));
                affinity *= scaled;
                double progress_weight = progress / fmax(e->traversal_cost, 0.001);
                if (progress_weight > best_progress_weight) {
                    best_progress_weight = progress_weight;
                    best_progress_edge = i;
                }
            }
        }
        weights[i] = affinity / e->traversal_cost;
        total += weights[i];
    }
    if (bias_toward_portal && sim->cfg.rng_help >= 100 && best_progress_edge >= 0) {
        return best_progress_edge;
    }
    if (total <= 0.0) {
        return -1;
    }
    double pick = (double)rng_unit(&sim->rng) * total;
    for (int i = 0; i < node->edge_count; ++i) {
        pick -= weights[i];
        if (pick <= 0.0) {
            return i;
        }
    }
    return node->edge_count - 1;
}

static long double vanilla_random_stroll_attempts_per_year(void)
{
    return model_ticks_per_year() / 120.0L;
}

static long double macro_boundary_cross_probability_per_stroll(const MacroBiomeGraph *graph, int node_id)
{
    if (node_id < 0 || node_id >= MACRO_BIOME_COUNT) {
        return 0.0L;
    }
    if (macro_is_far_node(node_id)) {
        long double far_area = graph->far_node_area_blocks;
        if (far_area <= 0.0L) {
            return 0.0L;
        }
        long double explicit_w = (graph->max_x > graph->min_x) ? (long double)(graph->max_x - graph->min_x) : (long double)macro_graph_span_blocks();
        long double explicit_h = (graph->max_z > graph->min_z) ? (long double)(graph->max_z - graph->min_z) : (long double)macro_graph_span_blocks();
        long double boundary_band = (explicit_w + explicit_h) * 2.0L * (long double)MACRO_NODE_SPAN_BLOCKS;
        long double node_width = sqrtl(macro_node_area_blocks_for_graph(graph, node_id));
        long double vanilla_step = 8.0L;
        long double local_boundary_p = (vanilla_step / node_width) * (vanilla_step / node_width) * 0.18L;
        long double p = local_boundary_p * (boundary_band / far_area);
        if (p < 1.0e-15L) {
            p = 1.0e-15L;
        }
        return p;
    }
    const MacroBiomeNode *node = &graph->nodes[node_id];
    if (node->edge_count <= 0) {
        return 0.0L;
    }

    long double node_width = sqrtl(macro_node_area_blocks_for_graph(graph, node_id));
    long double vanilla_step = 8.0L;
    long double diffusion_probability = (vanilla_step / node_width) * (vanilla_step / node_width);
    long double navigation_success = 0.18L;
    long double terrain = 1.0L / (long double)macro_biome_cost(node->type);
    if (node->type == MB_OCEAN) terrain *= 0.05L;
    if (node->type == MB_SWAMP) terrain *= 0.45L;
    if (node->type == MB_MOUNTAIN) terrain *= 0.55L;
    if (node->type == MB_CAVE) terrain *= 0.72L;
    if (node->type == MB_DARK_FOREST || node->type == MB_FOREST) terrain *= 1.12L;

    long double p = diffusion_probability * navigation_success * terrain;
    if (p < 1.0e-12L) {
        p = 1.0e-12L;
    }
    if (p > 0.02L) {
        p = 0.02L;
    }
    return p;
}

static double macro_boundary_cross_rate_per_year(const MacroBiomeGraph *graph, int node_id)
{
    return (double)(vanilla_random_stroll_attempts_per_year() *
                    macro_boundary_cross_probability_per_stroll(graph, node_id));
}

static long double vanilla_enderman_place_attempts_per_year(void)
{
    return model_ticks_per_year() / 2000.0L;
}

static long double macro_carried_block_valid_placement_probability(MacroBiomeType type, VBlock block)
{
    long double p = 0.016L;
    switch (type) {
    case MB_PLAINS: p = 0.024L; break;
    case MB_FOREST: p = 0.020L; break;
    case MB_DARK_FOREST: p = 0.017L; break;
    case MB_DESERT: p = 0.026L; break;
    case MB_SNOWY: p = 0.022L; break;
    case MB_MOUNTAIN: p = 0.014L; break;
    case MB_CAVE: p = 0.011L; break;
    case MB_SWAMP: p = 0.010L; break;
    case MB_OCEAN: p = 0.002L; break;
    case MB_FAR_WORLD: p = 0.015L; break;
    case MB_COUNT: break;
    }

    if (block == VB_TNT) {
        p *= 1.05L;
    } else if (block == VB_CARVED_PUMPKIN) {
        p *= 0.90L;
    } else {
        p *= 1.15L;
    }

    if (p < 0.001L) {
        p = 0.001L;
    }
    if (p > 0.04L) {
        p = 0.04L;
    }
    return p;
}

static double rng_help_favorable_factor(const SimConfig *cfg)
{
    return 1.0 + rng_help_fraction(cfg) * 9.0;
}

static double rng_help_unfavorable_factor(const SimConfig *cfg)
{
    return 1.0 - rng_help_fraction(cfg);
}

static double rng_help_directional_factor(const SimConfig *cfg)
{
    return 1.0 + rng_help_fraction(cfg) * 24.0;
}

static double rng_help_fraction(const SimConfig *cfg)
{
    if (!cfg || cfg->rng_help == 0) {
        return 0.0;
    }
    if (cfg->rng_help >= 100) {
        return 1.0;
    }
    return (double)cfg->rng_help / 100.0;
}

static long double rng_help_bias_chance(const SimConfig *cfg, long double base_chance)
{
    long double h = (long double)rng_help_fraction(cfg);
    if (base_chance <= 0.0L) {
        return h >= 1.0L ? 1.0L : 0.0L;
    }
    if (base_chance >= 1.0L || h <= 0.0L) {
        return base_chance;
    }
    long double shaped = h * h;
    long double p = base_chance + (1.0L - base_chance) * shaped;
    if (p > 1.0L) p = 1.0L;
    return p;
}

static double rng_help_place_rate_factor(const SimConfig *cfg, const MacroBiomeGraph *graph, int node_id, VBlock block)
{
    if (!cfg->rng_help || node_id < 0 || node_id >= MACRO_BIOME_COUNT) {
        return 1.0;
    }
    bool at_stronghold = node_id == graph->stronghold_node;
    if (block == VB_CARVED_PUMPKIN) {
        /* Assisted RNG favors the snowy biome over the portal specifically.
           Other snowy biomes can still create golems naturally, but they are
           premature placements rather than favorable logistics outcomes. */
        return at_stronghold ? rng_help_favorable_factor(cfg) : rng_help_unfavorable_factor(cfg);
    }
    if (block == VB_TNT) {
        return at_stronghold ? rng_help_favorable_factor(cfg) : rng_help_unfavorable_factor(cfg);
    }
    return 1.0;
}

static long double rng_help_golem_death_probability(const SimConfig *cfg, long double base_death_p, bool creeper_case)
{
    long double help = (long double)rng_help_fraction(cfg);
    if (help <= 0.0L) {
        return base_death_p;
    }
    long double reduction = base_death_p * help;
    long double p = base_death_p - reduction;
    long double floor = 0.0L;
    if (p < floor) p = floor;
    if (p > base_death_p) p = base_death_p;
    return p;
}

static double macro_carried_block_place_rate_per_year(const MacroBiomeGraph *graph, int node_id, VBlock block)
{
    MacroBiomeType type = MB_FAR_WORLD;
    if (node_id >= 0 && node_id < MACRO_BIOME_COUNT) {
        type = graph->nodes[node_id].type;
    }
    return (double)(vanilla_enderman_place_attempts_per_year() *
                    macro_carried_block_valid_placement_probability(type, block));
}

static long double macro_expected_local_strolls_per_crossing(const MacroBiomeGraph *graph, int node_id)
{
    long double p = macro_boundary_cross_probability_per_stroll(graph, node_id);
    return p > 0.0L ? 1.0L / p : 0.0L;
}

static bool macro_node_on_far_side(const MacroBiomeGraph *macro, int node_id, int far_node)
{
    const MacroBiomeNode *node = &macro->nodes[node_id];
    int span = macro_node_span_blocks(macro, node_id);
    int half = span / 2;
    int band = span * 2;
    switch (far_node) {
    case MACRO_FAR_NORTH:
        return node->z - half <= macro->min_z + band;
    case MACRO_FAR_SOUTH:
        return node->z + half >= macro->max_z - band;
    case MACRO_FAR_WEST:
        return node->x - half <= macro->min_x + band;
    case MACRO_FAR_EAST:
        return node->x + half >= macro->max_x - band;
    case MACRO_FAR_NORTH_WEST:
        return node->z - half <= macro->min_z + band || node->x - half <= macro->min_x + band;
    case MACRO_FAR_NORTH_EAST:
        return node->z - half <= macro->min_z + band || node->x + half >= macro->max_x - band;
    case MACRO_FAR_SOUTH_WEST:
        return node->z + half >= macro->max_z - band || node->x - half <= macro->min_x + band;
    case MACRO_FAR_SOUTH_EAST:
        return node->z + half >= macro->max_z - band || node->x + half >= macro->max_x - band;
    default:
        return false;
    }
}

static int macro_choose_far_return_node(Sim *sim, const MacroBiomeGraph *macro, int far_node)
{
    int far_idx = macro_far_index(far_node);
    if (far_idx >= 0 && far_idx < MACRO_FAR_NODE_COUNT && macro->far_returns[far_idx].count > 0) {
        if (sim->cfg.rng_help >= 100 && macro->far_returns[far_idx].best_stronghold_node >= 0) {
            return macro->far_returns[far_idx].best_stronghold_node;
        }
        int count = macro->far_returns[far_idx].count;
        long double target = rng_unit(&sim->rng) * macro->far_returns[far_idx].total_weight;
        int lo = 0;
        int hi = count - 1;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            if (macro->far_returns[far_idx].prefix_weights[mid] < target) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        return macro->far_returns[far_idx].nodes[lo];
    }
    return macro->stronghold_node >= 0 ? macro->stronghold_node : 0;
}

static bool macro_cross_boundary(Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
                                 HybridAgent *agent)
{
    if (macro_is_far_node(agent->region)) {
        int dest = macro_choose_far_return_node(sim, macro, agent->region);
        stats->compressed_local_strolls += macro_expected_local_strolls_per_crossing(macro, agent->region);
        stats->macro_boundary_crossings++;
        agent->region = dest;
        agent->moves++;
        stats->region_moves++;
        if (agent->path_len < ARRAY_LEN(agent->path)) {
            agent->path[agent->path_len++] = MACRO_PATH_OFFSET + agent->region;
        }
        return true;
    }

    const MacroBiomeNode *node = &macro->nodes[agent->region];
    int edge_idx = macro_choose_edge(sim, macro, node);
    if (edge_idx < 0) {
        return false;
    }
    const MacroEdge *e = &node->edges[edge_idx];
    stats->compressed_local_strolls += macro_expected_local_strolls_per_crossing(macro, agent->region);
    stats->macro_boundary_crossings++;
    if (rng_unit(&sim->rng) < (long double)e->hazard_rate) {
        stats->carrier_deaths++;
        agent->alive = false;
        return false;
    }
    agent->region = e->to;
    agent->moves++;
    stats->region_moves++;
    if (agent->path_len < ARRAY_LEN(agent->path)) {
        agent->path[agent->path_len++] = MACRO_PATH_OFFSET + agent->region;
    }
    return true;
}

static bool hybrid_try_snowfield_placement(Sim *sim, HybridAgent *agent, HybridStats *stats, LocalGrid *success_grid)
{
    stats->snowfield_place_attempts++;
    LocalGrid g = grid_create(17, 12, 17, "MCMacro Hybrid Snow Golem Provenance", "minecraft:snowy_plains");
    int base_x = 0;
    int base_y = 0;
    int base_z = 0;
    build_hybrid_snowfield(&g, false, &base_x, &base_y, &base_z);

    int x = rng_range(&sim->rng, 0, g.sx - 1);
    int z = rng_range(&sim->rng, 0, g.sz - 1);
    int y = 4;
    grid_set(&g, x, y, z, VB_CARVED_PUMPKIN);
    stats->valid_pattern_checks++;
    bool success = snow_golem_pattern_valid(&g, x, 2, z);
    if (success) {
        grid_set(&g, x, 2, z, VB_AIR);
        grid_set(&g, x, 3, z, VB_AIR);
        grid_set(&g, x, 4, z, VB_AIR);
        grid_add_entity(&g, VE_SNOW_GOLEM, (double)x + 0.5, 2.0, (double)z + 0.5, 4);
        *success_grid = g;
        (void)agent;
        return true;
    }

    grid_free(&g);
    return false;
}

static bool hybrid_try_tnt_staging_placement(Sim *sim, HybridAgent *agent, HybridTntStats *stats,
                                             LocalGrid *staging, MacroNodePool *loose_tnt,
                                             uint32_t *current_staged_tnt)
{
    stats->staging_place_attempts++;
    int x = rng_range(&sim->rng, 1, staging->sx - 2);
    int z = rng_range(&sim->rng, 1, staging->sz - 2);
    int y = 2;
    bool useful = x >= 8 && x <= 12 && z >= 8 && z <= 12;
    grid_set(staging, x, y, z, VB_TNT);
    (void)agent;
    if (useful) {
        stats->useful_staging_placements++;
        stats->tnt_staged++;
        macro_pool_add(loose_tnt, agent->region, 1);
        (*current_staged_tnt)++;
        stats->current_staged_tnt = *current_staged_tnt;
        return true;
    }
    return false;
}

static bool hybrid_simulate_carrier(Sim *sim, HybridStats *stats, uint64_t id, double start_year, HybridAgent *out_winner, LocalGrid *success_grid)
{
    HybridRegion regions[HR_COUNT];
    hybrid_build_graph(regions);
    HybridAgent agent;
    memset(&agent, 0, sizeof(agent));
    agent.id = id;
    agent.region = HR_OUTPOST_FEATURE;
    agent.carried = VB_CARVED_PUMPKIN;
    agent.birth_year = start_year;
    agent.current_year = start_year;
    agent.alive = true;
    agent.path[agent.path_len++] = agent.region;

    for (int step = 0; step < 220 && agent.alive && agent.carried != VB_AIR; ++step) {
        const HybridRegion *r = &regions[agent.region];
        double move_rate = 0.55;
        double place_rate = (agent.region == HR_SNOWFIELD_ARENA) ? 0.22 : 0.11;
        double death_rate = 0.010 + (r->type == HRT_RIVER ? 0.050 : 0.0) + (r->type == HRT_MOUNTAIN ? 0.018 : 0.0);
        double local_wait_rate = 0.20;
        double total = move_rate + place_rate + death_rate + local_wait_rate;
        agent.current_year += (double)sample_exp(&sim->rng, total);
        double pick = (double)rng_unit(&sim->rng) * total;

        if ((pick -= death_rate) <= 0.0) {
            stats->carrier_deaths++;
            agent.alive = false;
            break;
        }
        if ((pick -= place_rate) <= 0.0) {
            if (agent.region == HR_SNOWFIELD_ARENA) {
                if (hybrid_try_snowfield_placement(sim, &agent, stats, success_grid)) {
                    agent.carried = VB_AIR;
                    stats->golems_created++;
                    *out_winner = agent;
                    return true;
                }
            }
            stats->useless_placements++;
            agent.failed_placement_opportunities++;
            agent.carried = VB_AIR;
            break;
        }
        if ((pick -= move_rate) <= 0.0) {
            int edge_idx = hybrid_choose_edge(sim, r);
            if (edge_idx >= 0) {
                const HybridEdge *e = &r->edges[edge_idx];
                agent.current_year += e->distance / 35.0;
                if (rng_unit(&sim->rng) < (long double)e->hazard_rate) {
                    stats->carrier_deaths++;
                    agent.alive = false;
                    break;
                }
                agent.region = e->to;
                agent.moves++;
                stats->region_moves++;
                if (agent.path_len < ARRAY_LEN(agent.path)) {
                    agent.path[agent.path_len++] = agent.region;
                }
                if (agent.region == HR_SNOWFIELD_ARENA) {
                    stats->snowfield_entries++;
                }
            }
        }
    }

    stats->failed_carriers++;
    return false;
}

static bool hybrid_simulate_tnt_carrier(Sim *sim, const MacroBiomeGraph *macro, HybridTntStats *stats,
                                        uint64_t id, double start_year, int start_node,
                                        uint64_t resource_id, bool replay_resource_tracked,
                                        bool from_mansion, MacroNodePool *loose_tnt,
                                        uint32_t *current_staged_tnt,
                                        HybridAgent *out_success, LocalGrid *staging)
{
    HybridAgent agent;
    memset(&agent, 0, sizeof(agent));
    agent.id = id;
    agent.resource_id = resource_id;
    agent.region = start_node;
    agent.carried = VB_TNT;
    agent.birth_year = start_year;
    agent.current_year = start_year;
    agent.alive = true;
    agent.replay_resource_tracked = replay_resource_tracked;
    bool outcome_logged = false;
    if (from_mansion) {
        agent.path[agent.path_len++] = HR_MANSION_TNT_ROOM;
        agent.path[agent.path_len++] = HR_MANSION_INTERIOR;
    }
    agent.path[agent.path_len++] = MACRO_PATH_OFFSET + agent.region;

    for (int step = 0; step < 1400 && agent.alive && agent.carried != VB_AIR; ++step) {
        bool at_stronghold_biome = agent.region == macro->stronghold_node;
        double move_rate = macro_boundary_cross_rate_per_year(macro, agent.region);
        double place_rate = macro_carried_block_place_rate_per_year(macro, agent.region, agent.carried) *
                            rng_help_place_rate_factor(&sim->cfg, macro, agent.region, agent.carried);
        double death_rate = 0.0;
        double local_wait_rate = 0.24;
        if (sim->cfg.rng_help >= 100 && at_stronghold_biome) {
            move_rate = 0.0;
            local_wait_rate = 0.0;
            if (place_rate <= 0.0) place_rate = 1.0;
        }
        double total = move_rate + place_rate + death_rate + local_wait_rate;
        agent.current_year += (double)sample_exp(&sim->rng, total);
        double pick = (double)rng_unit(&sim->rng) * total;

        if ((pick -= death_rate) <= 0.0) {
            stats->carrier_deaths++;
            agent.alive = false;
            break;
        }
        if ((pick -= place_rate) <= 0.0) {
            long double staging_chance = rng_help_bias_chance(&sim->cfg, 0.16L);
            if (at_stronghold_biome && rng_unit(&sim->rng) < staging_chance) {
                stats->staging_entries++;
                if (hybrid_try_tnt_staging_placement(sim, &agent, stats, staging, loose_tnt, current_staged_tnt)) {
                    if (agent.path_len < ARRAY_LEN(agent.path)) {
                        agent.path[agent.path_len++] = HR_STRONGHOLD_STAGING_ARENA;
                    }
                    ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                                               "useful_stronghold_staging",
                                               stats->tnt_staged, true,
                                               "TNT placement landed in the stronghold staging area");
                    if (agent.replay_resource_tracked) {
                        ledger_stage_tnt_resource(sim, agent.resource_id);
                    }
                    agent.carried = VB_AIR;
                    *out_success = agent;
                    return true;
                }
            }
            stats->useless_placements++;
            macro_pool_add(loose_tnt, agent.region, 1);
            uint64_t loose_total = macro_pool_total(loose_tnt);
            if (loose_total > stats->loose_tnt_peak) {
                stats->loose_tnt_peak = loose_total;
            }
            agent.failed_placement_opportunities++;
            ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                                       at_stronghold_biome ? "almost_wrong_stronghold_tnt" : "useless_placement",
                                       stats->useless_placements, false,
                                       at_stronghold_biome
                                           ? "TNT reached the stronghold biome but missed the useful staging coordinates"
                                           : "TNT was placed in a non-useful macro region and became loose again");
            if (agent.replay_resource_tracked) {
                ledger_track_loose_resource(sim, REPLAY_RESOURCE_TNT, agent.resource_id, agent.region);
            }
            outcome_logged = true;
            agent.carried = VB_AIR;
            break;
        }
        if ((pick -= move_rate) <= 0.0) {
            if (!macro_cross_boundary(sim, macro, stats, &agent) && !agent.alive) {
                break;
            }
        }
    }

    if (agent.carried != VB_AIR) {
        macro_pool_add(loose_tnt, agent.region, 1);
        uint64_t loose_total = macro_pool_total(loose_tnt);
        if (loose_total > stats->loose_tnt_peak) {
            stats->loose_tnt_peak = loose_total;
        }
        if (agent.replay_resource_tracked) {
            ledger_track_loose_resource(sim, REPLAY_RESOURCE_TNT, agent.resource_id, agent.region);
        }
    }
    stats->failed_carriers++;
    if (!outcome_logged) {
        ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                                   "wandered_out_without_use", stats->failed_carriers, false,
                                   "TNT carrier exhausted its simulated wandering window without useful placement");
    }
    return false;
}

static bool hybrid_simulate_stronghold_pumpkin_carrier(Sim *sim, const MacroBiomeGraph *macro,
                                                       HybridTntStats *stats,
                                                       uint64_t id, double start_year, int start_node,
                                                       uint64_t resource_id, bool replay_resource_tracked,
                                                       bool from_outpost, bool pickup_has_coords,
                                                       int pickup_x, int pickup_y, int pickup_z,
                                                       MacroNodePool *loose_pumpkins,
                                                       MacroNodePool *regional_golems,
                                                       uint32_t *current_stronghold_golems,
                                                       double *out_end_year)
{
    HybridAgent agent;
    memset(&agent, 0, sizeof(agent));
    agent.id = id;
    agent.resource_id = resource_id;
    agent.region = start_node;
    agent.carried = VB_CARVED_PUMPKIN;
    agent.birth_year = start_year;
    agent.current_year = start_year;
    agent.alive = true;
    agent.replay_resource_tracked = replay_resource_tracked;
    if (from_outpost) {
        agent.path[agent.path_len++] = HR_OUTPOST_FEATURE;
        agent.path[agent.path_len++] = HR_OUTPOST_EXTERIOR;
    }
    agent.path[agent.path_len++] = MACRO_PATH_OFFSET + agent.region;

    for (int step = 0; step < 1400 && agent.carried != VB_AIR; ++step) {
        const MacroBiomeNode *node = &macro->nodes[agent.region];
        bool at_stronghold_snow = agent.region == macro->stronghold_node;
        bool at_other_snow = !at_stronghold_snow && node->type == MB_SNOWY;
        double move_rate = macro_boundary_cross_rate_per_year(macro, agent.region);
        double place_rate = macro_carried_block_place_rate_per_year(macro, agent.region, agent.carried) *
                            rng_help_place_rate_factor(&sim->cfg, macro, agent.region, agent.carried);
        double local_wait_rate = 0.24;
        if (sim->cfg.rng_help >= 100 && at_stronghold_snow) {
            move_rate = 0.0;
            local_wait_rate = 0.0;
            if (place_rate <= 0.0) place_rate = 1.0;
        }
        double total = move_rate + place_rate + local_wait_rate;
        agent.current_year += (double)sample_exp(&sim->rng, total);
        double pick = (double)rng_unit(&sim->rng) * total;

        if ((pick -= place_rate) <= 0.0) {
            if (at_stronghold_snow) {
                stats->pumpkin_golem_attempts++;
                long double golem_chance = rng_help_bias_chance(&sim->cfg, 0.10L);
                if (rng_unit(&sim->rng) < golem_chance) {
                    (*current_stronghold_golems)++;
                    ReplayGolemPumpkin provenance;
                    replay_golem_pumpkin_init(&provenance, agent.region, agent.resource_id);
                    provenance.pickup_has_coords = pickup_has_coords;
                    provenance.pickup_x = pickup_x;
                    provenance.pickup_y = pickup_y;
                    provenance.pickup_z = pickup_z;
                    provenance.golem_x = macro->portal_x;
                    provenance.golem_y = 64;
                    provenance.golem_z = macro->portal_z;
                    provenance.golem_created_year = agent.current_year;
                    replay_store_stronghold_golem_pumpkin(sim, &provenance, agent.region, 0);
                    stats->stronghold_golems_created++;
                    stats->current_stronghold_golems = *current_stronghold_golems;
                    export_first_snow_golem_if_needed(sim, stats, macro, &agent, true);
                    ledger_add_carrier_outcome(sim, macro, &agent, "carved_pumpkin",
                                               "created_stronghold_snow_golem",
                                               stats->stronghold_golems_created, true,
                                               "pumpkin placement in the stronghold snow region created a snow golem");
                    agent.carried = VB_AIR;
                    if (out_end_year) {
                        *out_end_year = agent.current_year;
                    }
                    return true;
                }
            } else if (at_other_snow) {
                stats->snowy_biome_golem_attempts++;
                long double golem_chance = rng_help_bias_chance(&sim->cfg, 0.10L);
                if (rng_unit(&sim->rng) < golem_chance) {
                    stats->snowy_biome_golems_created++;
                    macro_pool_add(regional_golems, agent.region, 1);
                    ReplayGolemPumpkin provenance;
                    int gx = macro->nodes[agent.region].x;
                    int gz = macro->nodes[agent.region].z;
                    int span = macro_node_span_blocks(macro, agent.region);
                    int margin = span > 64 ? 24 : 4;
                    int radius = span / 2 - margin;
                    if (radius > 0) {
                        gx += rng_range(&sim->rng, -radius, radius);
                        gz += rng_range(&sim->rng, -radius, radius);
                    }
                    replay_golem_pumpkin_init(&provenance, agent.region, agent.resource_id);
                    provenance.pickup_has_coords = pickup_has_coords;
                    provenance.pickup_x = pickup_x;
                    provenance.pickup_y = pickup_y;
                    provenance.pickup_z = pickup_z;
                    provenance.golem_x = gx;
                    provenance.golem_y = 64;
                    provenance.golem_z = gz;
                    provenance.golem_created_year = agent.current_year;
                    replay_store_regional_golem_pumpkin(sim, agent.region, 0, &provenance);
                    stats->regional_golems_alive = macro_pool_total(regional_golems);
                    export_first_snow_golem_if_needed(sim, stats, macro, &agent, false);
                    ledger_add_carrier_outcome(sim, macro, &agent, "carved_pumpkin",
                                               "created_regional_snow_golem",
                                               stats->snowy_biome_golems_created, true,
                                               "pumpkin placement in a snowy biome created a rogue snow golem");
                    agent.carried = VB_AIR;
                    stats->pumpkin_failed_carriers++;
                    if (out_end_year) {
                        *out_end_year = agent.current_year;
                    }
                    return false;
                }
            }
            stats->pumpkin_useless_placements++;
            macro_pool_add(loose_pumpkins, agent.region, 1);
            uint64_t loose_total = macro_pool_total(loose_pumpkins);
            if (loose_total > stats->loose_pumpkin_peak) {
                stats->loose_pumpkin_peak = loose_total;
            }
            if (agent.replay_resource_tracked) {
                ledger_track_loose_resource(sim, REPLAY_RESOURCE_PUMPKIN, agent.resource_id, agent.region);
            }
            ledger_add_carrier_outcome(sim, macro, &agent, "carved_pumpkin",
                                       at_stronghold_snow || at_other_snow
                                           ? "almost_wrong_snow_placement"
                                           : "useless_placement",
                                       stats->pumpkin_useless_placements, false,
                                       at_stronghold_snow || at_other_snow
                                           ? "pumpkin reached snow but did not form the two-snow golem pattern"
                                           : "pumpkin was placed in a non-useful macro region and became loose again");
            agent.carried = VB_AIR;
            stats->pumpkin_failed_carriers++;
            if (out_end_year) {
                *out_end_year = agent.current_year;
            }
            return false;
        }
        if ((pick -= move_rate) <= 0.0) {
            (void)macro_cross_boundary(sim, macro, stats, &agent);
        }
    }

    if (agent.carried != VB_AIR) {
        macro_pool_add(loose_pumpkins, agent.region, 1);
        uint64_t loose_total = macro_pool_total(loose_pumpkins);
        if (loose_total > stats->loose_pumpkin_peak) {
            stats->loose_pumpkin_peak = loose_total;
        }
        if (agent.replay_resource_tracked) {
            ledger_track_loose_resource(sim, REPLAY_RESOURCE_PUMPKIN, agent.resource_id, agent.region);
        }
    }
    stats->pumpkin_failed_carriers++;
    ledger_add_carrier_outcome(sim, macro, &agent, "carved_pumpkin",
                               "wandered_out_without_use", stats->pumpkin_failed_carriers, false,
                               "pumpkin carrier exhausted its simulated wandering window without useful placement");
    if (out_end_year) {
        *out_end_year = agent.current_year;
    }
    return false;
}

static bool hybrid_simulate_tnt_portal_carrier(Sim *sim, const MacroBiomeGraph *macro,
                                               HybridTntStats *stats, uint64_t id,
                                               double start_year, int start_node,
                                               uint64_t resource_id, bool replay_resource_tracked,
                                               MacroNodePool *loose_tnt,
                                               uint32_t *current_staged_tnt,
                                               double *out_end_year)
{
    HybridAgent agent;
    memset(&agent, 0, sizeof(agent));
    agent.id = id;
    agent.resource_id = resource_id;
    agent.region = start_node;
    agent.carried = VB_TNT;
    agent.birth_year = start_year;
    agent.current_year = start_year;
    agent.alive = true;
    agent.replay_resource_tracked = replay_resource_tracked;

    for (int step = 0; step < 1600 && agent.carried != VB_AIR; ++step) {
        bool at_portal_route = agent.region == macro->stronghold_node;
        double portal_rate = at_portal_route ? 0.055 : 0.0;
        double move_rate = macro_boundary_cross_rate_per_year(macro, agent.region);
        double place_rate = macro_carried_block_place_rate_per_year(macro, agent.region, agent.carried);
        double local_wait_rate = 0.24;
        double total = portal_rate + move_rate + place_rate + local_wait_rate;
        agent.current_year += (double)sample_exp(&sim->rng, total);
        double pick = (double)rng_unit(&sim->rng) * total;

        if ((pick -= portal_rate) <= 0.0) {
            ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                                       "entered_end_portal",
                                       stats->tnt_pickups, true,
                                       "TNT carrier wandered into the completed End portal");
            agent.carried = VB_AIR;
            if (out_end_year) {
                *out_end_year = agent.current_year;
            }
            return true;
        }
        if ((pick -= place_rate) <= 0.0) {
            if (at_portal_route && rng_unit(&sim->rng) < 0.16L) {
                (*current_staged_tnt)++;
                stats->current_staged_tnt = *current_staged_tnt;
                stats->tnt_staged++;
            }
            macro_pool_add(loose_tnt, agent.region, 1);
            uint64_t loose_total = macro_pool_total(loose_tnt);
            if (loose_total > stats->loose_tnt_peak) {
                stats->loose_tnt_peak = loose_total;
            }
            if (agent.replay_resource_tracked) {
                ledger_track_loose_resource(sim, REPLAY_RESOURCE_TNT, agent.resource_id, agent.region);
            }
            ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                                       at_portal_route ? "almost_wrong_portal_tnt" : "useless_placement",
                                       stats->useless_placements + 1, false,
                                       at_portal_route
                                           ? "TNT reached the opened stronghold route but was placed before entering the portal"
                                           : "TNT was placed before reaching the opened stronghold route");
            agent.carried = VB_AIR;
            stats->useless_placements++;
            if (out_end_year) {
                *out_end_year = agent.current_year;
            }
            return false;
        }
        if ((pick -= move_rate) <= 0.0) {
            (void)macro_cross_boundary(sim, macro, stats, &agent);
        }
    }

    if (agent.carried != VB_AIR) {
        macro_pool_add(loose_tnt, agent.region, 1);
        uint64_t loose_total = macro_pool_total(loose_tnt);
        if (loose_total > stats->loose_tnt_peak) {
            stats->loose_tnt_peak = loose_total;
        }
        if (agent.replay_resource_tracked) {
            ledger_track_loose_resource(sim, REPLAY_RESOURCE_TNT, agent.resource_id, agent.region);
        }
    }
    stats->failed_carriers++;
    ledger_add_carrier_outcome(sim, macro, &agent, "tnt",
                               "wandered_out_without_end_transfer",
                               stats->failed_carriers, false,
                               "TNT carrier exhausted its simulated post-route wandering window without entering the End");
    if (out_end_year) {
        *out_end_year = agent.current_year;
    }
    return false;
}

static int macro_pick_terrain_source_node(Sim *sim, const MacroBiomeGraph *macro)
{
    for (int attempt = 0; attempt < 64; ++attempt) {
        int node = rng_range(&sim->rng, 0, MACRO_BIOME_COUNT - 1);
        MacroBiomeType type = macro->nodes[node].type;
        if (type != MB_OCEAN && type != MB_CAVE) {
            return node;
        }
    }
    return macro->outpost_node;
}

static bool hybrid_simulate_block_portal_carrier(Sim *sim, const MacroBiomeGraph *macro,
                                                 HybridTntStats *stats, uint64_t id,
                                                 double start_year, int start_node,
                                                 double *out_end_year)
{
    HybridAgent agent;
    memset(&agent, 0, sizeof(agent));
    agent.id = id;
    agent.region = start_node;
    agent.carried = VB_DIRT;
    agent.birth_year = start_year;
    agent.current_year = start_year;
    agent.alive = true;

    for (int step = 0; step < 1600 && agent.carried != VB_AIR; ++step) {
        bool at_portal_route = agent.region == macro->stronghold_node;
        double portal_rate = at_portal_route ? 0.040 : 0.0;
        double move_rate = macro_boundary_cross_rate_per_year(macro, agent.region);
        double place_rate = macro_carried_block_place_rate_per_year(macro, agent.region, agent.carried);
        double local_wait_rate = 0.24;
        double total = portal_rate + move_rate + place_rate + local_wait_rate;
        agent.current_year += (double)sample_exp(&sim->rng, total);
        double pick = (double)rng_unit(&sim->rng) * total;

        if ((pick -= portal_rate) <= 0.0) {
            ledger_add_carrier_outcome(sim, macro, &agent, "ordinary_block",
                                       "entered_end_portal",
                                       stats->failed_carriers + stats->useless_placements + 1, true,
                                       "ordinary carried block reached the completed End portal");
            if (out_end_year) {
                *out_end_year = agent.current_year;
            }
            return true;
        }
        if ((pick -= place_rate) <= 0.0) {
            stats->useless_placements++;
            ledger_add_carrier_outcome(sim, macro, &agent, "ordinary_block",
                                       at_portal_route ? "almost_wrong_portal_block" : "useless_placement",
                                       stats->useless_placements, false,
                                       at_portal_route
                                           ? "ordinary carried block reached the opened stronghold route but was placed before entering the portal"
                                           : "ordinary carried block was placed before reaching the opened stronghold route");
            if (out_end_year) {
                *out_end_year = agent.current_year;
            }
            return false;
        }
        if ((pick -= move_rate) <= 0.0) {
            (void)macro_cross_boundary(sim, macro, stats, &agent);
        }
    }

    stats->failed_carriers++;
    ledger_add_carrier_outcome(sim, macro, &agent, "ordinary_block",
                               "wandered_out_without_end_transfer",
                               stats->failed_carriers, false,
                               "ordinary block carrier exhausted its simulated post-route wandering window without entering the End");
    if (out_end_year) {
        *out_end_year = agent.current_year;
    }
    return false;
}

static bool hybrid_try_create_stronghold_golem_from_pumpkin_pool(Sim *sim,
                                                                 const MacroBiomeGraph *macro,
                                                                 HybridTntStats *stats,
                                                                 MansionSourceSet *outpost_sources,
                                                                 FarFieldResources *far_resources,
                                                                 MacroNodePool *loose_pumpkins,
                                                                 MacroNodePool *regional_golems,
                                                                 uint64_t *carrier_id,
                                                                 double *years,
                                                                 uint32_t *current_stronghold_golems)
{
    uint64_t loose_pumpkin_total = macro_pool_total(loose_pumpkins);
    uint64_t far_pumpkins = far_resources ? far_resources->pumpkins_remaining : 0;
    if (loose_pumpkin_total == 0 && outpost_sources->remaining_tnt <= 0 && far_pumpkins == 0) {
        return false;
    }

    int start_node = macro->outpost_node;
    bool from_outpost = false;
    bool from_new_resource_source = false;
    const char *pickup_source = "loose_repickup";
    uint64_t pickup_pool_count = 1;
    bool pickup_has_coords = false;
    int pickup_x = 0;
    int pickup_y = 64;
    int pickup_z = 0;
    if (loose_pumpkin_total > 0 &&
        (outpost_sources->remaining_tnt <= 0 || rng_unit(&sim->rng) < 0.92L)) {
        start_node = macro_pool_pick(sim, loose_pumpkins);
        uint32_t node_pumpkins = macro_pool_get(loose_pumpkins, start_node);
        if (start_node < 0 || node_pumpkins == 0) {
            return false;
        }
        pickup_pool_count = node_pumpkins;
        *years += hybrid_wait_for_pumpkin_pickup_calibrated(sim, macro, stats,
                                                            PICKUP_CAL_LOOSE_PUMPKIN, start_node,
                                                            node_pumpkins, 1);
        macro_pool_sub(loose_pumpkins, start_node, 1);
        stats->loose_pumpkin_repicks++;
        *years += (double)sample_exp(&sim->rng, ((double)loose_pumpkin_total + 1.0) / 42.0);
    } else if (outpost_sources->remaining_tnt > 0 &&
               (far_pumpkins == 0 || rng_unit(&sim->rng) < 0.40L)) {
        int source_index = mansion_sources_pick(sim, outpost_sources);
        if (source_index < 0) {
            return false;
        }
        MansionTntSource *source = &outpost_sources->items[source_index];
        start_node = source->node;
        pickup_has_coords = source->has_coords;
        pickup_x = source->x;
        pickup_y = source->y;
        pickup_z = source->z;
        source->visited = true;
        from_new_resource_source = true;
        pickup_source = "pillager_outpost_scarecrow";
        pickup_pool_count = (uint64_t)source->remaining_tnt;
        *years += hybrid_wait_for_pumpkin_pickup_calibrated(sim, macro, stats,
                                                            PICKUP_CAL_OUTPOST_LOCAL, start_node,
                                                            (uint64_t)source->remaining_tnt, 1);
        source->remaining_tnt--;
        outpost_sources->remaining_tnt--;
        from_outpost = true;
        stats->outpost_pumpkin_pickups++;
    } else {
        start_node = far_resources_pick_pumpkin_node(sim, far_resources);
        if (start_node < 0) {
            return false;
        }
        int far_idx = macro_far_index(start_node);
        from_new_resource_source = true;
        pickup_source = "far_world_pillager_outpost_scarecrow";
        pickup_pool_count = far_resources->pumpkins_by_far_node[far_idx];
        *years += hybrid_wait_for_pumpkin_pickup_calibrated(sim, macro, stats,
                                                            PICKUP_CAL_OUTPOST_WORLD, start_node,
                                                            far_resources->pumpkins_by_far_node[far_idx],
                                                            far_resources->outposts_by_far_node[far_idx]);
        far_resources->pumpkins_by_far_node[far_idx]--;
        far_resources->pumpkins_remaining--;
        from_outpost = true;
        stats->far_outpost_pumpkin_pickups++;
    }

    stats->pumpkin_pickups++;
    bool capture_pickup = ledger_should_capture_ordinal(stats->pumpkin_pickups);
    bool story_tracked = false;
    uint64_t resource_id = ledger_begin_resource_pickup(sim, REPLAY_RESOURCE_PUMPKIN,
                                                        start_node, pickup_pool_count,
                                                        from_new_resource_source, capture_pickup,
                                                        &story_tracked);
    if (stats->pumpkin_pickups == 1 && pickup_has_coords &&
        !major_event_exists(sim, "first_carved_pumpkin_picked_up")) {
        char note[NOTE_LEN];
        snprintf(note, sizeof(note), "resource_id=%" PRIu64 "; carrier=%" PRIu64 "; source=%s; node=%d",
                 resource_id, *carrier_id, pickup_source, start_node);
        ledger_add_major_event_coords(sim, "first_carved_pumpkin_picked_up",
                                      "First carved pumpkin picked up",
                                      (long double)*years,
                                      pickup_x, pickup_y, pickup_z, start_node, note);
    }
    ledger_add_resource_pickup(sim, macro, ledger_resource_kind_name(REPLAY_RESOURCE_PUMPKIN),
                               resource_id, *carrier_id, stats->pumpkin_pickups,
                               start_node, *years, pickup_source, story_tracked);
    if (capture_pickup) {
        ledger_add_counter_keyframe(sim, "pumpkin_pickup", *years, stats, NULL, 0, DRAGON_MAX_HEALTH);
    }
    export_first_pumpkin_pickup_if_needed(sim, stats, start_node);
    double pumpkin_end_year = *years;
    bool created = hybrid_simulate_stronghold_pumpkin_carrier(sim, macro, stats, *carrier_id,
                                                              *years, start_node,
                                                              resource_id, story_tracked, from_outpost,
                                                              pickup_has_coords,
                                                              pickup_x, pickup_y, pickup_z,
                                                              loose_pumpkins,
                                                              regional_golems,
                                                              current_stronghold_golems,
                                                              &pumpkin_end_year);
    *years = pumpkin_end_year;
    (*carrier_id)++;
    return created;
}

/* End combat and Overworld pumpkin logistics are concurrent processes. Keep
   advancing the supply chain while End golems are alive, without allowing
   logistics events to crowd every combat event out of the queue. */
static bool should_advance_end_golem_logistics(Sim *sim,
                                               uint64_t end_snow_golems,
                                               uint32_t current_stronghold_golems)
{
    if (current_stronghold_golems > 0) {
        return false;
    }
    return end_snow_golems == 0 ||
           rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.16L);
}

static int run_world_only_mode(Sim *sim)
{
    MacroBiomeGraph macro;
    macro_generate_graph(&macro, &sim->cfg, sim->cfg.seed ^ UINT64_C(0x71d7b33f4a2c90e1));
    MansionSourceSet mansion_sources;
    generate_mansion_sources(&macro, sim->cfg.seed ^ UINT64_C(0x36f2d8a4c7ab0195), &mansion_sources);
    MansionSourceSet outpost_sources;
    generate_outpost_pumpkin_sources(&macro, sim->cfg.seed ^ UINT64_C(0xf03a18bb7c628d45), &outpost_sources);
    FarFieldResources far_resources = generate_far_field_resources(&sim->cfg, &macro, sim->cfg.seed);
    ledger_add_world_manifest(sim, &macro, &mansion_sources, &outpost_sources, &far_resources);
    if (!sim->cfg.export_world_svg) {
        sim->cfg.export_world_svg = true;
    }
    write_macro_world_svg(sim, &macro, &mansion_sources, &outpost_sources);
    printf("\n=== MCMacro macro world ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("macro biome nodes:          %d\n", MACRO_BIOME_COUNT);
    printf("far-world nodes:            %d\n", MACRO_FAR_NODE_COUNT);
    print_macro_scale_summary(&macro);
    printf("mansion biome node:         %s_%d\n", macro_biome_name(macro.nodes[macro.mansion_node].type), macro.mansion_node);
    printf("stronghold biome node:      %s_%d\n", macro_biome_name(macro.nodes[macro.stronghold_node].type), macro.stronghold_node);
    printf("mansion->stronghold range:  %.0f blocks\n", macro_node_distance(&macro, macro.mansion_node, macro.stronghold_node));
    printf("woodland mansion source nodes: %d\n", mansion_sources.count);
    printf("initial mansion TNT:        %d\n", mansion_sources.remaining_tnt);
    printf("pillager outpost source nodes: %d\n", outpost_sources.count);
    printf("initial outpost pumpkins:   %d\n", outpost_sources.remaining_tnt);
    printf("structure scale:            %s\n", sim->cfg.realistic_structure_scale ? "far-node outside world enabled" : "explicit graph only");
    printf("effective world radius:     %" PRIu64 " blocks\n", sim->cfg.world_radius);
    printf("world outposts:             %" PRIu64 "\n", far_resources.outposts);
    printf("world pumpkins:             %" PRIu64 "\n", far_resources.pumpkins_remaining);
    printf("world mansions:             %" PRIu64 "\n", far_resources.mansions);
    printf("world mansion TNT:          %" PRIu64 "\n", far_resources.mansion_tnt_remaining);
    write_replay_ledger(sim);
    return 0;
}

static int run_hybrid_pumpkin_mode(Sim *sim)
{
    double real_start = wall_seconds_now();
    HybridStats hstats;
    memset(&hstats, 0, sizeof(hstats));

    LocalGrid outpost_before;
    bool outpost_nbt_loaded = load_structure_nbt_grid("../Resources/pillager_outpost/feature_targets.nbt",
                                                      "MCMacro Hybrid Outpost Targets Before Pickup",
                                                      "minecraft:plains",
                                                      &outpost_before);
    if (!outpost_nbt_loaded) {
        outpost_before = grid_create(3, 6, 7, "MCMacro Hybrid Outpost Targets Before Pickup", "minecraft:plains");
        build_outpost_targets_arena(&outpost_before, false);
    }
    grid_add_entity(&outpost_before, VE_ENDERMAN, 1.5, 1.0, 3.5, 40);
    export_grid_if_enabled(sim, &outpost_before, "hybrid_01_outpost_feature_targets_before.schem");
    grid_free(&outpost_before);

    uint64_t max_carriers = sim->cfg.hybrid_max_carriers;
    double year = 0.0;
    bool stopped_by_runtime = false;
    for (uint64_t carrier = 1; carrier <= max_carriers; ++carrier) {
        if ((carrier & UINT64_C(0x3fff)) == 0 && runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        hstats.aggregate_pickup_attempts += (uint64_t)sample_geometric_rare(&sim->rng, 0.0007L);
        year += (double)sample_exp(&sim->rng, 1.0 / 12000.0);
        hstats.carriers_created++;

        LocalGrid success_grid;
        memset(&success_grid, 0, sizeof(success_grid));
        HybridAgent winner;
        memset(&winner, 0, sizeof(winner));
        if (hybrid_simulate_carrier(sim, &hstats, carrier, year, &winner, &success_grid)) {
            hstats.success = true;
            hstats.winner = winner;
            hstats.simulated_years = winner.current_year;

            LocalGrid outpost_after;
            if (!load_structure_nbt_grid("../Resources/pillager_outpost/feature_targets.nbt",
                                         "MCMacro Hybrid Outpost Targets Pumpkin Removed",
                                         "minecraft:plains",
                                         &outpost_after)) {
                outpost_after = grid_create(3, 6, 7, "MCMacro Hybrid Outpost Targets Pumpkin Removed", "minecraft:plains");
                build_outpost_targets_arena(&outpost_after, false);
            }
            grid_remove_blocks(&outpost_after, VB_CARVED_PUMPKIN, UINT32_MAX);
            grid_add_entity(&outpost_after, VE_ENDERMAN, 1.5, 1.0, 3.5, 40);
            export_grid_if_enabled(sim, &outpost_after, "hybrid_02_outpost_feature_targets_after_pickup.schem");
            grid_free(&outpost_after);

            export_grid_if_enabled(sim, &success_grid, "hybrid_03_snow_golem_created.schem");
            grid_free(&success_grid);
            break;
        }
    }
    if (!hstats.success) {
        hstats.simulated_years = year;
    }
    hstats.real_seconds = wall_seconds_now() - real_start;

    printf("\n=== MCMacro hybrid pumpkin logistics ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("mode:                       region graph + tracked pumpkin carriers\n");
    printf("resource source:            %s\n",
           outpost_nbt_loaded
               ? "Resources/pillager_outpost/feature_targets.nbt loaded directly"
               : "distilled pillager outpost scarecrow arena; compressed NBT inflate not linked");
    printf("simulated years:            %.6f\n", hstats.simulated_years);
    printf("real compute time:          %.6f seconds\n", hstats.real_seconds);
    printf("aggregate pickup attempts:  %" PRIu64 "\n", hstats.aggregate_pickup_attempts);
    printf("tracked carriers created:   %" PRIu64 " / %" PRIu64 "\n", hstats.carriers_created, max_carriers);
    printf("failed carriers:            %" PRIu64 "\n", hstats.failed_carriers);
    printf("carrier deaths:             %" PRIu64 "\n", hstats.carrier_deaths);
    printf("useless placements:         %" PRIu64 "\n", hstats.useless_placements);
    printf("region moves:               %" PRIu64 "\n", hstats.region_moves);
    printf("snowfield entries:          %" PRIu64 "\n", hstats.snowfield_entries);
    printf("snowfield placement tries:  %" PRIu64 "\n", hstats.snowfield_place_attempts);
    printf("voxel pattern checks:       %" PRIu64 "\n", hstats.valid_pattern_checks);
    printf("snow golems created:        %" PRIu64 "\n", hstats.golems_created);
    printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
    if (sim->cfg.export_schem) {
        printf("schematic directory:        %s\n", sim->cfg.schem_dir);
    }

    if (hstats.success) {
        printf("\nwinning carrier provenance:\n");
        printf("  Enderman id:              %" PRIu64 "\n", hstats.winner.id);
        printf("  travel years:             %.6f\n", hstats.winner.current_year - hstats.winner.birth_year);
        printf("  regions traversed:        %d\n", hstats.winner.moves);
        printf("  path:                     ");
        for (int i = 0; i < hstats.winner.path_len; ++i) {
            if (i) {
                printf(" -> ");
            }
            printf("%s", hybrid_region_name(hstats.winner.path[i]));
        }
        printf("\n");
        return 0;
    }

    if (stopped_by_runtime) {
        printf("\nstopped by --runtime-seconds %.3f before a snow golem was created.\n", sim->cfg.runtime_seconds);
    } else {
        printf("\nno snow golem created before carrier cap; increase --hybrid-carriers or inspect rates.\n");
    }
    return 1;
}

static int run_hybrid_tnt_mode(Sim *sim)
{
    double real_start = wall_seconds_now();
    HybridTntStats tstats;
    memset(&tstats, 0, sizeof(tstats));
    MacroBiomeGraph macro;
    macro_generate_graph(&macro, &sim->cfg, sim->cfg.seed ^ UINT64_C(0x71d7b33f4a2c90e1));

    LocalGrid room_before;
    bool mansion_nbt_loaded = load_structure_nbt_grid("../Resources/woodland_mansion/1x2_s2.nbt",
                                                      "MCMacro Hybrid Mansion TNT Room Before Pickup",
                                                      "minecraft:dark_forest",
                                                      &room_before);
    if (!mansion_nbt_loaded) {
        room_before = grid_create(7, 8, 15, "MCMacro Hybrid Mansion TNT Room Before Pickup", "minecraft:dark_forest");
        build_mansion_tnt_room(&room_before, MANSION_TNT_PER_ROOM);
    }
    grid_add_entity(&room_before, VE_ENDERMAN, 3.5, 1.0, 5.5, 40);
    export_grid_if_enabled(sim, &room_before, "hybrid_tnt_01_mansion_room_before.schem");
    grid_free(&room_before);

    LocalGrid staging = grid_create(21, 8, 21, "MCMacro Hybrid Stronghold TNT Staging", "minecraft:dripstone_caves");
    build_stronghold_staging_grid(&staging);
    MacroNodePool *loose_tnt = macro_pool_create();
    MacroNodePool *regional_golems = macro_pool_create();
    uint32_t current_staged_tnt = 0;
    uint32_t current_stronghold_golems = 0;
    HybridRouteStats route_probe;
    memset(&route_probe, 0, sizeof(route_probe));
    MansionSourceSet mansion_sources;
    generate_mansion_sources(&macro, sim->cfg.seed ^ UINT64_C(0x36f2d8a4c7ab0195), &mansion_sources);
    MansionSourceSet outpost_sources_for_map;
    generate_outpost_pumpkin_sources(&macro, sim->cfg.seed ^ UINT64_C(0xf03a18bb7c628d45), &outpost_sources_for_map);
    write_macro_world_svg(sim, &macro, &mansion_sources, &outpost_sources_for_map);

    uint64_t max_carriers = sim->cfg.hybrid_max_carriers;
    uint64_t target = sim->cfg.hybrid_tnt_target;
    uint64_t carrier_id = 1;
    double year = 0.0;
    bool stopped_by_runtime = false;

    while (carrier_id <= max_carriers && current_staged_tnt < target) {
        if ((carrier_id & UINT64_C(0x3fff)) == 0 && runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        macro_tick_regional_snow_golems(sim, &macro, &tstats, regional_golems, loose_tnt,
                                        &current_staged_tnt, &current_stronghold_golems);
        stronghold_maybe_creeper_or_tnt_blast(sim, &macro, &tstats, &route_probe, loose_tnt, &current_staged_tnt,
                                              &current_stronghold_golems, year);
        uint64_t loose_total = macro_pool_total(loose_tnt);
        if (loose_total == 0 && mansion_sources.remaining_tnt <= 0) {
            break;
        }
        bool use_loose = loose_total > 0 &&
                         (mansion_sources.remaining_tnt <= 0 || rng_unit(&sim->rng) < 0.96L);
        int start_node = macro.mansion_node;
        bool from_mansion = !use_loose;
        bool from_new_resource_source = false;
        const char *pickup_source = "loose_repickup";
        uint64_t pickup_pool_count = 1;
        uint64_t forced_resource_id = 0;
        bool forced_story_tracked = false;
        bool pickup_has_coords = false;
        int pickup_x = 0;
        int pickup_y = 64;
        int pickup_z = 0;
        if (use_loose) {
            start_node = macro_pool_pick(sim, loose_tnt);
            uint32_t node_tnt = macro_pool_get(loose_tnt, start_node);
            pickup_pool_count = node_tnt;
            year += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tstats,
                                                          PICKUP_CAL_LOOSE_TNT, start_node,
                                                          node_tnt, 1);
            if (start_node == macro.stronghold_node && current_staged_tnt > 0 && node_tnt > 0) {
                long double staged_share = (long double)current_staged_tnt / (long double)node_tnt;
                if (rng_unit(&sim->rng) < staged_share) {
                    current_staged_tnt--;
                    tstats.current_staged_tnt = current_staged_tnt;
                    tstats.staged_tnt_repicked++;
                    pickup_source = "staged_stronghold_tnt_repickup";
                    forced_resource_id = ledger_take_staged_tnt_resource(sim);
                    forced_story_tracked = forced_resource_id != 0;
                }
            }
            macro_pool_sub(loose_tnt, start_node, 1);
            tstats.loose_tnt_repicks++;
            year += (double)sample_exp(&sim->rng, ((double)loose_total + 1.0) / 50.0);
        } else {
            int source_index = mansion_sources_pick(sim, &mansion_sources);
            if (source_index < 0) {
                continue;
            }
            MansionTntSource *source = &mansion_sources.items[source_index];
            start_node = source->node;
            pickup_has_coords = source->has_coords;
            pickup_x = source->x;
            pickup_y = source->y;
            pickup_z = source->z;
            from_new_resource_source = true;
            pickup_source = "woodland_mansion_tnt_room";
            pickup_pool_count = (uint64_t)source->remaining_tnt;
            if (!source->visited) {
                tstats.mansion_rooms_examined++;
                source->visited = true;
            }
            year += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tstats,
                                                          PICKUP_CAL_MANSION_LOCAL, start_node,
                                                          (uint64_t)source->remaining_tnt, 1);
            source->remaining_tnt--;
            mansion_sources.remaining_tnt--;
            tstats.aggregate_room_entry_attempts += (uint64_t)sample_geometric_rare(&sim->rng, 0.00018L);
            tstats.mansion_tnt_pickups++;
        }

        tstats.tnt_pickups++;
        bool capture_pickup = ledger_should_capture_ordinal(tstats.tnt_pickups);
        bool story_tracked = false;
        uint64_t resource_id = forced_resource_id ? forced_resource_id :
            ledger_begin_resource_pickup(sim, REPLAY_RESOURCE_TNT,
                                         start_node, pickup_pool_count,
                                         from_new_resource_source, capture_pickup,
                                         &story_tracked);
        story_tracked = story_tracked || forced_story_tracked;
        if (tstats.tnt_pickups == 1 && pickup_has_coords &&
            !major_event_exists(sim, "first_tnt_picked_up")) {
            char note[NOTE_LEN];
            snprintf(note, sizeof(note), "resource_id=%" PRIu64 "; carrier=%" PRIu64 "; source=%s; node=%d",
                     resource_id, carrier_id, pickup_source, start_node);
            ledger_add_major_event_coords(sim, "first_tnt_picked_up",
                                          "First TNT picked up",
                                          (long double)year,
                                          pickup_x, pickup_y, pickup_z, start_node, note);
        }
        ledger_add_resource_pickup(sim, &macro, ledger_resource_kind_name(REPLAY_RESOURCE_TNT),
                                   resource_id, carrier_id, tstats.tnt_pickups,
                                   start_node, year, pickup_source, story_tracked);
        if (capture_pickup) {
            ledger_add_counter_keyframe(sim, "tnt_pickup", year, &tstats, &route_probe, 0, DRAGON_MAX_HEALTH);
        }
        export_first_tnt_pickup_if_needed(sim, &tstats, start_node);
        HybridAgent success;
        memset(&success, 0, sizeof(success));
        if (hybrid_simulate_tnt_carrier(sim, &macro, &tstats, carrier_id, year, start_node,
                                        resource_id, story_tracked, from_mansion,
                                        loose_tnt, &current_staged_tnt, &success, &staging)) {
            tstats.last_success = success;
            year = success.current_year;
        }
        stronghold_maybe_creeper_or_tnt_blast(sim, &macro, &tstats, &route_probe, loose_tnt, &current_staged_tnt,
                                              &current_stronghold_golems, year);
        carrier_id++;
    }

    tstats.success = tstats.tnt_staged >= target;
    tstats.simulated_years = year;

    LocalGrid room_after;
    if (!load_structure_nbt_grid("../Resources/woodland_mansion/1x2_s2.nbt",
                                 "MCMacro Hybrid Mansion TNT Room After Pickup",
                                 "minecraft:dark_forest",
                                 &room_after)) {
        room_after = grid_create(7, 8, 15, "MCMacro Hybrid Mansion TNT Room After Pickup", "minecraft:dark_forest");
        build_mansion_tnt_room(&room_after, MANSION_TNT_PER_ROOM);
    }
    grid_remove_blocks(&room_after, VB_TNT, UINT32_MAX);
    grid_add_entity(&room_after, VE_ENDERMAN, 3.5, 1.0, 5.5, 40);
    export_grid_if_enabled(sim, &room_after, "hybrid_tnt_02_mansion_room_after.schem");
    grid_free(&room_after);
    export_grid_if_enabled(sim, &staging, "hybrid_tnt_03_stronghold_staging.schem");
    grid_free(&staging);

    tstats.real_seconds = wall_seconds_now() - real_start;

    printf("\n=== MCMacro hybrid TNT logistics ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("mode:                       mansion TNT room -> macro biome random walk -> stronghold staging arena\n");
    printf("resource source:            %s\n",
           mansion_nbt_loaded
               ? "Resources/woodland_mansion/1x2_s2.nbt loaded directly"
               : "distilled woodland mansion TNT room; compressed NBT inflate not linked");
    printf("macro biome nodes:          %d\n", MACRO_BIOME_COUNT);
    printf("far-world nodes:            %d\n", MACRO_FAR_NODE_COUNT);
    print_macro_scale_summary(&macro);
    printf("mansion biome node:         %s_%d\n", macro_biome_name(macro.nodes[macro.mansion_node].type), macro.mansion_node);
    printf("stronghold biome node:      %s_%d\n", macro_biome_name(macro.nodes[macro.stronghold_node].type), macro.stronghold_node);
    printf("mansion->stronghold range:  %.0f blocks\n", macro_node_distance(&macro, macro.mansion_node, macro.stronghold_node));
    printf("woodland mansion sources:   %d\n", mansion_sources.count);
    printf("initial mansion TNT:        %d\n", mansion_sources.count * MANSION_TNT_PER_ROOM);
    printf("simulated years:            %.6f\n", tstats.simulated_years);
    printf("real compute time:          %.6f seconds\n", tstats.real_seconds);
    printf("mansion rooms examined:     %" PRIu64 "\n", tstats.mansion_rooms_examined);
    printf("aggregate room entries:     %" PRIu64 "\n", tstats.aggregate_room_entry_attempts);
    printf("tracked TNT pickups:        %" PRIu64 " / %" PRIu64 "\n", tstats.tnt_pickups, max_carriers);
    printf("mansion TNT pickups:        %" PRIu64 "\n", tstats.mansion_tnt_pickups);
    printf("loose TNT re-pickups:       %" PRIu64 "\n", tstats.loose_tnt_repicks);
    printf("TNT pickup wait years:      %.6Le\n", tstats.tnt_pickup_wait_years);
    printf("TNT calibrated mean:        %.6Le\n", tstats.tnt_pickup_mean_wait_years);
    printf("failed carriers:            %" PRIu64 "\n", tstats.failed_carriers);
    printf("carrier deaths:             %" PRIu64 "\n", tstats.carrier_deaths);
    printf("useless placements:         %" PRIu64 "\n", tstats.useless_placements);
    printf("loose TNT peak:             %" PRIu64 "\n", tstats.loose_tnt_peak);
    printf("loose TNT trigger checks:   %" PRIu64 "\n", tstats.loose_tnt_trigger_checks);
    printf("loose TNT triggered:        %" PRIu64 "\n", tstats.loose_tnt_triggered);
    printf("loose TNT destroyed:        %" PRIu64 "\n", tstats.loose_tnt_destroyed);
    printf("current staged TNT:         %" PRIu64 "\n", tstats.current_staged_tnt);
    printf("staged TNT re-picked:       %" PRIu64 "\n", tstats.staged_tnt_repicked);
    printf("route creeper blasts:       %" PRIu64 "\n", tstats.route_creeper_blasts);
    printf("route TNT chain blasts:     %" PRIu64 "\n", tstats.route_tnt_chain_blasts);
    printf("route blast schematics:     %" PRIu64 "\n", tstats.stronghold_blast_schematics);
    printf("route segments opened:      %" PRIu64 " / 3\n", route_probe.route_segments_opened);
    printf("region moves:               %" PRIu64 "\n", tstats.region_moves);
    printf("macro boundary crossings:   %" PRIu64 "\n", tstats.macro_boundary_crossings);
    printf("compressed local strolls:   %.3Le\n", tstats.compressed_local_strolls);
    printf("staging entries:            %" PRIu64 "\n", tstats.staging_entries);
    printf("staging placement tries:    %" PRIu64 "\n", tstats.staging_place_attempts);
    printf("useful staging placements:  %" PRIu64 "\n", tstats.useful_staging_placements);
    printf("TNT useful placements:      %" PRIu64 "\n", tstats.tnt_staged);
    printf("TNT staged now:             %u / %" PRIu64 "\n", current_staged_tnt, target);
    printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
    if (sim->cfg.export_schem) {
        printf("schematic directory:        %s\n", sim->cfg.schem_dir);
    }

    if (tstats.success) {
        printf("\nlast useful TNT carrier provenance:\n");
        printf("  Enderman id:              %" PRIu64 "\n", tstats.last_success.id);
        printf("  travel years:             %.6f\n", tstats.last_success.current_year - tstats.last_success.birth_year);
        printf("  regions traversed:        %d\n", tstats.last_success.moves);
        printf("  path:                     ");
        for (int i = 0; i < tstats.last_success.path_len; ++i) {
            if (i) {
                printf(" -> ");
            }
            print_hybrid_path_node(&macro, tstats.last_success.path[i]);
        }
        printf("\n");
        macro_pool_free(loose_tnt);
        macro_pool_free(regional_golems);
        grid_free(&staging);
        macro_free_graph(&macro);
        return 0;
    }

    if (stopped_by_runtime) {
        printf("\nstopped by --runtime-seconds %.3f before enough TNT was staged.\n", sim->cfg.runtime_seconds);
    } else {
        printf("\nnot enough TNT staged before carrier cap; increase --hybrid-carriers or inspect rates.\n");
    }
    macro_pool_free(loose_tnt);
    macro_pool_free(regional_golems);
    grid_free(&staging);
    macro_free_graph(&macro);
    return 1;
}

static int run_hybrid_chain_mode(Sim *sim)
{
    double real_start = wall_seconds_now();
    double years = 0.0;
    bool stopped_by_runtime = false;

    HybridStats pumpkin;
    memset(&pumpkin, 0, sizeof(pumpkin));

    HybridTntStats tnt;
    memset(&tnt, 0, sizeof(tnt));
    MacroBiomeGraph macro;
    macro_generate_graph(&macro, &sim->cfg, sim->cfg.seed ^ UINT64_C(0x71d7b33f4a2c90e1));
    LocalGrid staging = grid_create(21, 8, 21, "MCMacro Chain Stronghold TNT Staging", "minecraft:dripstone_caves");
    build_stronghold_staging_grid(&staging);
    MacroNodePool *loose_tnt = macro_pool_create();
    MacroNodePool *loose_pumpkins = macro_pool_create();
    MacroNodePool *regional_golems = macro_pool_create();
    uint32_t current_staged_tnt = 0;
    uint32_t current_stronghold_golems = 0;
    HybridRouteStats route;
    memset(&route, 0, sizeof(route));
    MansionSourceSet mansion_sources;
    generate_mansion_sources(&macro, sim->cfg.seed ^ UINT64_C(0x36f2d8a4c7ab0195), &mansion_sources);
    MansionSourceSet outpost_sources;
    generate_outpost_pumpkin_sources(&macro, sim->cfg.seed ^ UINT64_C(0xf03a18bb7c628d45), &outpost_sources);
    FarFieldResources far_resources = generate_far_field_resources(&sim->cfg, &macro, sim->cfg.seed);
    ledger_add_world_manifest(sim, &macro, &mansion_sources, &outpost_sources, &far_resources);
    LocalGrid nbt_probe;
    bool outpost_nbt_loaded = load_structure_nbt_grid("../Resources/pillager_outpost/feature_targets.nbt",
                                                      "MCMacro Outpost NBT Probe",
                                                      "minecraft:plains",
                                                      &nbt_probe);
    if (outpost_nbt_loaded) {
        grid_free(&nbt_probe);
    }
    bool mansion_nbt_loaded = load_structure_nbt_grid("../Resources/woodland_mansion/1x2_s2.nbt",
                                                      "MCMacro Mansion NBT Probe",
                                                      "minecraft:dark_forest",
                                                      &nbt_probe);
    if (mansion_nbt_loaded) {
        grid_free(&nbt_probe);
    }
    write_macro_world_svg(sim, &macro, &mansion_sources, &outpost_sources);
    uint64_t carrier_id = 1;
    while (route.route_segments_opened < 3) {
        compact_carrier_window(&tnt, &carrier_id, sim->cfg.hybrid_max_carriers);
        if (runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        macro_tick_regional_snow_golems(sim, &macro, &tnt, regional_golems, loose_tnt,
                                        &current_staged_tnt, &current_stronghold_golems);
        stronghold_maybe_creeper_or_tnt_blast(sim, &macro, &tnt, &route, loose_tnt, &current_staged_tnt,
                                              &current_stronghold_golems, years);
        if (route.route_segments_opened >= 3) {
            break;
        }
        uint64_t loose_total = macro_pool_total(loose_tnt);
        uint64_t loose_pumpkin_total = macro_pool_total(loose_pumpkins);
        bool pumpkins_available = loose_pumpkin_total > 0 || outpost_sources.remaining_tnt > 0 || far_resources.pumpkins_remaining > 0;
        bool tnt_available = loose_total > 0 || mansion_sources.remaining_tnt > 0 || far_resources.mansion_tnt_remaining > 0;
        if (!pumpkins_available && !tnt_available && current_stronghold_golems == 0) {
            break;
        }
        bool run_pumpkin = pumpkins_available &&
                           (!tnt_available ||
                            rng_unit(&sim->rng) < (current_stronghold_golems == 0
                                ? 0.58L
                                : (loose_total > 0 ? 0.30L : 0.46L)));
        if (run_pumpkin) {
            (void)hybrid_try_create_stronghold_golem_from_pumpkin_pool(sim, &macro, &tnt,
                                                                       &outpost_sources, &far_resources,
                                                                       loose_pumpkins,
                                                                       regional_golems,
                                                                       &carrier_id, &years,
                                                                       &current_stronghold_golems);
            continue;
        }
        if (!tnt_available) {
            carrier_id++;
            continue;
        }
        bool use_loose = loose_total > 0 &&
                         (mansion_sources.remaining_tnt + (int)(far_resources.mansion_tnt_remaining > 0 ? 1 : 0) <= 0 ||
                          rng_unit(&sim->rng) < 0.96L);
        int start_node = macro.mansion_node;
        bool from_mansion = !use_loose;
        bool from_new_resource_source = false;
        const char *pickup_source = "loose_repickup";
        uint64_t pickup_pool_count = 1;
        uint64_t forced_resource_id = 0;
        bool forced_story_tracked = false;
        bool pickup_has_coords = false;
        int pickup_x = 0;
        int pickup_y = 64;
        int pickup_z = 0;
        if (use_loose) {
            start_node = macro_pool_pick(sim, loose_tnt);
            uint32_t node_tnt = macro_pool_get(loose_tnt, start_node);
            pickup_pool_count = node_tnt;
            years += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tnt,
                                                           PICKUP_CAL_LOOSE_TNT, start_node,
                                                           node_tnt, 1);
            if (start_node == macro.stronghold_node && current_staged_tnt > 0 && node_tnt > 0) {
                long double staged_share = (long double)current_staged_tnt / (long double)node_tnt;
                if (rng_unit(&sim->rng) < staged_share) {
                    current_staged_tnt--;
                    tnt.current_staged_tnt = current_staged_tnt;
                    tnt.staged_tnt_repicked++;
                    pickup_source = "staged_stronghold_tnt_repickup";
                    forced_resource_id = ledger_take_staged_tnt_resource(sim);
                    forced_story_tracked = forced_resource_id != 0;
                }
            }
            macro_pool_sub(loose_tnt, start_node, 1);
            tnt.loose_tnt_repicks++;
            years += (double)sample_exp(&sim->rng, ((double)loose_total + 1.0) / 50.0);
        } else if (mansion_sources.remaining_tnt > 0 &&
                   (far_resources.mansion_tnt_remaining == 0 || rng_unit(&sim->rng) < 0.42L)) {
            int source_index = mansion_sources_pick(sim, &mansion_sources);
            if (source_index < 0) {
                continue;
            }
            MansionTntSource *source = &mansion_sources.items[source_index];
            start_node = source->node;
            pickup_has_coords = source->has_coords;
            pickup_x = source->x;
            pickup_y = source->y;
            pickup_z = source->z;
            from_new_resource_source = true;
            pickup_source = "woodland_mansion_tnt_room";
            pickup_pool_count = (uint64_t)source->remaining_tnt;
            if (!source->visited) {
                tnt.mansion_rooms_examined++;
                source->visited = true;
            }
            years += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tnt,
                                                           PICKUP_CAL_MANSION_LOCAL, start_node,
                                                           (uint64_t)source->remaining_tnt, 1);
            source->remaining_tnt--;
            mansion_sources.remaining_tnt--;
            tnt.aggregate_room_entry_attempts += (uint64_t)sample_geometric_rare(&sim->rng, 0.00018L);
            tnt.mansion_tnt_pickups++;
        } else {
            if (far_resources.mansion_tnt_remaining == 0) {
                continue;
            }
            start_node = far_resources_pick_tnt_node(sim, &far_resources);
            if (start_node < 0) {
                continue;
            }
            int far_idx = macro_far_index(start_node);
            from_new_resource_source = true;
            pickup_source = "far_world_woodland_mansion_tnt_room";
            pickup_pool_count = far_resources.mansion_tnt_by_far_node[far_idx];
            years += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tnt,
                                                           PICKUP_CAL_MANSION_WORLD, start_node,
                                                           far_resources.mansion_tnt_by_far_node[far_idx],
                                                           far_resources.mansions_by_far_node[far_idx]);
            far_resources.mansion_tnt_by_far_node[far_idx]--;
            far_resources.mansion_tnt_remaining--;
            from_mansion = true;
            tnt.far_mansion_tnt_pickups++;
        }

        tnt.tnt_pickups++;
        bool capture_pickup = ledger_should_capture_ordinal(tnt.tnt_pickups);
        bool story_tracked = false;
        uint64_t resource_id = forced_resource_id ? forced_resource_id :
            ledger_begin_resource_pickup(sim, REPLAY_RESOURCE_TNT,
                                         start_node, pickup_pool_count,
                                         from_new_resource_source, capture_pickup,
                                         &story_tracked);
        story_tracked = story_tracked || forced_story_tracked;
        if (tnt.tnt_pickups == 1 && pickup_has_coords &&
            !major_event_exists(sim, "first_tnt_picked_up")) {
            char note[NOTE_LEN];
            snprintf(note, sizeof(note), "resource_id=%" PRIu64 "; carrier=%" PRIu64 "; source=%s; node=%d",
                     resource_id, carrier_id, pickup_source, start_node);
            ledger_add_major_event_coords(sim, "first_tnt_picked_up",
                                          "First TNT picked up",
                                          (long double)years,
                                          pickup_x, pickup_y, pickup_z, start_node, note);
        }
        ledger_add_resource_pickup(sim, &macro, ledger_resource_kind_name(REPLAY_RESOURCE_TNT),
                                   resource_id, carrier_id, tnt.tnt_pickups,
                                   start_node, years, pickup_source, story_tracked);
        if (capture_pickup) {
            ledger_add_counter_keyframe(sim, "tnt_pickup", years, &tnt, &route, 0, DRAGON_MAX_HEALTH);
        }
        export_first_tnt_pickup_if_needed(sim, &tnt, start_node);
        HybridAgent success;
        memset(&success, 0, sizeof(success));
        if (hybrid_simulate_tnt_carrier(sim, &macro, &tnt, carrier_id, years, start_node,
                                        resource_id, story_tracked, from_mansion,
                                        loose_tnt, &current_staged_tnt, &success, &staging)) {
            tnt.last_success = success;
            years = success.current_year;
        }
        stronghold_maybe_creeper_or_tnt_blast(sim, &macro, &tnt, &route, loose_tnt, &current_staged_tnt,
                                              &current_stronghold_golems, years);
        carrier_id++;
    }
    tnt.success = route.route_segments_opened >= 3;
    if (tnt.success) {
        sim->stats.years = (long double)years;
        replay_add(sim, EVT_TNT_HAULED, LOC_STRONGHOLD, replay_actor_u64(tnt.last_success.id),
                   (int)current_staged_tnt, (int)tnt.useless_placements,
                   "stronghold route opened while TNT logistics and snow-golem hostile encounters ran in one loop");
    }
    if (sim->cfg.export_schem && current_staged_tnt > 0) {
        export_grid_if_enabled(sim, &staging, "chain_02_tnt_staged.schem");
    }
    grid_free(&staging);

    if (!tnt.success) {
        double failure_real_seconds = wall_seconds_now() - real_start;
        printf("\n=== MCMacro unified hybrid chain ===\n");
        printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
        printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
        printf("stopped at:                 TNT logistics\n");
        printf("stop reason:                %s\n", stopped_by_runtime ? "real-time cap" : "resource exhaustion");
        printf("special first-golem gate:   disabled\n");
        printf("simulated years:            %.6f\n", years);
        printf("real compute time:          %.6f seconds\n", failure_real_seconds);
        printf("macro traversal:            %d generated biome nodes; structures attach to distant biome nodes\n", MACRO_BIOME_COUNT);
        printf("far-world nodes:            %d\n", MACRO_FAR_NODE_COUNT);
        print_macro_scale_summary(&macro);
        printf("mansion biome node:         %s_%d\n", macro_biome_name(macro.nodes[macro.mansion_node].type), macro.mansion_node);
        printf("stronghold biome node:      %s_%d\n", macro_biome_name(macro.nodes[macro.stronghold_node].type), macro.stronghold_node);
        printf("mansion->stronghold range:  %.0f blocks\n", macro_node_distance(&macro, macro.mansion_node, macro.stronghold_node));
        printf("woodland mansion source nodes: %d\n", mansion_sources.count);
        printf("initial mansion TNT:        %d\n", mansion_sources.remaining_tnt);
        printf("pillager outpost source nodes: %d\n", outpost_sources.count);
        printf("initial outpost pumpkins:   %d\n", outpost_sources.remaining_tnt);
        printf("structure scale:            %s\n", sim->cfg.realistic_structure_scale ? "far-node outside world enabled" : "explicit graph only");
        printf("effective world radius:     %" PRIu64 " blocks\n", sim->cfg.world_radius);
        printf("world outposts:             %" PRIu64 "\n", far_resources.outposts);
        printf("world pumpkins left:        %" PRIu64 "\n", far_resources.pumpkins_remaining);
        printf("world mansions:             %" PRIu64 "\n", far_resources.mansions);
        printf("world mansion TNT left:     %" PRIu64 "\n", far_resources.mansion_tnt_remaining);
        printf("snowy placement golem odds: 10%% in stronghold and other snowy biomes\n");
        printf("stronghold pumpkin pickups: %" PRIu64 "\n", tnt.pumpkin_pickups);
        printf("outpost pumpkin pickups:    %" PRIu64 "\n", tnt.outpost_pumpkin_pickups);
        printf("loose pumpkin re-pickups:   %" PRIu64 "\n", tnt.loose_pumpkin_repicks);
        printf("pumpkin competition samples:%" PRIu64 "\n", tnt.pumpkin_pickup_competition_samples);
        printf("non-pumpkin pickups skipped:%.3Le\n", tnt.compressed_non_pumpkin_pickups);
        printf("pumpkin pickup wait years:  %.6Le\n", tnt.pumpkin_pickup_wait_years);
        printf("pumpkin calibrated mean:    %.6Le\n", tnt.pumpkin_pickup_mean_wait_years);
        printf("avg years / pumpkin pickup: %.6Lf\n",
               tnt.pumpkin_pickups ? tnt.pumpkin_pickup_wait_years / (long double)tnt.pumpkin_pickups : 0.0L);
        printf("pumpkin failed carriers:    %" PRIu64 "\n", tnt.pumpkin_failed_carriers);
        printf("pumpkin useless placements: %" PRIu64 "\n", tnt.pumpkin_useless_placements);
        printf("snowy biome golem attempts:%" PRIu64 "\n", tnt.snowy_biome_golem_attempts);
        printf("snowy biome golems created:%" PRIu64 "\n", tnt.snowy_biome_golems_created);
        printf("regional golems alive:     %" PRIu64 "\n", tnt.regional_golems_alive);
        printf("regional golem moves:      %" PRIu64 "\n", tnt.regional_golem_moves);
        printf("regional golem encounters: %" PRIu64 "\n", tnt.regional_golem_hostile_encounters);
        printf("regional golems killed:    %" PRIu64 "\n", tnt.regional_golems_killed);
        printf("regional golem TNT triggers:%" PRIu64 "\n", tnt.regional_golem_tnt_triggers);
        printf("rogue fire TNT triggers:   %" PRIu64 "\n", tnt.rogue_fire_tnt_triggers);
        printf("stronghold golem attempts:  %" PRIu64 "\n", tnt.pumpkin_golem_attempts);
        printf("stronghold golems created:  %" PRIu64 "\n", tnt.stronghold_golems_created);
        printf("stronghold golems consumed: %" PRIu64 "\n", tnt.stronghold_golems_consumed);
        printf("stronghold golems alive:    %u\n", current_stronghold_golems);
        printf("loose pumpkin peak:         %" PRIu64 "\n", tnt.loose_pumpkin_peak);
        printf("tracked TNT pickups:        %" PRIu64 "\n", tnt.tnt_pickups);
        printf("mansion TNT pickups:        %" PRIu64 "\n", tnt.mansion_tnt_pickups);
        printf("world mansion TNT pickups:  %" PRIu64 "\n", tnt.far_mansion_tnt_pickups);
        printf("loose TNT re-pickups:       %" PRIu64 "\n", tnt.loose_tnt_repicks);
        printf("TNT competition samples:    %" PRIu64 "\n", tnt.tnt_pickup_competition_samples);
        printf("non-TNT pickups skipped:    %.3Le\n", tnt.compressed_non_tnt_pickups);
        printf("TNT pickup wait years:      %.6Le\n", tnt.tnt_pickup_wait_years);
        printf("TNT calibrated mean:        %.6Le\n", tnt.tnt_pickup_mean_wait_years);
        printf("avg years / TNT pickup:     %.6Lf\n",
               tnt.tnt_pickups ? tnt.tnt_pickup_wait_years / (long double)tnt.tnt_pickups : 0.0L);
        printf("failed TNT carriers:        %" PRIu64 "\n", tnt.failed_carriers);
        printf("TNT carrier deaths:         %" PRIu64 "\n", tnt.carrier_deaths);
        printf("carrier cap compactions:    %" PRIu64 "\n", tnt.carrier_cap_compactions);
        printf("carrier ids recycled:       %" PRIu64 "\n", tnt.carrier_ids_recycled);
        printf("TNT useless placements:     %" PRIu64 "\n", tnt.useless_placements);
        printf("loose TNT peak:             %" PRIu64 "\n", tnt.loose_tnt_peak);
        printf("loose TNT trigger checks:   %" PRIu64 "\n", tnt.loose_tnt_trigger_checks);
        printf("loose TNT triggered:        %" PRIu64 "\n", tnt.loose_tnt_triggered);
        printf("loose TNT destroyed:        %" PRIu64 "\n", tnt.loose_tnt_destroyed);
        printf("current staged TNT:         %" PRIu64 "\n", tnt.current_staged_tnt);
        printf("staged TNT re-picked:       %" PRIu64 "\n", tnt.staged_tnt_repicked);
        printf("route creeper blasts:       %" PRIu64 "\n", tnt.route_creeper_blasts);
        printf("route TNT chain blasts:     %" PRIu64 "\n", tnt.route_tnt_chain_blasts);
        printf("route blast schematics:     %" PRIu64 "\n", tnt.stronghold_blast_schematics);
        printf("macro biome moves:          %" PRIu64 "\n", tnt.region_moves);
        printf("macro boundary crossings:   %" PRIu64 "\n", tnt.macro_boundary_crossings);
        printf("compressed local strolls:   %.3Le\n", tnt.compressed_local_strolls);
        printf("staging entries:            %" PRIu64 "\n", tnt.staging_entries);
        printf("TNT useful placements:      %" PRIu64 "\n", tnt.tnt_staged);
        printf("TNT staged now:             %u\n", current_staged_tnt);
        printf("route hostile encounters:   %" PRIu64 "\n", route.ignition_attempts);
        printf("route segments opened:      %" PRIu64 " / 3\n", route.route_segments_opened);
        printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
        print_major_event_table(sim);
        printf("replay ledger:              %s\n", sim->cfg.replay_jsonl_path);
        if (sim->cfg.export_schem) {
            printf("schematic directory:        %s\n", sim->cfg.schem_dir);
        }
        sim->stats.years = (long double)years;
        write_replay(sim);
        return 1;
    }

    LocalGrid route_after;
    route_after = grid_create(21, 8, 21, "MCMacro Hybrid Stronghold Route After Integrated Explosions", "minecraft:dripstone_caves");
    build_stronghold_route_grid(&route_after, (int)route.route_segments_opened, current_staged_tnt > 25 ? 25 : (int)current_staged_tnt);
    sim->stats.years = (long double)years;
    replay_add(sim, EVT_ROUTE_SEGMENT_OPENED, LOC_PORTAL_ROOM, 0,
               (int)route.route_segments_opened, (int)route.tnt_consumed,
               route.route_segments_opened >= 3
                   ? "TNT explosions opened all stronghold route segments to the completed portal room"
                   : "TNT explosions failed to open every stronghold route segment before staged TNT was exhausted");
    ledger_add_counter_keyframe(sim, "stronghold_route", years, &tnt, &route, 0, DRAGON_MAX_HEALTH);
    if (sim->cfg.export_schem) {
        export_grid_if_enabled(sim, &route_after, "chain_03_stronghold_route_opened.schem");
    }
    grid_free(&route_after);
    if (route.route_segments_opened < 3) {
        printf("\n=== MCMacro unified hybrid chain ===\n");
        printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
        printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
        printf("stopped at:                 stronghold route explosions\n");
        printf("route segments opened:      %" PRIu64 " / 3\n", route.route_segments_opened);
        sim->stats.years = (long double)years;
        print_major_event_table(sim);
        write_replay(sim);
        return 1;
    }

    years += (double)sample_exp(&sim->rng, 1.0 / 4500000.0);
    int portal_transfers = rng_range(&sim->rng, 3, 9);
    sim->stats.years = (long double)years;
    replay_add(sim, EVT_ENTER_END, LOC_END, 0, portal_transfers, 0,
               "mobs and carried resources crossed the naturally completed End portal after the route opened");
    ledger_add_major_event(sim, &macro, "life_entered_end",
                           "Life entered the End",
                           (long double)years, macro.stronghold_node,
                           "mobs and carried resources crossed the completed portal");
    ledger_add_counter_keyframe(sim, "enter_end", years, &tnt, &route, 0, DRAGON_MAX_HEALTH);
    int tnt_in_end = 0;

    int crystals = 0;
    uint64_t end_blocks_placed = 0;
    int dragon_health = DRAGON_MAX_HEALTH;
    uint64_t dragon_damage_events = 0;
    uint64_t tnt_detonated = 0;
    uint64_t end_delivery_carriers = 0;
    uint64_t tnt_delivered_after_route = 0;
    double tnt_end_delivery_attempt_years = 0.0;
    double tnt_end_delivery_success_years = 0.0;
    int end_tnt_staged = 0;
    uint64_t end_tnt_staging_attempts = 0;
    uint64_t end_tnt_useful_staging = 0;
    uint64_t end_tnt_useless_staging = 0;
    uint64_t aggregate_block_delivery_batches = 0;
    HybridIgnitionStats end_ignition;
    memset(&end_ignition, 0, sizeof(end_ignition));
    bool exported_end_ignition = false;
    bool exported_end_miss = false;
    bool exported_dragon_hit = false;
    bool exported_direct_creeper_hit = false;
    uint64_t end_block_carriers = 0;
    uint64_t end_blocks_available = 0;
    uint64_t end_blocks_useful = 0;
    uint64_t end_blocks_clutter = 0;
    double end_block_delivery_years = 0.0;
    uint64_t end_snow_golems = 0;
    ReplayGolemPumpkin *end_golem_pumpkins = (ReplayGolemPumpkin *)calloc(
        REPLAY_TRACKED_RESOURCE_CAP, sizeof(*end_golem_pumpkins));
    if (!end_golem_pumpkins) {
        fprintf(stderr, "failed to allocate End golem replay provenance\n");
        return 2;
    }
    uint32_t end_golem_pumpkin_count = 0;
    uint64_t end_skeletons = 0;
    uint64_t end_creepers = 0;
    uint64_t end_snow_golems_transferred = 0;
    uint64_t end_snow_golem_transfer_failures = 0;
    uint64_t end_skeletons_transferred = 0;
    uint64_t end_skeleton_transfer_failures = 0;
    uint64_t end_skeletons_killed = 0;
    uint64_t end_creepers_transferred = 0;
    uint64_t end_creepers_detonated = 0;
    uint64_t end_mob_transfer_attempts = 0;
    int end_platform_egress_required = sim->cfg.rng_help >= 100 ? 1 : rng_range(&sim->rng, 1, 3);
    int end_platform_egress_opened = 0;
    uint64_t end_platform_breach_attempts = 0;
    uint64_t end_platform_breach_blasts = 0;
    double end_platform_breach_years = 0.0;
    bool end_platform_egress_open = false;
    uint64_t crystal_attempts = 0;
    uint64_t crystal_failures = 0;
    uint64_t crystal_snowball_attempts = 0;
    uint64_t crystal_snowball_hits = 0;
    uint64_t crystal_skeleton_attempts = 0;
    uint64_t crystal_skeleton_hits = 0;
    uint64_t crystal_golems_consumed = 0;
    uint64_t dragon_golems_consumed = 0;
    int crystal_block_req[CRYSTAL_COUNT];
    int crystal_route_progress[CRYSTAL_COUNT];
    bool crystal_route_ready[CRYSTAL_COUNT];
    memset(crystal_route_progress, 0, sizeof(crystal_route_progress));
    memset(crystal_route_ready, 0, sizeof(crystal_route_ready));
    for (int i = 0; i < CRYSTAL_COUNT; ++i) {
        crystal_block_req[i] = rng_range(&sim->rng, 28, 58);
    }
    while (end_platform_egress_opened < end_platform_egress_required) {
        if (runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        end_platform_breach_attempts++;
        end_mob_transfer_attempts += 2;
        double breach_dt = (double)sample_exp(&sim->rng,
            rng_help_fraction(&sim->cfg) >= 1.0 ? 1.0 / 1000.0 : 1.0 / 6200000.0);
        years += breach_dt;
        end_platform_breach_years += breach_dt;
        long double useful_blast_p = rng_help_bias_chance(&sim->cfg, 0.31L);
        if (rng_unit(&sim->rng) < useful_blast_p) {
            end_platform_egress_opened++;
            end_platform_breach_blasts++;
            sim->stats.explosions++;
            sim->stats.years = (long double)years;
            replay_add(sim, EVT_ROUTE_SEGMENT_OPENED, LOC_END, 0,
                       end_platform_egress_opened, end_platform_egress_required,
                       "an End-side snow golem/hostile-mob explosion opened part of the buried arrival-platform exit");
            ledger_add_counter_keyframe(sim, "end_platform_egress_blast", years, &tnt, &route, crystals, dragon_health);
        } else if (ledger_should_capture_failure(sim, end_platform_breach_attempts)) {
            ledger_add_counter_keyframe(sim, "end_platform_egress_failed", years, &tnt, &route, crystals, dragon_health);
        }
    }
    end_platform_egress_open = end_platform_egress_opened >= end_platform_egress_required;
    if (end_platform_egress_open) {
        replay_add(sim, EVT_ROUTE_SEGMENT_OPENED, LOC_END, 0,
                   end_platform_egress_opened, end_platform_breach_blasts,
                   "the End arrival platform now has a traversable blast-opened path out to the island");
        ledger_add_major_event_coords(sim, "end_platform_egress_opened",
                                      "End platform egress opened",
                                      (long double)years, 100, 50, 0, -1,
                                      "buried End arrival platform was opened by local explosions");
        ledger_add_counter_keyframe(sim, "end_platform_egress_open", years, &tnt, &route, crystals, dragon_health);
    }
    if (sim->cfg.abstract_endgame && end_platform_egress_open) {
        for (; crystals < CRYSTAL_COUNT; ++crystals) {
            uint64_t blocks = (uint64_t)rng_range(&sim->rng, 42, 90);
            end_blocks_placed += blocks;
            years += (double)sample_exp(&sim->rng, 1.0 / 22000000.0);
            years += (double)sample_exp(&sim->rng, 1.0 / 18000000.0);
            sim->stats.years = (long double)years;
            replay_add(sim, EVT_CRYSTAL_DESTROYED, LOC_END_TOWER, 0, crystals + 1, (int)blocks,
                       "abstract End placeholder destroyed one End crystal");
        }
    } else if (end_platform_egress_open) {
        while (dragon_health > 0) {
            compact_carrier_window(&tnt, &carrier_id, sim->cfg.hybrid_max_carriers);
            if (runtime_seconds_expired(sim, real_start)) {
                stopped_by_runtime = true;
                break;
            }
            macro_advance_regional_snow_golems_during_end(
                sim, &macro, &tnt, regional_golems, loose_tnt,
                &current_staged_tnt, &current_stronghold_golems);
            if (end_snow_golems > 0 && current_stronghold_golems > 0 &&
                rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.18L)) {
                end_mob_transfer_attempts++;
                ReplayGolemPumpkin transferred_golem;
                memset(&transferred_golem, 0, sizeof(transferred_golem));
                bool has_transferred_golem = replay_take_stronghold_golem_pumpkin(
                    sim, current_stronghold_golems, &transferred_golem);
                current_stronghold_golems--;
                tnt.current_stronghold_golems = current_stronghold_golems;
                years += (double)sample_exp(&sim->rng, 1.0 / 4200000.0);
                if (rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.46L)) {
                    end_snow_golems++;
                    end_snow_golems_transferred++;
                    if (has_transferred_golem) {
                        replay_store_end_golem_pumpkin(
                            end_golem_pumpkins, &end_golem_pumpkin_count, &transferred_golem);
                        ledger_add_end_golem_resource_event(
                            sim, years, "golem_entered_end", &transferred_golem,
                            macro.stronghold_node, 100, 50, 0,
                            (int)end_snow_golems_transferred, (int)end_snow_golems,
                            "this pumpkin became a snow golem that wandered through the End portal");
                    }
                    ledger_add_end_golem_transfer_event(
                        sim, years, end_snow_golems_transferred, macro.stronghold_node,
                        has_transferred_golem ? transferred_golem.pumpkin_id : 0,
                        end_snow_golems);
                } else {
                    end_snow_golem_transfer_failures++;
                }
                carrier_id++;
                continue;
            }

            if (crystals < CRYSTAL_COUNT) {
                int req = crystal_block_req[crystals];
                if (crystal_route_ready[crystals] && end_snow_golems > 0 &&
                    (end_skeletons == 0 || rng_unit(&sim->rng) < 0.55L)) {
                    crystal_attempts++;
                    crystal_snowball_attempts++;
                    ReplayGolemPumpkin crystal_golem;
                    memset(&crystal_golem, 0, sizeof(crystal_golem));
                    bool has_crystal_golem = replay_select_end_golem_pumpkin(
                        sim, end_golem_pumpkins, end_golem_pumpkin_count,
                        end_snow_golems, &crystal_golem);
                    years += (double)sample_exp(&sim->rng, 1.0 / 9000000.0);

                    /* A golem fires at a hostile Enderman; the snowball can cross
                       the crystal hitbox and destroy it without a skeleton. */
                    bool hostile_target = rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.92L);
                    bool firing_lane = hostile_target &&
                        rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.08L);
                    bool crystal_hit = firing_lane &&
                        rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.30L);
                    long double golem_death_p = rng_help_golem_death_probability(
                        &sim->cfg, crystal_hit ? 0.95L : 0.02L, false);
                    bool golem_lost = rng_unit(&sim->rng) < golem_death_p;
                    if (golem_lost) {
                        if (has_crystal_golem) {
                            replay_remove_end_golem_pumpkin(
                                end_golem_pumpkins, &end_golem_pumpkin_count,
                                crystal_golem.pumpkin_id);
                        }
                        end_snow_golems--;
                        crystal_golems_consumed++;
                    }

                    if (crystal_hit) {
                        crystal_snowball_hits++;
                        crystals++;
                        int cx = 0;
                        int cy = 0;
                        int cz = 0;
                        end_crystal_approx_coords(crystals - 1, &cx, &cy, &cz);
                        export_end_crystal_tower_if_enabled(sim, crystals - 1, req, req,
                                                            true, false, "snowball_destroyed");
                        replay_add(sim, EVT_CRYSTAL_DESTROYED, LOC_END_TOWER, 0, crystals, req,
                                   "a snow golem fired at an Enderman and its snowball crossed an End crystal");
                        char crystal_note[NOTE_LEN];
                        snprintf(crystal_note, sizeof(crystal_note),
                                 "crystal=%d/%d; route_blocks=%d; direct snowball interception; hostile target=Enderman",
                                 crystals, CRYSTAL_COUNT, req);
                        ledger_add_major_event_coords(sim, "end_crystal_destroyed",
                                                      crystals == 1 ? "First End crystal destroyed" :
                                                      crystals == CRYSTAL_COUNT ? "All End crystals destroyed" :
                                                      "End crystal destroyed",
                                                      (long double)years, cx, cy, cz, -1,
                                                      crystal_note);
                        if (has_crystal_golem) {
                            ledger_add_end_golem_resource_event(
                                sim, years, "golem_destroyed_end_crystal", &crystal_golem,
                                macro.stronghold_node, cx, cy, cz, crystals, CRYSTAL_COUNT - crystals,
                                "this pumpkin became the snow golem whose snowball directly destroyed an End crystal");
                        }
                        ledger_add_counter_keyframe(sim, "crystal_destroyed", years, &tnt, &route, crystals, dragon_health);
                    } else {
                        crystal_failures++;
                        if (ledger_should_capture_failure(sim, crystal_failures)) {
                            ledger_add_counter_keyframe(sim, "crystal_snowball_failed", years, &tnt, &route, crystals, dragon_health);
                        }
                    }
                    continue;
                }
                if (crystal_route_ready[crystals] && end_snow_golems > 0 && end_skeletons > 0) {
                    crystal_attempts++;
                    crystal_skeleton_attempts++;
                    ReplayGolemPumpkin crystal_golem;
                    memset(&crystal_golem, 0, sizeof(crystal_golem));
                    bool has_crystal_golem = replay_select_end_golem_pumpkin(
                        sim, end_golem_pumpkins, end_golem_pumpkin_count,
                        end_snow_golems, &crystal_golem);
                    years += (double)sample_exp(&sim->rng, 1.0 / 14000000.0);
                    bool skeleton_survives = rng_unit(&sim->rng) <
                        rng_help_bias_chance(&sim->cfg, 0.82L);
                    if (!skeleton_survives && end_skeletons > 0) {
                        end_skeletons--;
                        end_skeletons_killed++;
                    }
                    bool projectile_lineup = rng_unit(&sim->rng) <
                        rng_help_bias_chance(&sim->cfg, 0.34L);
                    bool crystal_hit = projectile_lineup && rng_unit(&sim->rng) <
                        rng_help_bias_chance(&sim->cfg, 0.58L);
                    long double golem_death_p = rng_help_golem_death_probability(
                        &sim->cfg, 0.95L, false);
                    bool golem_lost = rng_unit(&sim->rng) < golem_death_p;
                    if (golem_lost) {
                        if (has_crystal_golem) {
                            replay_remove_end_golem_pumpkin(
                                end_golem_pumpkins, &end_golem_pumpkin_count,
                                crystal_golem.pumpkin_id);
                        }
                        end_snow_golems--;
                        crystal_golems_consumed++;
                    }
                    if (crystal_hit) {
                        crystal_skeleton_hits++;
                        crystals++;
                        int cx = 0;
                        int cy = 0;
                        int cz = 0;
                        end_crystal_approx_coords(crystals - 1, &cx, &cy, &cz);
                        export_end_crystal_tower_if_enabled(sim, crystals - 1, req, req,
                                                            true, true, "skeleton_destroyed");
                        replay_add(sim, EVT_CRYSTAL_DESTROYED, LOC_END_TOWER, 0, crystals, req,
                                   "a transported snow golem provoked a skeleton shot that destroyed an End crystal");
                        char crystal_note[NOTE_LEN];
                        snprintf(crystal_note, sizeof(crystal_note),
                                 "crystal=%d/%d; route_blocks=%d; golem/skeleton projectile chain",
                                 crystals, CRYSTAL_COUNT, req);
                        ledger_add_major_event_coords(sim, "end_crystal_destroyed",
                                                      crystals == 1 ? "First End crystal destroyed" :
                                                      crystals == CRYSTAL_COUNT ? "All End crystals destroyed" :
                                                      "End crystal destroyed",
                                                      (long double)years, cx, cy, cz, -1,
                                                      crystal_note);
                        if (has_crystal_golem) {
                            ledger_add_end_golem_resource_event(
                                sim, years, "golem_destroyed_end_crystal", &crystal_golem,
                                macro.stronghold_node, cx, cy, cz, crystals, CRYSTAL_COUNT - crystals,
                                "this pumpkin became the snow golem whose skeleton encounter destroyed an End crystal");
                        }
                        ledger_add_counter_keyframe(sim, "crystal_destroyed", years, &tnt, &route, crystals, dragon_health);
                    } else {
                        crystal_failures++;
                        if (ledger_should_capture_failure(sim, crystal_failures)) {
                            ledger_add_counter_keyframe(sim, "crystal_shot_failed", years, &tnt, &route, crystals, dragon_health);
                        }
                    }
                    continue;
                }

                if (!crystal_route_ready[crystals]) {
                    aggregate_block_delivery_batches++;
                    int missing = req - crystal_route_progress[crystals];
                    int batch = missing > 12 ? 12 : missing;
                    if (batch < 3) {
                        batch = 3;
                    }
                    uint64_t equivalent_carriers = 0;
                    int useful_in_batch = 0;
                    int clutter_in_batch = 0;
                    for (int i = 0; i < batch; ++i) {
                        uint64_t attempts = (uint64_t)sample_geometric_rare(&sim->rng, 0.24L);
                        if (attempts == 0) {
                            attempts = 1;
                        }
                        equivalent_carriers += attempts;
                        clutter_in_batch += (int)(attempts - 1);
                        useful_in_batch++;
                    }
                    end_block_carriers += equivalent_carriers;
                    end_blocks_available += equivalent_carriers;
                    end_blocks_placed += equivalent_carriers;
                    end_blocks_useful += (uint64_t)useful_in_batch;
                    end_blocks_clutter += (uint64_t)clutter_in_batch;
                    crystal_route_progress[crystals] += useful_in_batch;
                    double block_dt = (double)sample_exp(&sim->rng, (double)batch / 9000000.0);
                    years += block_dt;
                    end_block_delivery_years += block_dt;
                    sim->stats.years = (long double)years;
                    replay_add(sim, EVT_END_BLOCK_DELIVERED, LOC_END, 0,
                               crystal_route_progress[crystals], req,
                               "aggregate Enderman block traffic produced useful and clutter placements for the current crystal route");
                    if (crystal_route_progress[crystals] >= req) {
                        crystal_route_ready[crystals] = true;
                        int cx = 0;
                        int cy = 0;
                        int cz = 0;
                        end_crystal_approx_coords(crystals, &cx, &cy, &cz);
                        export_end_crystal_tower_if_enabled(sim, crystals, req,
                                                            crystal_route_progress[crystals],
                                                            false, true, "route_ready");
                        replay_add(sim, EVT_CRYSTAL_ROUTE_COMPLETED, LOC_END_TOWER, 0, crystals + 1, req,
                                   "aggregate Enderman block placements accumulated enough useful blocks to reach one End crystal");
                        if (crystals == 0) {
                            ledger_add_major_event_coords(sim, "first_end_crystal_reachable",
                                                          "First End crystal reachable",
                                                          (long double)years, cx, cy, cz, -1,
                                                          "Enderman block traffic formed the first usable crystal route");
                        }
                        ledger_add_counter_keyframe(sim, "crystal_route_ready", years, &tnt, &route, crystals, dragon_health);
                    }
                    continue;
                }

                if (should_advance_end_golem_logistics(sim, end_snow_golems,
                                                       current_stronghold_golems)) {
                    uint64_t before_carrier = carrier_id;
                    (void)hybrid_try_create_stronghold_golem_from_pumpkin_pool(sim, &macro, &tnt,
                                                                               &outpost_sources,
                                                                       &far_resources,
                                                                       loose_pumpkins,
                                                                       regional_golems,
                                                                       &carrier_id, &years,
                                                                       &current_stronghold_golems);
                    if (carrier_id != before_carrier) {
                        continue;
                    }
                }

                if (current_stronghold_golems > 0 &&
                    (end_snow_golems == 0 || rng_unit(&sim->rng) <
                     rng_help_bias_chance(&sim->cfg, 0.18L))) {
                    end_mob_transfer_attempts++;
                    ReplayGolemPumpkin transferred_golem;
                    memset(&transferred_golem, 0, sizeof(transferred_golem));
                    bool has_transferred_golem = replay_take_stronghold_golem_pumpkin(
                        sim, current_stronghold_golems, &transferred_golem);
                    current_stronghold_golems--;
                    tnt.current_stronghold_golems = current_stronghold_golems;
                    years += (double)sample_exp(&sim->rng, 1.0 / 4200000.0);
                    if (rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.46L)) {
                        end_snow_golems++;
                        end_snow_golems_transferred++;
                        if (has_transferred_golem) {
                            replay_store_end_golem_pumpkin(
                                end_golem_pumpkins, &end_golem_pumpkin_count, &transferred_golem);
                            ledger_add_end_golem_resource_event(
                                sim, years, "golem_entered_end", &transferred_golem,
                                macro.stronghold_node, 100, 50, 0,
                                (int)end_snow_golems_transferred, (int)end_snow_golems,
                                "this pumpkin became a snow golem that wandered through the End portal");
                        }
                        ledger_add_end_golem_transfer_event(
                            sim, years, end_snow_golems_transferred, macro.stronghold_node,
                            has_transferred_golem ? transferred_golem.pumpkin_id : 0,
                            end_snow_golems);
                    } else {
                        end_snow_golem_transfer_failures++;
                    }
                    carrier_id++;
                    continue;
                }

                if (end_skeletons == 0) {
                    end_mob_transfer_attempts++;
                    years += (double)sample_exp(&sim->rng, 1.0 / 3600000.0);
                    if (rng_unit(&sim->rng) < 0.38L) {
                        end_skeletons++;
                        end_skeletons_transferred++;
                    } else {
                        end_skeleton_transfer_failures++;
                    }
                    carrier_id++;
                    continue;
                }
                break;
            }

            if (end_tnt_staged <= 0) {
                if (should_advance_end_golem_logistics(sim, end_snow_golems,
                                                       current_stronghold_golems)) {
                    uint64_t before_carrier = carrier_id;
                    (void)hybrid_try_create_stronghold_golem_from_pumpkin_pool(sim, &macro, &tnt,
                                                                               &outpost_sources,
                                                                               &far_resources,
                                                                               loose_pumpkins,
                                                                               regional_golems,
                                                                               &carrier_id, &years,
                                                                               &current_stronghold_golems);
                    if (carrier_id != before_carrier) {
                        continue;
                    }
                }

                if (current_stronghold_golems > 0 &&
                    (end_snow_golems == 0 || rng_unit(&sim->rng) <
                     rng_help_bias_chance(&sim->cfg, 0.18L))) {
                    end_mob_transfer_attempts++;
                    ReplayGolemPumpkin transferred_golem;
                    memset(&transferred_golem, 0, sizeof(transferred_golem));
                    bool has_transferred_golem = replay_take_stronghold_golem_pumpkin(
                        sim, current_stronghold_golems, &transferred_golem);
                    current_stronghold_golems--;
                    tnt.current_stronghold_golems = current_stronghold_golems;
                    years += (double)sample_exp(&sim->rng, 1.0 / 4200000.0);
                    if (rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.46L)) {
                        end_snow_golems++;
                        end_snow_golems_transferred++;
                        if (has_transferred_golem) {
                            replay_store_end_golem_pumpkin(
                                end_golem_pumpkins, &end_golem_pumpkin_count, &transferred_golem);
                            ledger_add_end_golem_resource_event(
                                sim, years, "golem_entered_end", &transferred_golem,
                                macro.stronghold_node, 100, 50, 0,
                                (int)end_snow_golems_transferred, (int)end_snow_golems,
                                "this pumpkin became a snow golem that wandered through the End portal");
                        }
                        ledger_add_end_golem_transfer_event(
                            sim, years, end_snow_golems_transferred, macro.stronghold_node,
                            has_transferred_golem ? transferred_golem.pumpkin_id : 0,
                            end_snow_golems);
                    } else {
                        end_snow_golem_transfer_failures++;
                    }
                    carrier_id++;
                    continue;
                }

                if (end_snow_golems > 0 && end_creepers == 0) {
                    end_mob_transfer_attempts++;
                    years += (double)sample_exp(&sim->rng, 1.0 / 3600000.0);
                    if (rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.50L)) {
                        end_creepers++;
                        end_creepers_transferred++;
                    } else {
                        end_skeletons++;
                        end_skeletons_transferred++;
                    }
                    carrier_id++;
                    continue;
                }

                if (end_snow_golems > 0 && end_creepers > 0) {
                    ReplayGolemPumpkin damage_golem;
                    memset(&damage_golem, 0, sizeof(damage_golem));
                    bool has_damage_golem = replay_select_end_golem_pumpkin(
                        sim, end_golem_pumpkins, end_golem_pumpkin_count,
                        end_snow_golems, &damage_golem);
                    LocalGrid creeper_snapshot;
                    memset(&creeper_snapshot, 0, sizeof(creeper_snapshot));
                    LocalIgnitionResult creeper_blast =
                        simulate_end_direct_creeper_dragon_blast(sim, &end_ignition, &creeper_snapshot);
                    years += creeper_blast.simulated_years;
                    if (!creeper_blast.ignited) {
                        carrier_id++;
                        continue;
                    }

                    end_creepers--;
                    end_creepers_detonated++;
                    long double end_golem_death_p =
                        rng_help_golem_death_probability(&sim->cfg, 0.95L, true);
                    if (end_snow_golems > 0 && rng_unit(&sim->rng) < end_golem_death_p) {
                        end_snow_golems--;
                        dragon_golems_consumed++;
                        if (has_damage_golem) {
                            replay_remove_end_golem_pumpkin(
                                end_golem_pumpkins, &end_golem_pumpkin_count,
                                damage_golem.pumpkin_id);
                        }
                    }

                    if (sim->cfg.export_schem && creeper_blast.damage > 0 && !exported_direct_creeper_hit) {
                        export_grid_if_enabled(sim, &creeper_snapshot, "chain_06_end_creeper_dragon_hit.schem");
                        exported_direct_creeper_hit = true;
                    }
                    if (creeper_blast.damage > 0) {
                        dragon_damage_events++;
                        dragon_health -= creeper_blast.damage;
                        if (dragon_health < 0) {
                            dragon_health = 0;
                        }
                        replay_add(sim, EVT_DRAGON_DAMAGE, LOC_END_CENTER, 0,
                                   creeper_blast.damage, dragon_health,
                                   "a creeper provoked by an End snow golem exploded while the dragon was vulnerable");
                        if (has_damage_golem) {
                            ledger_add_end_golem_resource_event(
                                sim, years, "golem_damaged_dragon", &damage_golem,
                                macro.stronghold_node, 0, 80, 0,
                                creeper_blast.damage, dragon_health,
                                "this pumpkin became the End snow golem whose creeper encounter damaged the dragon");
                        }
                        if (dragon_damage_events == 1) {
                            char note[NOTE_LEN];
                            snprintf(note, sizeof(note), "damage=%d; dragon_health=%d; source=creeper",
                                     creeper_blast.damage, dragon_health);
                            ledger_add_major_event_coords(sim, "first_dragon_damage",
                                                          "First dragon damage",
                                                          (long double)years, 0, 80, 0, -1, note);
                        }
                        ledger_add_counter_keyframe(sim, "dragon_creeper_damage", years,
                                                    &tnt, &route, crystals, dragon_health);
                    } else if (ledger_should_capture_failure(sim, end_ignition.wasted_end_detonations +
                                                             end_ignition.misaligned_end_creeper_detonations)) {
                        ledger_add_counter_keyframe(sim, "end_creeper_damage_miss", years,
                                                    &tnt, &route, crystals, dragon_health);
                    }
                    grid_free(&creeper_snapshot);
                    carrier_id++;
                    continue;
                }
            }

            if (end_tnt_staged <= 0 && tnt_in_end <= 0) {
                double tnt_attempt_start_year = years;
                uint64_t loose_total = macro_pool_total(loose_tnt);
                if (loose_total == 0 && current_staged_tnt == 0 && far_resources.mansion_tnt_remaining == 0) {
                    break;
                }
                int start_node = -1;
                bool from_far_tnt = false;
                bool from_new_resource_source = false;
                const char *pickup_source = "loose_repickup";
                uint64_t pickup_pool_count = 1;
                uint64_t forced_resource_id = 0;
                bool forced_story_tracked = false;
                if (loose_total == 0 && current_staged_tnt == 0 && far_resources.mansion_tnt_remaining > 0) {
                    start_node = far_resources_pick_tnt_node(sim, &far_resources);
                    if (start_node < 0) {
                        break;
                    }
                    int far_idx = macro_far_index(start_node);
                    from_new_resource_source = true;
                    pickup_source = "far_world_woodland_mansion_tnt_room";
                    pickup_pool_count = far_resources.mansion_tnt_by_far_node[far_idx];
                    years += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tnt,
                                                                   PICKUP_CAL_MANSION_WORLD, start_node,
                                                                   far_resources.mansion_tnt_by_far_node[far_idx],
                                                                   far_resources.mansions_by_far_node[far_idx]);
                    far_resources.mansion_tnt_by_far_node[far_idx]--;
                    far_resources.mansion_tnt_remaining--;
                    tnt.far_mansion_tnt_pickups++;
                    from_far_tnt = true;
                } else if (current_staged_tnt > 0 && macro_pool_get(loose_tnt, macro.stronghold_node) > 0 &&
                    rng_unit(&sim->rng) < 0.65L) {
                    start_node = macro.stronghold_node;
                    pickup_source = "staged_stronghold_tnt_repickup";
                    pickup_pool_count = macro_pool_get(loose_tnt, start_node);
                    current_staged_tnt--;
                    tnt.current_staged_tnt = current_staged_tnt;
                    tnt.staged_tnt_repicked++;
                    forced_resource_id = ledger_take_staged_tnt_resource(sim);
                    forced_story_tracked = forced_resource_id != 0;
                } else {
                    start_node = macro_pool_pick(sim, loose_tnt);
                    if (start_node >= 0) {
                        pickup_pool_count = macro_pool_get(loose_tnt, start_node);
                    }
                }
                if (start_node < 0) {
                    break;
                }
                if (!from_far_tnt) {
                    uint32_t node_tnt = macro_pool_get(loose_tnt, start_node);
                    if (node_tnt == 0) {
                        break;
                    }
                    years += hybrid_wait_for_tnt_pickup_calibrated(sim, &macro, &tnt,
                                                                   PICKUP_CAL_LOOSE_TNT, start_node,
                                                                   node_tnt, 1);
                    macro_pool_sub(loose_tnt, start_node, 1);
                    tnt.loose_tnt_repicks++;
                }
                tnt.tnt_pickups++;
                bool capture_pickup = ledger_should_capture_ordinal(tnt.tnt_pickups);
                bool story_tracked = false;
                uint64_t resource_id = forced_resource_id ? forced_resource_id :
                    ledger_begin_resource_pickup(sim, REPLAY_RESOURCE_TNT,
                                                start_node, pickup_pool_count,
                                                from_new_resource_source, capture_pickup,
                                                &story_tracked);
                story_tracked = story_tracked || forced_story_tracked;
                ledger_add_resource_pickup(sim, &macro, ledger_resource_kind_name(REPLAY_RESOURCE_TNT),
                                           resource_id, carrier_id, tnt.tnt_pickups,
                                           start_node, years, pickup_source, story_tracked);
                if (capture_pickup) {
                    ledger_add_counter_keyframe(sim, "post_route_tnt_pickup", years, &tnt, &route, crystals, dragon_health);
                }
                end_delivery_carriers++;
                double end_year = years;
                if (hybrid_simulate_tnt_portal_carrier(sim, &macro, &tnt, carrier_id, years,
                                                       start_node, resource_id, story_tracked,
                                                       loose_tnt, &current_staged_tnt,
                                                       &end_year)) {
                    tnt_in_end++;
                    tnt_delivered_after_route++;
                    tnt_end_delivery_success_years += end_year - tnt_attempt_start_year;
                    sim->stats.tnt_delivered_to_end++;
                    replay_add(sim, EVT_TNT_TO_END, LOC_END, replay_actor_u64(carrier_id),
                               tnt_in_end, (int)tnt_delivered_after_route,
                               "a tracked TNT carrier wandered into the completed End portal after the crystals were gone");
                    ledger_add_counter_keyframe(sim, "tnt_entered_end", years, &tnt, &route, crystals, dragon_health);
                }
                tnt_end_delivery_attempt_years += end_year - tnt_attempt_start_year;
                years = end_year;
                carrier_id++;
                continue;
            }

            if (end_tnt_staged <= 0) {
                end_tnt_staging_attempts++;
                years += (double)sample_exp(&sim->rng, 1.0 / 12000000.0);
                int candidate_tnt = tnt_in_end < 3 ? tnt_in_end : rng_range(&sim->rng, 1, 3);
                if (candidate_tnt <= 0) {
                    carrier_id++;
                    continue;
                }
                if (rng_unit(&sim->rng) < 0.11L) {
                    tnt_in_end -= candidate_tnt;
                    end_tnt_staged += candidate_tnt;
                    end_tnt_useful_staging += (uint64_t)candidate_tnt;
                    replay_add(sim, EVT_TNT_TO_END, LOC_END_CENTER, 0, candidate_tnt, end_tnt_staged,
                               "loose TNT in the End was randomly placed into a plausible dragon-fight blast setup");
                    ledger_add_counter_keyframe(sim, "end_tnt_staged", years, &tnt, &route, crystals, dragon_health);
                } else {
                    end_tnt_useless_staging++;
                    replay_add(sim, EVT_TNT_TO_END, LOC_END, 0, candidate_tnt, tnt_in_end,
                               "an End-side TNT placement attempt left the TNT loose or useless for dragon damage");
                    if (ledger_should_capture_failure(sim, end_tnt_useless_staging)) {
                        ledger_add_counter_keyframe(sim, "end_tnt_useless", years, &tnt, &route, crystals, dragon_health);
                    }
                }
                carrier_id++;
                continue;
            }

            if (should_advance_end_golem_logistics(sim, end_snow_golems,
                                                   current_stronghold_golems)) {
                uint64_t before_carrier = carrier_id;
                (void)hybrid_try_create_stronghold_golem_from_pumpkin_pool(sim, &macro, &tnt,
                                                                           &outpost_sources,
                                                                           &far_resources,
                                                                           loose_pumpkins,
                                                                           regional_golems,
                                                                           &carrier_id, &years,
                                                                           &current_stronghold_golems);
                if (carrier_id != before_carrier) {
                    continue;
                }
            }

            if (current_stronghold_golems > 0 &&
                (end_snow_golems == 0 || rng_unit(&sim->rng) <
                 rng_help_bias_chance(&sim->cfg, 0.18L))) {
                end_mob_transfer_attempts++;
                ReplayGolemPumpkin transferred_golem;
                memset(&transferred_golem, 0, sizeof(transferred_golem));
                bool has_transferred_golem = replay_take_stronghold_golem_pumpkin(
                    sim, current_stronghold_golems, &transferred_golem);
                current_stronghold_golems--;
                tnt.current_stronghold_golems = current_stronghold_golems;
                years += (double)sample_exp(&sim->rng, 1.0 / 4200000.0);
                if (rng_unit(&sim->rng) < rng_help_bias_chance(&sim->cfg, 0.46L)) {
                    end_snow_golems++;
                    end_snow_golems_transferred++;
                    if (has_transferred_golem) {
                        replay_store_end_golem_pumpkin(
                            end_golem_pumpkins, &end_golem_pumpkin_count, &transferred_golem);
                        ledger_add_end_golem_resource_event(
                            sim, years, "golem_entered_end", &transferred_golem,
                            macro.stronghold_node, 100, 50, 0,
                            (int)end_snow_golems_transferred, (int)end_snow_golems,
                            "this pumpkin became a snow golem that wandered through the End portal");
                    }
                    ledger_add_end_golem_transfer_event(
                        sim, years, end_snow_golems_transferred, macro.stronghold_node,
                        has_transferred_golem ? transferred_golem.pumpkin_id : 0,
                        end_snow_golems);
                } else {
                    end_snow_golem_transfer_failures++;
                }
                carrier_id++;
                continue;
            }
            if (end_skeletons == 0 || end_creepers == 0) {
                end_mob_transfer_attempts++;
                years += (double)sample_exp(&sim->rng, 1.0 / 3600000.0);
                if (rng_unit(&sim->rng) < 0.50L) {
                    end_skeletons++;
                    end_skeletons_transferred++;
                } else {
                    end_creepers++;
                    end_creepers_transferred++;
                }
                carrier_id++;
                continue;
            }

            if (end_snow_golems == 0 || (end_skeletons == 0 && end_creepers == 0)) {
                break;
            }

            LocalGrid end_snapshot;
            memset(&end_snapshot, 0, sizeof(end_snapshot));
            ReplayGolemPumpkin ignition_golem;
            memset(&ignition_golem, 0, sizeof(ignition_golem));
            bool has_ignition_golem = replay_select_end_golem_pumpkin(
                sim, end_golem_pumpkins, end_golem_pumpkin_count,
                end_snow_golems, &ignition_golem);
            LocalIgnitionResult ignition = simulate_local_tnt_ignition(sim, &end_ignition, true,
                                                                       end_tnt_staged, 0,
                                                                       &end_snapshot);
            years += ignition.simulated_years;
            if (!ignition.ignited) {
                grid_free(&end_snapshot);
                carrier_id++;
                continue;
            }
            bool end_creeper_case = ignition.kind == IGNITION_CREEPER_BLAST;
            long double end_golem_death_p = rng_help_golem_death_probability(&sim->cfg,
                                                                             end_creeper_case ? 0.95L : 0.78L,
                                                                             end_creeper_case);
            if (end_snow_golems > 0 && rng_unit(&sim->rng) < end_golem_death_p) {
                end_snow_golems--;
                dragon_golems_consumed++;
                if (has_ignition_golem) {
                    replay_remove_end_golem_pumpkin(
                        end_golem_pumpkins, &end_golem_pumpkin_count,
                        ignition_golem.pumpkin_id);
                }
            }
            if (ignition.kind == IGNITION_CREEPER_BLAST && end_creepers > 0) {
                end_creepers--;
                end_creepers_detonated++;
            }
            end_tnt_staged -= ignition.tnt_used;
            tnt_detonated += (uint64_t)ignition.tnt_used;
            if (sim->cfg.export_schem && !exported_end_ignition) {
                export_grid_if_enabled(sim, &end_snapshot, "chain_04_end_tnt_ignition.schem");
                exported_end_ignition = true;
            }
            if (ignition.damage > 0) {
                if (sim->cfg.export_schem && !exported_dragon_hit) {
                    export_grid_if_enabled(sim, &end_snapshot, "chain_06_dragon_tnt_hit.schem");
                    exported_dragon_hit = true;
                }
                dragon_damage_events++;
                dragon_health -= ignition.damage;
                if (dragon_health < 0) {
                    dragon_health = 0;
                }
                replay_add(sim, EVT_DRAGON_DAMAGE, LOC_END_CENTER, 0, ignition.damage, dragon_health,
                           "all crystals were gone; a physical TNT ignition damaged the dragon during a vulnerable phase");
                if (has_ignition_golem) {
                    ledger_add_end_golem_resource_event(
                        sim, years, "golem_damaged_dragon", &ignition_golem,
                        macro.stronghold_node, 0, 80, 0, ignition.damage, dragon_health,
                        "this pumpkin became the End snow golem whose hostile encounter ignited TNT that damaged the dragon");
                }
                if (dragon_damage_events == 1) {
                    char note[NOTE_LEN];
                    snprintf(note, sizeof(note), "damage=%d; dragon_health=%d; source=tnt",
                             ignition.damage, dragon_health);
                    ledger_add_major_event_coords(sim, "first_dragon_damage",
                                                  "First dragon damage",
                                                  (long double)years, 0, 80, 0, -1, note);
                }
                ledger_add_counter_keyframe(sim, "dragon_damage", years, &tnt, &route, crystals, dragon_health);
            } else {
                if (sim->cfg.export_schem && !exported_end_miss) {
                    export_grid_if_enabled(sim, &end_snapshot, "chain_05_end_tnt_miss.schem");
                    exported_end_miss = true;
                }
                replay_add(sim, EVT_TNT_TO_END, LOC_END_CENTER, 0, ignition.tnt_used, end_tnt_staged,
                           "TNT ignited in the End, but the dragon was outside the useful blast opportunity");
                if (ledger_should_capture_failure(sim, end_ignition.wasted_end_detonations +
                                                       end_ignition.misaligned_end_creeper_detonations)) {
                    ledger_add_counter_keyframe(sim, "dragon_damage_miss", years, &tnt, &route, crystals, dragon_health);
                }
            }
            grid_free(&end_snapshot);
            carrier_id++;
        }
    }

    while (sim->cfg.abstract_endgame && dragon_health > 0) {
        compact_carrier_window(&tnt, &carrier_id, sim->cfg.hybrid_max_carriers);
        if (runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        if (tnt_in_end <= 0) {
            bool keep_searching = sim->cfg.runtime_seconds > 0.0;
            uint64_t loose_total = macro_pool_total(loose_tnt);
            if (!keep_searching || (loose_total == 0 && current_staged_tnt == 0)) {
                break;
            }

            int start_node = -1;
            const char *pickup_source = "loose_repickup";
            uint64_t pickup_pool_count = 1;
            uint64_t forced_resource_id = 0;
            bool forced_story_tracked = false;
            if (current_staged_tnt > 0 && macro_pool_get(loose_tnt, macro.stronghold_node) > 0 &&
                rng_unit(&sim->rng) < 0.65L) {
                start_node = macro.stronghold_node;
                pickup_source = "staged_stronghold_tnt_repickup";
                pickup_pool_count = macro_pool_get(loose_tnt, start_node);
                current_staged_tnt--;
                tnt.current_staged_tnt = current_staged_tnt;
                tnt.staged_tnt_repicked++;
                forced_resource_id = ledger_take_staged_tnt_resource(sim);
                forced_story_tracked = forced_resource_id != 0;
            } else {
                start_node = macro_pool_pick(sim, loose_tnt);
                if (start_node >= 0) {
                    pickup_pool_count = macro_pool_get(loose_tnt, start_node);
                }
            }
            if (start_node < 0 || macro_pool_get(loose_tnt, start_node) == 0) {
                break;
            }
            macro_pool_sub(loose_tnt, start_node, 1);
            tnt.loose_tnt_repicks++;
            tnt.tnt_pickups++;
            bool capture_pickup = ledger_should_capture_ordinal(tnt.tnt_pickups);
            bool story_tracked = false;
            uint64_t resource_id = forced_resource_id ? forced_resource_id :
                ledger_begin_resource_pickup(sim, REPLAY_RESOURCE_TNT,
                                            start_node, pickup_pool_count,
                                            false, capture_pickup,
                                            &story_tracked);
            story_tracked = story_tracked || forced_story_tracked;
            ledger_add_resource_pickup(sim, &macro, ledger_resource_kind_name(REPLAY_RESOURCE_TNT),
                                       resource_id, carrier_id, tnt.tnt_pickups,
                                       start_node, years, pickup_source, story_tracked);
            if (capture_pickup) {
                ledger_add_counter_keyframe(sim, "post_route_tnt_pickup", years, &tnt, &route, crystals, dragon_health);
            }
            end_delivery_carriers++;
            double end_year = years;
            if (hybrid_simulate_tnt_portal_carrier(sim, &macro, &tnt, carrier_id, years,
                                                   start_node, resource_id, story_tracked,
                                                   loose_tnt, &current_staged_tnt,
                                                   &end_year)) {
                tnt_in_end++;
                tnt_delivered_after_route++;
                sim->stats.tnt_delivered_to_end++;
                replay_add(sim, EVT_TNT_TO_END, LOC_END, replay_actor_u64(carrier_id),
                           tnt_in_end, (int)tnt_delivered_after_route,
                           "after the route opened, a tracked TNT carrier wandered into the completed End portal");
                ledger_add_counter_keyframe(sim, "tnt_entered_end", years, &tnt, &route, crystals, dragon_health);
            }
            years = end_year;
            carrier_id++;
            continue;
        }

        LocalGrid end_snapshot;
        memset(&end_snapshot, 0, sizeof(end_snapshot));
        LocalIgnitionResult ignition = simulate_local_tnt_ignition(sim, &end_ignition, true,
                                                                   tnt_in_end, 0,
                                                                   &end_snapshot);
        years += ignition.simulated_years;
        if (!ignition.ignited) {
            grid_free(&end_snapshot);
            break;
        }
        tnt_in_end -= ignition.tnt_used;
        tnt_detonated += (uint64_t)ignition.tnt_used;
        if (sim->cfg.export_schem && !exported_end_ignition) {
            export_grid_if_enabled(sim, &end_snapshot, "chain_04_end_tnt_ignition.schem");
            exported_end_ignition = true;
        }
        if (ignition.damage > 0) {
            if (sim->cfg.export_schem && !exported_dragon_hit) {
                export_grid_if_enabled(sim, &end_snapshot, "chain_06_dragon_tnt_hit.schem");
                exported_dragon_hit = true;
            }
            dragon_damage_events++;
            dragon_health -= ignition.damage;
            if (dragon_health < 0) {
                dragon_health = 0;
            }
            sim->stats.years = (long double)years;
            replay_add(sim, EVT_DRAGON_DAMAGE, LOC_END_CENTER, 0, ignition.damage, dragon_health,
                       "all crystals were gone; a physical TNT ignition damaged the dragon during a vulnerable phase");
            if (dragon_damage_events == 1) {
                char note[NOTE_LEN];
                snprintf(note, sizeof(note), "damage=%d; dragon_health=%d; source=tnt",
                         ignition.damage, dragon_health);
                ledger_add_major_event_coords(sim, "first_dragon_damage",
                                              "First dragon damage",
                                              (long double)years, 0, 80, 0, -1, note);
            }
            ledger_add_counter_keyframe(sim, "dragon_damage", years, &tnt, &route, crystals, dragon_health);
        } else {
            if (sim->cfg.export_schem && !exported_end_miss) {
                export_grid_if_enabled(sim, &end_snapshot, "chain_05_end_tnt_miss.schem");
                exported_end_miss = true;
            }
            sim->stats.years = (long double)years;
            replay_add(sim, EVT_TNT_TO_END, LOC_END_CENTER, 0, ignition.tnt_used, tnt_in_end,
                       "a physical TNT ignition occurred in the End, but the dragon was outside the blast opportunity");
            if (ledger_should_capture_failure(sim, end_ignition.wasted_end_detonations +
                                                   end_ignition.misaligned_end_creeper_detonations)) {
                ledger_add_counter_keyframe(sim, "dragon_damage_miss", years, &tnt, &route, crystals, dragon_health);
            }
        }
        grid_free(&end_snapshot);
    }
    if (dragon_health <= 0) {
        sim->stats.years = (long double)years;
        replay_add(sim, EVT_DRAGON_DEAD, LOC_END_CENTER, 0, (int)tnt_detonated, (int)dragon_damage_events,
                   "dragon health reached zero after post-crystal TNT damage");
        ledger_add_major_event_coords(sim, "dragon_killed",
                                      "Dragon killed",
                                      (long double)years, 0, 80, 0, -1,
                                      "dragon health reached zero after all crystals were destroyed");
        ledger_add_counter_keyframe(sim, "dragon_dead", years, &tnt, &route, crystals, dragon_health);
    }

    uint64_t loose_pumpkins_left = macro_pool_total(loose_pumpkins);
    int64_t end_golem_accounting_delta = (int64_t)end_snow_golems_transferred -
        (int64_t)(end_snow_golems + crystal_golems_consumed + dragon_golems_consumed);
    int64_t end_skeleton_accounting_delta = (int64_t)end_skeletons_transferred -
        (int64_t)(end_skeletons + end_skeletons_killed);
    int64_t end_creeper_accounting_delta = (int64_t)end_creepers_transferred -
        (int64_t)(end_creepers + end_creepers_detonated);
    const char *end_blocker = "none";
    if (dragon_health <= 0) {
        end_blocker = "dragon killed";
    } else if (!end_platform_egress_open) {
        end_blocker = "needs explosions to open the buried End arrival-platform exit";
    } else if (crystals < CRYSTAL_COUNT) {
        if (!crystal_route_ready[crystals] && crystal_route_progress[crystals] < crystal_block_req[crystals]) {
            end_blocker = "needs more useful Enderman block placements for the next crystal route";
        } else if (end_snow_golems == 0 && current_stronghold_golems == 0 &&
                   loose_pumpkins_left == 0 && outpost_sources.remaining_tnt == 0 && far_resources.pumpkins_remaining == 0) {
            end_blocker = "no carved pumpkins or snow golems remain for crystal attacks";
        } else if (end_snow_golems == 0) {
            end_blocker = "needs another snow golem to enter the End";
        } else if (end_skeletons == 0) {
            end_blocker = "waiting for a snow golem snowball to intersect the crystal";
        } else {
            end_blocker = "waiting for a snowball or skeleton projectile to intersect the crystal";
        }
    } else if (end_snow_golems == 0) {
        end_blocker = "needs another snow golem to enter the End for dragon combat";
    } else if (end_creepers == 0 && end_tnt_staged <= 0) {
        end_blocker = "needs a creeper to enter the End or TNT to be delivered and staged";
    } else if (end_creepers > 0) {
        end_blocker = "needs a golem-provoked creeper blast aligned with a vulnerable dragon";
    } else if (end_skeletons == 0) {
        end_blocker = "needs a flame-bow skeleton to ignite staged End TNT";
    } else {
        end_blocker = "needs a vulnerable dragon TNT ignition";
    }

    double real_seconds = wall_seconds_now() - real_start;
    write_replay(sim);
    printf("\n=== MCMacro unified hybrid chain ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("stop reason:                %s\n",
           dragon_health <= 0 ? "dragon killed" :
           stopped_by_runtime ? "real-time cap" :
           (!sim->cfg.abstract_endgame && crystals < CRYSTAL_COUNT) ? "End crystal logistics incomplete" :
           (!sim->cfg.abstract_endgame && dragon_health > 0) ? "dragon damage logistics incomplete" :
           "current modeled terminal state");
    printf("resource geometry:          outpost %s; mansion %s\n",
           outpost_nbt_loaded ? "NBT parsed" : "distilled fallback (DEFLATE NBT not linked)",
           mansion_nbt_loaded ? "NBT parsed" : "distilled fallback (DEFLATE NBT not linked)");
    printf("macro traversal:            %d generated biome nodes; structures attach to distant biome nodes\n", MACRO_BIOME_COUNT);
    printf("far-world nodes:            %d\n", MACRO_FAR_NODE_COUNT);
    print_macro_scale_summary(&macro);
    printf("mansion biome node:         %s_%d\n", macro_biome_name(macro.nodes[macro.mansion_node].type), macro.mansion_node);
    printf("stronghold biome node:      %s_%d\n", macro_biome_name(macro.nodes[macro.stronghold_node].type), macro.stronghold_node);
    printf("mansion->stronghold range:  %.0f blocks\n", macro_node_distance(&macro, macro.mansion_node, macro.stronghold_node));
    printf("woodland mansion source nodes: %d\n", mansion_sources.count);
    printf("initial mansion TNT:        %d\n", mansion_sources.remaining_tnt);
    printf("pillager outpost source nodes: %d\n", outpost_sources.count);
    printf("initial outpost pumpkins:   %d\n", outpost_sources.remaining_tnt);
    printf("structure scale:            %s\n", sim->cfg.realistic_structure_scale ? "far-node outside world enabled" : "explicit graph only");
    printf("effective world radius:     %" PRIu64 " blocks\n", sim->cfg.world_radius);
    printf("world outposts:             %" PRIu64 "\n", far_resources.outposts);
    printf("world pumpkins left:        %" PRIu64 "\n", far_resources.pumpkins_remaining);
    printf("world mansions:             %" PRIu64 "\n", far_resources.mansions);
    printf("world mansion TNT left:     %" PRIu64 "\n", far_resources.mansion_tnt_remaining);
    printf("snowy placement golem odds: 10%% in stronghold and other snowy biomes\n");
    printf("End/dragon model:           %s\n",
           sim->cfg.abstract_endgame
               ? "abstract placeholder enabled"
               : "physical End logistics enabled");
    printf("simulated years:            %.6f\n", years);
    printf("real compute time:          %.6f seconds\n", real_seconds);
    printf("special first-golem gate:   disabled\n");
    printf("stronghold pumpkin pickups: %" PRIu64 "\n", tnt.pumpkin_pickups);
    printf("outpost pumpkin pickups:    %" PRIu64 "\n", tnt.outpost_pumpkin_pickups);
    printf("world outpost pumpkin pickups:%" PRIu64 "\n", tnt.far_outpost_pumpkin_pickups);
    printf("loose pumpkin re-pickups:   %" PRIu64 "\n", tnt.loose_pumpkin_repicks);
    printf("pumpkin competition samples:%" PRIu64 "\n", tnt.pumpkin_pickup_competition_samples);
    printf("non-pumpkin pickups skipped:%.3Le\n", tnt.compressed_non_pumpkin_pickups);
    printf("pumpkin pickup wait years:  %.6Le\n", tnt.pumpkin_pickup_wait_years);
    printf("pumpkin calibrated mean:    %.6Le\n", tnt.pumpkin_pickup_mean_wait_years);
    printf("avg years / pumpkin pickup: %.6Lf\n",
           tnt.pumpkin_pickups ? tnt.pumpkin_pickup_wait_years / (long double)tnt.pumpkin_pickups : 0.0L);
    printf("outpost pumpkins remaining: %d\n", outpost_sources.remaining_tnt);
    printf("loose pumpkins remaining:   %" PRIu64 "\n", loose_pumpkins_left);
    printf("snowy biome golem attempts:%" PRIu64 "\n", tnt.snowy_biome_golem_attempts);
    printf("snowy biome golems created:%" PRIu64 "\n", tnt.snowy_biome_golems_created);
    printf("regional golems alive:     %" PRIu64 "\n", tnt.regional_golems_alive);
    printf("regional golem moves:      %" PRIu64 "\n", tnt.regional_golem_moves);
    printf("regional golem encounters: %" PRIu64 "\n", tnt.regional_golem_hostile_encounters);
    printf("regional golem flame checks:%" PRIu64 "\n", tnt.regional_golem_flame_arrow_checks);
    printf("regional golem creeper calls:%" PRIu64 "\n", tnt.regional_golem_creeper_close_calls);
    printf("regional golems killed:    %" PRIu64 "\n", tnt.regional_golems_killed);
    printf("regional golem TNT triggers:%" PRIu64 "\n", tnt.regional_golem_tnt_triggers);
    printf("regional flame ignitions:  %" PRIu64 "\n", tnt.regional_golem_flame_ignitions);
    printf("regional creeper ignitions:%" PRIu64 "\n", tnt.regional_golem_creeper_ignitions);
    printf("rogue fire TNT triggers:   %" PRIu64 "\n", tnt.rogue_fire_tnt_triggers);
    printf("stronghold golem attempts:  %" PRIu64 "\n", tnt.pumpkin_golem_attempts);
    printf("stronghold golems created:  %" PRIu64 "\n", tnt.stronghold_golems_created);
    printf("stronghold golems consumed: %" PRIu64 "\n", tnt.stronghold_golems_consumed);
    printf("stronghold golems alive:    %u\n", current_stronghold_golems);
    printf("pumpkin useless placements: %" PRIu64 "\n", tnt.pumpkin_useless_placements);
    printf("loose pumpkin peak:         %" PRIu64 "\n", tnt.loose_pumpkin_peak);
    printf("mansion rooms examined:     %" PRIu64 "\n", tnt.mansion_rooms_examined);
    printf("tracked TNT pickups:        %" PRIu64 "\n", tnt.tnt_pickups);
    printf("mansion TNT pickups:        %" PRIu64 "\n", tnt.mansion_tnt_pickups);
    printf("world mansion TNT pickups:  %" PRIu64 "\n", tnt.far_mansion_tnt_pickups);
    printf("loose TNT re-pickups:       %" PRIu64 "\n", tnt.loose_tnt_repicks);
    printf("TNT competition samples:    %" PRIu64 "\n", tnt.tnt_pickup_competition_samples);
    printf("non-TNT pickups skipped:    %.3Le\n", tnt.compressed_non_tnt_pickups);
    printf("TNT pickup wait years:      %.6Le\n", tnt.tnt_pickup_wait_years);
    printf("TNT calibrated mean:        %.6Le\n", tnt.tnt_pickup_mean_wait_years);
    printf("avg years / TNT pickup:     %.6Lf\n",
           tnt.tnt_pickups ? tnt.tnt_pickup_wait_years / (long double)tnt.tnt_pickups : 0.0L);
    printf("TNT useful placements:      %" PRIu64 "\n", tnt.tnt_staged);
    printf("TNT staged now:             %u\n", current_staged_tnt);
    printf("staged TNT re-picked:       %" PRIu64 "\n", tnt.staged_tnt_repicked);
    printf("TNT carrier deaths:         %" PRIu64 "\n", tnt.carrier_deaths);
    printf("carrier cap compactions:    %" PRIu64 "\n", tnt.carrier_cap_compactions);
    printf("carrier ids recycled:       %" PRIu64 "\n", tnt.carrier_ids_recycled);
    printf("TNT useless placements:     %" PRIu64 "\n", tnt.useless_placements);
    printf("loose TNT peak:             %" PRIu64 "\n", tnt.loose_tnt_peak);
    printf("loose TNT trigger checks:   %" PRIu64 "\n", tnt.loose_tnt_trigger_checks);
    printf("loose TNT triggered:        %" PRIu64 "\n", tnt.loose_tnt_triggered);
    printf("loose TNT destroyed:        %" PRIu64 "\n", tnt.loose_tnt_destroyed);
    printf("macro biome moves:          %" PRIu64 "\n", tnt.region_moves);
    printf("macro boundary crossings:   %" PRIu64 "\n", tnt.macro_boundary_crossings);
    printf("compressed local strolls:   %.3Le\n", tnt.compressed_local_strolls);
    printf("route creeper blasts:       %" PRIu64 "\n", tnt.route_creeper_blasts);
    printf("route TNT chain blasts:     %" PRIu64 "\n", tnt.route_tnt_chain_blasts);
    printf("route blast schematics:     %" PRIu64 "\n", tnt.stronghold_blast_schematics);
    printf("route hostile encounters:   %" PRIu64 "\n", route.ignition_attempts);
    printf("route failed encounters:    %" PRIu64 "\n", route.failed_local_encounters);
    printf("route flame-arrow checks:   %" PRIu64 "\n", route.flame_arrow_checks);
    printf("route creeper close calls:  %" PRIu64 "\n", route.creeper_close_calls);
    printf("route flame ignitions:      %" PRIu64 "\n", route.flame_arrow_ignitions);
    printf("route creeper ignitions:    %" PRIu64 "\n", route.creeper_ignitions);
    printf("route segments opened:      %" PRIu64 " / 3\n", route.route_segments_opened);
    printf("TNT consumed opening route: %" PRIu64 "\n", route.tnt_consumed);
    printf("portal transfers:           %d\n", portal_transfers);
    printf("End platform egress:        %d / %d\n", end_platform_egress_opened, end_platform_egress_required);
    printf("End platform breach attempts:%" PRIu64 "\n", end_platform_breach_attempts);
    printf("End platform breach blasts: %" PRIu64 "\n", end_platform_breach_blasts);
    printf("End platform breach years:  %.6f\n", end_platform_breach_years);
    printf("next End blocker:           %s\n", end_blocker);
    printf("End block batches:          %" PRIu64 "\n", aggregate_block_delivery_batches);
    printf("End block carriers equiv:   %" PRIu64 "\n", end_block_carriers);
    printf("End blocks delivered total: %" PRIu64 "\n", end_blocks_available);
    printf("End useful route blocks:    %" PRIu64 "\n", end_blocks_useful);
    printf("End clutter placements:     %" PRIu64 "\n", end_blocks_clutter);
    printf("End block delivery years:   %.6f\n", end_block_delivery_years);
    printf("avg years / End block equiv:%.6f\n",
           end_block_carriers ? end_block_delivery_years / (double)end_block_carriers : 0.0);
    printf("avg years / useful End block:%.6f\n",
           end_blocks_useful ? end_block_delivery_years / (double)end_blocks_useful : 0.0);
    if (crystals < CRYSTAL_COUNT) {
        printf("current crystal route:      %d / %d useful placements\n",
               crystal_route_progress[crystals], crystal_block_req[crystals]);
    }
    printf("post-route TNT carriers:    %" PRIu64 "\n", end_delivery_carriers);
    printf("TNT delivered after route:  %" PRIu64 "\n", tnt_delivered_after_route);
    printf("TNT End delivery years:     %.6f\n", tnt_end_delivery_attempt_years);
    printf("avg years / TNT End attempt:%.6f\n",
           end_delivery_carriers ? tnt_end_delivery_attempt_years / (double)end_delivery_carriers : 0.0);
    printf("avg years / TNT End success:%.6f\n",
           tnt_delivered_after_route ? tnt_end_delivery_success_years / (double)tnt_delivered_after_route : 0.0);
    printf("loose TNT in End:           %d\n", tnt_in_end);
    printf("End TNT staged for dragon:  %d\n", end_tnt_staged);
    printf("End TNT staging attempts:   %" PRIu64 "\n", end_tnt_staging_attempts);
    printf("End TNT useful staging:     %" PRIu64 "\n", end_tnt_useful_staging);
    printf("End TNT useless staging:    %" PRIu64 "\n", end_tnt_useless_staging);
    printf("End blocks delivered:       %" PRIu64 "\n", end_blocks_placed);
    printf("End mob transfer attempts:  %" PRIu64 "\n", end_mob_transfer_attempts);
    printf("End snow golems transferred:%" PRIu64 "\n", end_snow_golems_transferred);
    printf("End snow golem transfer fails:%" PRIu64 "\n", end_snow_golem_transfer_failures);
    printf("End snow golems alive:      %" PRIu64 "\n", end_snow_golems);
    printf("End skeletons transferred:  %" PRIu64 "\n", end_skeletons_transferred);
    printf("End skeleton transfer fails:%" PRIu64 "\n", end_skeleton_transfer_failures);
    printf("End skeletons killed:       %" PRIu64 "\n", end_skeletons_killed);
    printf("End skeletons alive:        %" PRIu64 "\n", end_skeletons);
    printf("End creepers transferred:   %" PRIu64 "\n", end_creepers_transferred);
    printf("End creepers detonated:     %" PRIu64 "\n", end_creepers_detonated);
    printf("End creepers alive:         %" PRIu64 "\n", end_creepers);
    printf("End golem accounting delta: %" PRId64 "\n", end_golem_accounting_delta);
    printf("End skeleton accounting delta:%" PRId64 "\n", end_skeleton_accounting_delta);
    printf("End creeper accounting delta:%" PRId64 "\n", end_creeper_accounting_delta);
    printf("crystal attempts:           %" PRIu64 "\n", crystal_attempts);
    printf("crystal failures:           %" PRIu64 "\n", crystal_failures);
    printf("direct snowball attempts:   %" PRIu64 "\n", crystal_snowball_attempts);
    printf("direct snowball hits:       %" PRIu64 "\n", crystal_snowball_hits);
    printf("skeleton crystal attempts:  %" PRIu64 "\n", crystal_skeleton_attempts);
    printf("skeleton crystal hits:      %" PRIu64 "\n", crystal_skeleton_hits);
    printf("crystal golems consumed:    %" PRIu64 "\n", crystal_golems_consumed);
    printf("dragon golems consumed:     %" PRIu64 "\n", dragon_golems_consumed);
    printf("crystals destroyed:         %d / %d\n", crystals, CRYSTAL_COUNT);
    printf("End hostile encounters:     %" PRIu64 "\n", end_ignition.local_encounters);
    printf("End failed encounters:      %" PRIu64 "\n", end_ignition.failed_local_encounters);
    printf("End flame-arrow checks:     %" PRIu64 "\n", end_ignition.flame_arrow_checks);
    printf("End creeper close calls:    %" PRIu64 "\n", end_ignition.creeper_close_calls);
    printf("End flame ignitions:        %" PRIu64 "\n", end_ignition.flame_arrow_ignitions);
    printf("End creeper ignitions:      %" PRIu64 "\n", end_ignition.creeper_ignitions);
    printf("End creeper misaligned:     %" PRIu64 "\n", end_ignition.misaligned_end_creeper_detonations);
    printf("End direct creeper hits:    %" PRIu64 "\n", end_ignition.direct_creeper_dragon_hits);
    printf("End direct creeper damage:  %" PRIu64 "\n", end_ignition.direct_creeper_damage_dealt);
    printf("End wasted detonations:     %" PRIu64 "\n", end_ignition.wasted_end_detonations);
    printf("dragon damage events:       %" PRIu64 "\n", dragon_damage_events);
    printf("TNT detonated in End:       %" PRIu64 "\n", tnt_detonated);
    printf("dragon health:              %d / %d\n", dragon_health, DRAGON_MAX_HEALTH);
    printf("schematics written:         %" PRIu64 "\n", sim->stats.schematics_written);
    print_major_event_table(sim);
    printf("replay ledger:              %s\n", sim->cfg.replay_jsonl_path);
    if (sim->cfg.export_schem) {
        printf("schematic directory:        %s\n", sim->cfg.schem_dir);
    }
    int rc = dragon_health <= 0 ? 0 : 1;
    free(end_golem_pumpkins);
    macro_pool_free(loose_tnt);
    macro_pool_free(loose_pumpkins);
    macro_pool_free(regional_golems);
    grid_free(&staging);
    macro_free_graph(&macro);
    if (sim->cfg.export_world) {
        int export_rc = run_vanilla_world_export(&sim->cfg, sim->cfg.seed, sim->cfg.rng_seed, true);
        if (export_rc != 0) {
            rc = export_rc;
        }
    }
    return rc;
}

static void print_pickup_calibration(const PickupCalibration *c)
{
    printf("\n%s\n", c->label);
    printf("  target blocks:            %.0Lf\n", c->target_blocks);
    printf("  source count:             %.0Lf\n", c->source_count);
    printf("  background legal blocks:  %.3Le\n", c->background_pickable_blocks);
    printf("  effective Endermen:       %.6Le\n", c->effective_endermen);
    printf("  any-holdable probability: %.6Le\n", c->any_holdable_probability);
    printf("  target choice probability:%.6Le\n", c->target_choice_probability);
    printf("  ordinary pickup interval: %.6Le years\n", c->ordinary_pickup_interval_years);
    printf("  target mean wait:         %.6Le years\n", c->target_mean_wait_years);
}

static void print_boundary_calibration(const char *label, const MacroBiomeGraph *macro, int node)
{
    long double p = macro_boundary_cross_probability_per_stroll(macro, node);
    double rate = macro_boundary_cross_rate_per_year(macro, node);
    long double mean_years = rate > 0.0 ? 1.0L / (long double)rate : 0.0L;
    printf("  %-24s %s_%d: p/stroll %.3Le, mean %.6Le years, strolls/crossing %.3Le\n",
           label, macro_biome_name(macro->nodes[node].type), node, p,
           mean_years, macro_expected_local_strolls_per_crossing(macro, node));
}

static void print_carried_block_placement_calibration(const char *label, const MacroBiomeGraph *macro,
                                                      int node, VBlock block)
{
    MacroBiomeType type = macro->nodes[node].type;
    long double valid_p = macro_carried_block_valid_placement_probability(type, block);
    double place_rate = macro_carried_block_place_rate_per_year(macro, node, block);
    double move_rate = macro_boundary_cross_rate_per_year(macro, node);
    long double mean_place_years = place_rate > 0.0 ? 1.0L / (long double)place_rate : 0.0L;
    long double cross_first = (move_rate + place_rate) > 0.0
                                  ? (long double)move_rate / (long double)(move_rate + place_rate)
                                  : 0.0L;
    printf("  %-24s %s_%d: valid %.3Le, place mean %.6Le years, P(cross first) %.3Le\n",
           label, macro_biome_name(type), node, valid_p, mean_place_years, cross_first);
}

static int run_calibration_report(Sim *sim)
{
    MacroBiomeGraph macro;
    macro_generate_graph(&macro, &sim->cfg, sim->cfg.seed ^ UINT64_C(0x71d7b33f4a2c90e1));
    MansionSourceSet mansion_sources;
    generate_mansion_sources(&macro, sim->cfg.seed ^ UINT64_C(0x36f2d8a4c7ab0195), &mansion_sources);
    MansionSourceSet outpost_sources;
    generate_outpost_pumpkin_sources(&macro, sim->cfg.seed ^ UINT64_C(0xf03a18bb7c628d45), &outpost_sources);
    FarFieldResources far_resources = generate_far_field_resources(&sim->cfg, &macro, sim->cfg.seed);

    printf("\n=== MCMacro pickup calibration ===\n");
    printf("world seed:                 %" PRIu64 "\n", sim->cfg.seed);
    printf("event rng seed:             %" PRIu64 "\n", sim->cfg.rng_seed);
    printf("world radius:               %" PRIu64 " blocks\n", sim->cfg.world_radius);
    printf("macro graph nodes:          %d\n", MACRO_BIOME_COUNT);
    printf("far-world nodes:            %d\n", MACRO_FAR_NODE_COUNT);
    print_macro_scale_summary(&macro);
    printf("model year:                 365 Minecraft days = %.0Lf ticks\n", model_ticks_per_year());
    printf("Enderman pickup goal:       1 / 20 eligible ticks, 4x3x4 sample volume\n");
    printf("Enderman placement goal:    1 / 2000 eligible ticks, nearby placement sample\n");
    printf("Enderman random stroll:     1 / 120 eligible ticks, local target about 10 horizontal / 7 vertical blocks\n");
    printf("macro boundary model:       stroll_rate * (8 / sqrt(node_area))^2 * terrain/navigation factor\n");
    printf("carrier placement model:    leave-block cadence * biome valid-placement probability\n");
    printf("sim extension:              carved pumpkins and TNT are treated as Enderman-carryable\n");
    printf("thought-experiment scope:   despawn, player loading, and vanilla spawn caps are intentionally ignored\n");
    printf("mansion node:               %s_%d\n", macro_biome_name(macro.nodes[macro.mansion_node].type), macro.mansion_node);
    printf("stronghold node:            %s_%d\n", macro_biome_name(macro.nodes[macro.stronghold_node].type), macro.stronghold_node);
    printf("explicit outposts:          %d (%d pumpkins)\n", outpost_sources.count,
           outpost_sources.count * OUTPOST_PUMPKINS_PER_SOURCE);
    printf("aggregate world outposts:   %" PRIu64 " (%" PRIu64 " pumpkins)\n",
           far_resources.outposts, far_resources.pumpkins_remaining);
    printf("explicit mansions:          %d (%d TNT)\n", mansion_sources.count,
           mansion_sources.count * MANSION_TNT_PER_ROOM);
    printf("aggregate world mansions:   %" PRIu64 " (%" PRIu64 " TNT)\n",
           far_resources.mansions, far_resources.mansion_tnt_remaining);

    PickupCalibration c;
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_OUTPOST_LOCAL,
                                macro.outpost_node, OUTPOST_PUMPKINS_PER_SOURCE, 1);
    print_pickup_calibration(&c);
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_OUTPOST_WORLD,
                                macro.outpost_node, far_resources.pumpkins_remaining, far_resources.outposts);
    print_pickup_calibration(&c);
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_LOOSE_PUMPKIN,
                                macro.snow_node, 1, 1);
    print_pickup_calibration(&c);
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_MANSION_LOCAL,
                                macro.mansion_node, MANSION_TNT_PER_ROOM, 1);
    print_pickup_calibration(&c);
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_MANSION_WORLD,
                                macro.mansion_node, far_resources.mansion_tnt_remaining, far_resources.mansions);
    print_pickup_calibration(&c);
    c = calibrate_pickup_source(&sim->cfg, &macro, PICKUP_CAL_LOOSE_TNT,
                                macro.stronghold_node, 1, 1);
    print_pickup_calibration(&c);

    printf("\nmacro wandering calibration\n");
    print_boundary_calibration("mansion source", &macro, macro.mansion_node);
    print_boundary_calibration("outpost source", &macro, macro.outpost_node);
    print_boundary_calibration("stronghold area", &macro, macro.stronghold_node);
    print_boundary_calibration("snowfield area", &macro, macro.snow_node);

    printf("\ncarried block placement calibration\n");
    printf("  vanilla leave attempts:   %.6Le / year\n", vanilla_enderman_place_attempts_per_year());
    print_carried_block_placement_calibration("pumpkin at outpost", &macro, macro.outpost_node, VB_CARVED_PUMPKIN);
    print_carried_block_placement_calibration("pumpkin at snow", &macro, macro.snow_node, VB_CARVED_PUMPKIN);
    print_carried_block_placement_calibration("pumpkin at stronghold", &macro, macro.stronghold_node, VB_CARVED_PUMPKIN);
    print_carried_block_placement_calibration("TNT at mansion", &macro, macro.mansion_node, VB_TNT);
    print_carried_block_placement_calibration("TNT at stronghold", &macro, macro.stronghold_node, VB_TNT);

    printf("\nInterpretation:\n");
    printf("  target mean wait = ordinary pickup interval / target choice probability.\n");
    printf("  The target choice probability is derived from finite target blocks versus legal block competitors.\n");
    printf("  A macro boundary crossing is now a compressed bundle of many vanilla-style local strolls, not one biome-sized step.\n");
    printf("  The effective Endermen value is a documented active-traffic equivalent, because this thought experiment\n");
    printf("  deliberately removes vanilla despawn, player loading, and normal spawn-cap constraints.\n");
    return 0;
}

static void append_raw(char *dst, size_t cap, const char *src)
{
    size_t len = strlen(dst);
    if (len >= cap - 1) {
        return;
    }
    snprintf(dst + len, cap - len, "%s", src);
}

static void append_arg(char *cmd, size_t cap, const char *arg)
{
    if (cmd[0] != '\0') {
        append_raw(cmd, cap, " ");
    }
    append_raw(cmd, cap, "\"");
    for (const char *p = arg; *p; ++p) {
        if (*p == '"') {
            append_raw(cmd, cap, "\\\"");
        } else {
            char tmp[2] = {*p, '\0'};
            append_raw(cmd, cap, tmp);
        }
    }
    append_raw(cmd, cap, "\"");
}

static void sanitize_export_name(const char *src, char *dst, size_t cap)
{
    if (cap == 0) {
        return;
    }
    size_t n = 0;
    for (const char *p = src; p && *p && n + 1 < cap; ++p) {
        char c = *p;
        if ((c >= '0' && c <= '9') ||
            (c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            c == '_' || c == '-') {
            dst[n++] = c;
        } else {
            dst[n++] = '_';
        }
    }
    dst[n] = '\0';
}

static void default_world_export_name(uint64_t seed, uint64_t rng_seed,
                                      bool include_rng, char *out, size_t cap)
{
    char raw[256];
    int64_t signed_seed = (int64_t)seed;
    if (include_rng) {
        snprintf(raw, sizeof(raw), "sim_seed_%" PRId64 "_rng_%" PRIu64,
                 signed_seed, rng_seed);
    } else {
        snprintf(raw, sizeof(raw), "sim_seed_%" PRId64, signed_seed);
    }
    sanitize_export_name(raw, out, cap);
}

static int run_vanilla_world_export(const SimConfig *cfg, uint64_t seed,
                                    uint64_t rng_seed, bool include_rng)
{
    char export_name[256];
    if (cfg->world_export_name && cfg->world_export_name[0]) {
        sanitize_export_name(cfg->world_export_name, export_name, sizeof(export_name));
    } else {
        default_world_export_name(seed, rng_seed, include_rng, export_name, sizeof(export_name));
    }
    if (export_name[0] == '\0') {
        snprintf(export_name, sizeof(export_name), "sim_world_export");
    }

    char seed_arg[64];
    snprintf(seed_arg, sizeof(seed_arg), "%" PRId64, (int64_t)seed);

#ifdef _WIN32
    char module_path[MAX_PATH];
    DWORD got = GetModuleFileNameA(NULL, module_path, sizeof(module_path));
    if (got == 0 || got >= sizeof(module_path)) {
        fprintf(stderr, "world export failed: could not resolve mcmacro.exe path\n");
        return 2;
    }
    char *slash = strrchr(module_path, '\\');
    char *slash2 = strrchr(module_path, '/');
    if (slash2 && (!slash || slash2 > slash)) {
        slash = slash2;
    }
    if (slash) {
        slash[1] = '\0';
    } else {
        snprintf(module_path, sizeof(module_path), ".\\");
    }

    char script_path[MAX_PATH];
    snprintf(script_path, sizeof(script_path), "%sexport_vanilla_world.cmd", module_path);
    if (GetFileAttributesA(script_path) == INVALID_FILE_ATTRIBUTES) {
        char alt_path[MAX_PATH];
        snprintf(alt_path, sizeof(alt_path), "%s..\\Scripts\\export_vanilla_world.cmd", module_path);
        if (GetFileAttributesA(alt_path) != INVALID_FILE_ATTRIBUTES) {
            snprintf(script_path, sizeof(script_path), "%s", alt_path);
        }
    }

    char cmd[4096];
    if (cfg->seed_manifest_path && cfg->seed_manifest_path[0]) {
        snprintf(cmd, sizeof(cmd),
                 "cmd.exe /c call \"%s\" -Seed \"%s\" -Name \"%s\" -SeedManifest \"%s\" -ReplayJsonl \"%s\"",
                 script_path, seed_arg, export_name, cfg->seed_manifest_path,
                 cfg->replay_jsonl_path);
    } else {
        snprintf(cmd, sizeof(cmd),
                 "cmd.exe /c call \"%s\" -Seed \"%s\" -Name \"%s\" -ReplayJsonl \"%s\"",
                 script_path, seed_arg, export_name, cfg->replay_jsonl_path);
    }

    printf("\nexporting vanilla world artifacts for seed %s...\n", seed_arg);
    printf("world export name:          %s\n", export_name);
    int rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "world export command failed with code %d\n", rc);
        return rc ? rc : 1;
    }
    return 0;
#else
    (void)seed_arg;
    fprintf(stderr, "--export-world currently requires the Windows wrapper export_vanilla_world.cmd\n");
    return 2;
#endif
}

static bool batch_filtered_flag_option(const char *arg)
{
    return !strcmp(arg, "--export-world");
}

static bool batch_filtered_option(const char *arg)
{
    return !strcmp(arg, "--seed") ||
           !strcmp(arg, "--seed-list") ||
           !strcmp(arg, "--rng-seed") ||
           !strcmp(arg, "--seed-count") ||
           !strcmp(arg, "--rng-count") ||
           !strcmp(arg, "--jobs") ||
           !strcmp(arg, "--batch-dir") ||
           !strcmp(arg, "--replay") ||
           !strcmp(arg, "--replay-jsonl") ||
           !strcmp(arg, "--schem-dir") ||
           !strcmp(arg, "--world-svg") ||
           !strcmp(arg, "--world-export-name");
}

static uint32_t default_batch_jobs(uint32_t seed_count)
{
#ifdef _WIN32
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    uint32_t n = info.dwNumberOfProcessors ? info.dwNumberOfProcessors : 1;
#else
    uint32_t n = 1;
#endif
    if (n > seed_count) {
        n = seed_count;
    }
    if (n > MAX_BATCH_JOBS) {
        n = MAX_BATCH_JOBS;
    }
    return n ? n : 1;
}

#ifdef _WIN32
static DWORD wait_for_any_child_process(HANDLE *handles, uint32_t count)
{
    if (!handles || count == 0) {
        return WAIT_FAILED;
    }
    for (;;) {
        for (uint32_t start = 0; start < count; start += MAXIMUM_WAIT_OBJECTS) {
            DWORD chunk = (DWORD)(count - start);
            if (chunk > MAXIMUM_WAIT_OBJECTS) {
                chunk = MAXIMUM_WAIT_OBJECTS;
            }
            DWORD wait = WaitForMultipleObjects(chunk, handles + start, FALSE, 10);
            if (wait >= WAIT_OBJECT_0 && wait < WAIT_OBJECT_0 + chunk) {
                return WAIT_OBJECT_0 + start + (wait - WAIT_OBJECT_0);
            }
            if (wait == WAIT_FAILED) {
                return WAIT_FAILED;
            }
        }
    }
}
#endif

static void build_batch_child_command(char *cmd, size_t cap, int argc, char **argv,
                                      const SimConfig *cfg, uint64_t seed,
                                      const char *seed_dir, bool force_rng_seed,
                                      uint64_t child_rng_seed)
{
    cmd[0] = '\0';
    append_arg(cmd, cap, argv[0]);
    for (int i = 1; i < argc; ++i) {
        if (batch_filtered_flag_option(argv[i])) {
            continue;
        }
        if (batch_filtered_option(argv[i])) {
            i++;
            continue;
        }
        append_arg(cmd, cap, argv[i]);
    }

    char seed_buf[64];
    snprintf(seed_buf, sizeof(seed_buf), "%" PRIu64, seed);
    char replay_path[512];
    snprintf(replay_path, sizeof(replay_path), "%s/replay.tsv", seed_dir);
    char replay_jsonl_path[512];
    snprintf(replay_jsonl_path, sizeof(replay_jsonl_path), "%s/replay.jsonl", seed_dir);
    append_arg(cmd, cap, "--seed");
    append_arg(cmd, cap, seed_buf);
    if (force_rng_seed || cfg->rng_seed_set) {
        char rng_seed_buf[64];
        uint64_t rng_seed = force_rng_seed ? child_rng_seed : cfg->rng_seed + (seed - cfg->seed);
        snprintf(rng_seed_buf, sizeof(rng_seed_buf), "%" PRIu64, rng_seed);
        append_arg(cmd, cap, "--rng-seed");
        append_arg(cmd, cap, rng_seed_buf);
    }
    append_arg(cmd, cap, "--replay");
    append_arg(cmd, cap, replay_path);
    append_arg(cmd, cap, "--replay-jsonl");
    append_arg(cmd, cap, replay_jsonl_path);

    if (cfg->export_schem) {
        char schem_path[512];
        snprintf(schem_path, sizeof(schem_path), "%s/schem", seed_dir);
        append_arg(cmd, cap, "--schem-dir");
        append_arg(cmd, cap, schem_path);
    }
    if (cfg->export_world_svg || cfg->world_only) {
        char world_path[512];
        snprintf(world_path, sizeof(world_path), "%s/world.svg", seed_dir);
        append_arg(cmd, cap, "--world-svg");
        append_arg(cmd, cap, world_path);
    }
}

typedef struct {
    bool valid;
    uint64_t rng_seed;
    uint32_t exit_code;
    int dragon_health;
    int crystals_destroyed;
    uint64_t route_segments_opened;
    uint64_t portal_transfers;
    uint64_t end_platform_egress_opened;
    uint64_t end_useful_route_blocks;
    uint64_t tnt_useful_placements;
    uint64_t stronghold_golems_created;
    long double simulated_years;
    long double score;
} BatchProgress;

static char *read_text_file_alloc(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return NULL;
    }
    long len = ftell(f);
    if (len < 0) {
        fclose(f);
        return NULL;
    }
    rewind(f);
    char *buf = (char *)malloc((size_t)len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(buf, 1, (size_t)len, f);
    buf[got] = '\0';
    fclose(f);
    return buf;
}

static uint64_t parse_log_u64(const char *text, const char *label, uint64_t fallback)
{
    const char *p = strstr(text, label);
    if (!p) {
        return fallback;
    }
    p += strlen(label);
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    uint64_t value = fallback;
    (void)sscanf(p, "%" SCNu64, &value);
    return value;
}

static int parse_log_int(const char *text, const char *label, int fallback)
{
    const char *p = strstr(text, label);
    if (!p) {
        return fallback;
    }
    p += strlen(label);
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    int value = fallback;
    (void)sscanf(p, "%d", &value);
    return value;
}

static long double parse_log_ld(const char *text, const char *label, long double fallback)
{
    const char *p = strstr(text, label);
    if (!p) {
        return fallback;
    }
    p += strlen(label);
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    long double value = fallback;
    (void)sscanf(p, "%Lf", &value);
    return value;
}

static BatchProgress parse_batch_progress(const char *log_path, uint64_t fallback_rng_seed, uint32_t exit_code)
{
    BatchProgress p;
    memset(&p, 0, sizeof(p));
    p.rng_seed = fallback_rng_seed;
    p.exit_code = exit_code;
    p.dragon_health = DRAGON_MAX_HEALTH;
    char *text = read_text_file_alloc(log_path);
    if (!text) {
        return p;
    }
    p.valid = true;
    p.rng_seed = parse_log_u64(text, "event rng seed:", fallback_rng_seed);
    p.simulated_years = parse_log_ld(text, "simulated years:", 0.0L);
    p.route_segments_opened = parse_log_u64(text, "route segments opened:", 0);
    p.portal_transfers = parse_log_u64(text, "portal transfers:", 0);
    p.end_platform_egress_opened = parse_log_u64(text, "End platform egress:", 0);
    p.end_useful_route_blocks = parse_log_u64(text, "End useful route blocks:", 0);
    p.tnt_useful_placements = parse_log_u64(text, "TNT useful placements:", 0);
    p.stronghold_golems_created = parse_log_u64(text, "stronghold golems created:", 0);
    p.crystals_destroyed = parse_log_int(text, "crystals destroyed:", 0);
    p.dragon_health = parse_log_int(text, "dragon health:", DRAGON_MAX_HEALTH);
    bool dragon_killed = strstr(text, "dragon killed") != NULL || p.dragon_health <= 0 || exit_code == 0;
    p.score =
        (dragon_killed ? 1.0e30L : 0.0L) +
        (long double)p.crystals_destroyed * 1.0e27L +
        (long double)(DRAGON_MAX_HEALTH - p.dragon_health) * 1.0e24L +
        (long double)p.route_segments_opened * 1.0e21L +
        (long double)p.portal_transfers * 1.0e18L +
        (long double)p.end_platform_egress_opened * 1.0e17L +
        (long double)p.end_useful_route_blocks * 1.0e15L +
        (long double)p.tnt_useful_placements * 1.0e12L +
        (long double)p.stronghold_golems_created * 1.0e9L +
        p.simulated_years;
    free(text);
    return p;
}

static bool batch_progress_better(BatchProgress a, BatchProgress b)
{
    if (!b.valid) return a.valid;
    if (!a.valid) return false;
    return a.score > b.score;
}

static bool copy_file_bytes(const char *src, const char *dst)
{
    FILE *in = fopen(src, "rb");
    if (!in) {
        return false;
    }
    FILE *out = fopen(dst, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    char buf[65536];
    bool ok = true;
    for (;;) {
        size_t n = fread(buf, 1, sizeof(buf), in);
        if (n > 0 && fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
        if (n < sizeof(buf)) {
            if (ferror(in)) ok = false;
            break;
        }
    }
    fclose(in);
    if (fclose(out) != 0) {
        ok = false;
    }
    return ok;
}

#ifdef _WIN32
static void delete_schem_files_in_dir(const char *dir)
{
    char pattern[512];
    snprintf(pattern, sizeof(pattern), "%s/*.schem", dir);
    WIN32_FIND_DATAA data;
    HANDLE h = FindFirstFileA(pattern, &data);
    if (h == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        char path[512];
        snprintf(path, sizeof(path), "%s/%s", dir, data.cFileName);
        DeleteFileA(path);
    } while (FindNextFileA(h, &data));
    FindClose(h);
}

static uint32_t copy_schem_files(const char *src_dir, const char *dst_dir)
{
    ensure_dir(dst_dir);
    delete_schem_files_in_dir(dst_dir);
    char pattern[512];
    snprintf(pattern, sizeof(pattern), "%s/*.schem", src_dir);
    WIN32_FIND_DATAA data;
    HANDLE h = FindFirstFileA(pattern, &data);
    if (h == INVALID_HANDLE_VALUE) {
        return 0;
    }
    uint32_t copied = 0;
    do {
        char src[512];
        char dst[512];
        snprintf(src, sizeof(src), "%s/%s", src_dir, data.cFileName);
        snprintf(dst, sizeof(dst), "%s/%s", dst_dir, data.cFileName);
        if (copy_file_bytes(src, dst)) {
            copied++;
        }
    } while (FindNextFileA(h, &data));
    FindClose(h);
    return copied;
}

static void delete_batch_run_artifacts(const char *run_dir)
{
    char path[512];
    snprintf(path, sizeof(path), "%s/replay.tsv", run_dir);
    DeleteFileA(path);
    snprintf(path, sizeof(path), "%s/replay.jsonl", run_dir);
    DeleteFileA(path);
    snprintf(path, sizeof(path), "%s/world.svg", run_dir);
    DeleteFileA(path);
    snprintf(path, sizeof(path), "%s/schem", run_dir);
    delete_schem_files_in_dir(path);
}
#endif

typedef struct {
    uint64_t *items;
    uint32_t count;
    uint32_t cap;
} SeedList;

static const char *skip_ascii_ws(const char *p)
{
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
        p++;
    }
    return p;
}

static bool parse_seed_number(const char *p, uint64_t *out)
{
    p = skip_ascii_ws(p);
    if (*p == '"') {
        p++;
    }
    errno = 0;
    char *end = NULL;
    if (*p == '-') {
        int64_t signed_seed = strtoll(p, &end, 10);
        if (errno || end == p) {
            return false;
        }
        *out = (uint64_t)signed_seed;
        return true;
    }
    uint64_t seed = strtoull(p, &end, 10);
    if (errno || end == p) {
        return false;
    }
    *out = seed;
    return true;
}

static bool parse_seed_from_line(const char *line, uint64_t *out)
{
    const char *p = skip_ascii_ws(line);
    if (*p == '\0' || *p == '#' || (*p == '/' && p[1] == '/')) {
        return false;
    }
    if (*p == '{') {
        if (!strstr(p, "mcmacro_12_eye_candidate") &&
            !strstr(p, "mcmacro_12_eye_seed")) {
            return false;
        }
        const char *seed_key = strstr(p, "\"seed\"");
        if (!seed_key) {
            return false;
        }
        const char *colon = strchr(seed_key, ':');
        return colon ? parse_seed_number(colon + 1, out) : false;
    }
    return parse_seed_number(p, out);
}

static void seed_list_push(SeedList *list, uint64_t seed)
{
    if (list->count == list->cap) {
        uint32_t next_cap = list->cap ? list->cap * 2 : 64;
        uint64_t *next_items = (uint64_t *)realloc(list->items, (size_t)next_cap * sizeof(uint64_t));
        if (!next_items) {
            fprintf(stderr, "failed to allocate seed-list entries\n");
            exit(2);
        }
        list->items = next_items;
        list->cap = next_cap;
    }
    list->items[list->count++] = seed;
}

static SeedList read_seed_list_or_die(const char *path)
{
    SeedList list;
    memset(&list, 0, sizeof(list));
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "could not open seed list: %s\n", path);
        exit(2);
    }
    char line[4096];
    while (fgets(line, sizeof(line), f)) {
        uint64_t seed = 0;
        if (parse_seed_from_line(line, &seed)) {
            seed_list_push(&list, seed);
        }
    }
    fclose(f);
    if (list.count == 0) {
        fprintf(stderr, "seed list contained no candidate/plain seed rows: %s\n", path);
        free(list.items);
        exit(2);
    }
    return list;
}

static void free_seed_list(SeedList *list)
{
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}

static int run_seed_list_batch(int argc, char **argv, const SimConfig *cfg)
{
#ifndef _WIN32
    fprintf(stderr, "--seed-list batch mode is currently implemented for Windows builds\n");
    return 2;
#else
    SeedList seeds = read_seed_list_or_die(cfg->seed_list_path);
    uint32_t jobs = cfg->batch_jobs ? cfg->batch_jobs : default_batch_jobs(seeds.count);
    if (jobs > seeds.count) {
        jobs = seeds.count;
    }
    ensure_dir(cfg->batch_dir);

    typedef struct {
        PROCESS_INFORMATION pi;
        HANDLE log;
        uint32_t index;
        uint64_t seed;
        uint64_t rng_seed;
        char run_dir[512];
        char log_path[512];
    } SeedListChild;

    SeedListChild *children = (SeedListChild *)calloc(jobs, sizeof(SeedListChild));
    HANDLE *handles = (HANDLE *)calloc(jobs, sizeof(HANDLE));
    if (!children || !handles) {
        fprintf(stderr, "failed to allocate seed-list process table\n");
        free(children);
        free(handles);
        free_seed_list(&seeds);
        return 2;
    }

    printf("MCMacro seed-list batch: %" PRIu32 " seeds from %s, %" PRIu32 " jobs\n",
           seeds.count, cfg->seed_list_path, jobs);
    printf("batch directory:          %s\n", cfg->batch_dir);

    uint32_t next = 0;
    uint32_t active = 0;
    uint32_t completed = 0;
    uint32_t dragon_kills = 0;
    uint32_t incomplete = 0;
    uint32_t failed = 0;
    BatchProgress best;
    memset(&best, 0, sizeof(best));
    uint64_t best_seed = 0;
    char best_dir[512] = {0};
    char best_log[512] = {0};
    double start = wall_seconds_now();

    while (completed < seeds.count) {
        while (active < jobs && next < seeds.count) {
            uint64_t seed = seeds.items[next];
            uint64_t child_rng_seed = cfg->rng_seed_set ? cfg->rng_seed + (uint64_t)next : 0;
            char run_dir[512];
            snprintf(run_dir, sizeof(run_dir), "%s/list_%06" PRIu32 "_seed_%" PRIu64,
                     cfg->batch_dir, next, seed);
            ensure_dir(run_dir);

            char log_path[512];
            snprintf(log_path, sizeof(log_path), "%s/run.log", run_dir);
            SECURITY_ATTRIBUTES sa;
            memset(&sa, 0, sizeof(sa));
            sa.nLength = sizeof(sa);
            sa.bInheritHandle = TRUE;
            HANDLE log = CreateFileA(log_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                                     FILE_ATTRIBUTE_NORMAL, NULL);
            if (log == INVALID_HANDLE_VALUE) {
                fprintf(stderr, "could not create seed-list batch log: %s\n", log_path);
                failed++;
                completed++;
                next++;
                continue;
            }

            char cmd[8192];
            build_batch_child_command(cmd, sizeof(cmd), argc, argv, cfg, seed, run_dir,
                                      cfg->rng_seed_set, child_rng_seed);
            STARTUPINFOA si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            si.hStdOutput = log;
            si.hStdError = log;

            char mutable_cmd[8192];
            snprintf(mutable_cmd, sizeof(mutable_cmd), "%s", cmd);
            BOOL ok = CreateProcessA(NULL, mutable_cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
            if (!ok) {
                fprintf(stderr, "failed to launch seed-list run %" PRIu32 " seed %" PRIu64 " (error %lu)\n",
                        next, seed, GetLastError());
                CloseHandle(log);
                failed++;
                completed++;
                next++;
                continue;
            }

            children[active].pi = pi;
            children[active].log = log;
            children[active].index = next;
            children[active].seed = seed;
            children[active].rng_seed = child_rng_seed;
            snprintf(children[active].run_dir, sizeof(children[active].run_dir), "%s", run_dir);
            snprintf(children[active].log_path, sizeof(children[active].log_path), "%s", log_path);
            handles[active] = pi.hProcess;
            printf("started seed-list run %" PRIu32 " seed %" PRIu64 " -> %s\n",
                   next, seed, log_path);
            active++;
            next++;
        }

        if (active == 0) {
            break;
        }

        DWORD wait = wait_for_any_child_process(handles, active);
        if (wait < WAIT_OBJECT_0 || wait >= WAIT_OBJECT_0 + active) {
            fprintf(stderr, "seed-list batch wait failed\n");
            failed += active;
            break;
        }
        uint32_t idx = (uint32_t)(wait - WAIT_OBJECT_0);
        DWORD code = 1;
        GetExitCodeProcess(children[idx].pi.hProcess, &code);
        if (code == 0) {
            dragon_kills++;
        } else if (code == 1) {
            incomplete++;
        } else {
            failed++;
        }
        CloseHandle(children[idx].pi.hThread);
        CloseHandle(children[idx].pi.hProcess);
        CloseHandle(children[idx].log);

        uint64_t fallback_rng = cfg->rng_seed_set ? children[idx].rng_seed : 0;
        BatchProgress progress = parse_batch_progress(children[idx].log_path,
                                                      fallback_rng,
                                                      (uint32_t)code);
        printf("finished seed-list run %" PRIu32 " seed %" PRIu64
               " exit=%lu score=%.3Le route=%" PRIu64 "/3 crystals=%d/%d dragon=%d/%d log=%s\n",
               children[idx].index, children[idx].seed, code, progress.score,
               progress.route_segments_opened, progress.crystals_destroyed, CRYSTAL_COUNT,
               progress.dragon_health, DRAGON_MAX_HEALTH, children[idx].log_path);
        if (batch_progress_better(progress, best)) {
            best = progress;
            best_seed = children[idx].seed;
            snprintf(best_dir, sizeof(best_dir), "%s", children[idx].run_dir);
            snprintf(best_log, sizeof(best_log), "%s", children[idx].log_path);
        }
        completed++;

        if (idx + 1 < active) {
            children[idx] = children[active - 1];
            handles[idx] = handles[active - 1];
        }
        active--;
    }

    for (uint32_t i = 0; i < active; ++i) {
        TerminateProcess(children[i].pi.hProcess, 1);
        CloseHandle(children[i].pi.hThread);
        CloseHandle(children[i].pi.hProcess);
        CloseHandle(children[i].log);
    }

    bool copied_replay = false;
    bool copied_jsonl = false;
    uint32_t copied_schems = 0;
    if (best.valid && best_dir[0]) {
        char src_replay[512];
        char src_jsonl[512];
        snprintf(src_replay, sizeof(src_replay), "%s/replay.tsv", best_dir);
        snprintf(src_jsonl, sizeof(src_jsonl), "%s/replay.jsonl", best_dir);
        copied_replay = copy_file_bytes(src_replay, cfg->replay_path);
        copied_jsonl = copy_file_bytes(src_jsonl, cfg->replay_jsonl_path);
        if (cfg->export_world_svg || cfg->world_only) {
            char src_world[512];
            snprintf(src_world, sizeof(src_world), "%s/world.svg", best_dir);
            (void)copy_file_bytes(src_world, cfg->world_svg_path);
        }
        if (cfg->export_schem) {
            char src_schem[512];
            snprintf(src_schem, sizeof(src_schem), "%s/schem", best_dir);
            copied_schems = copy_schem_files(src_schem, cfg->schem_dir);
        }
        for (uint32_t i = 0; i < seeds.count; ++i) {
            char run_dir[512];
            snprintf(run_dir, sizeof(run_dir), "%s/list_%06" PRIu32 "_seed_%" PRIu64,
                     cfg->batch_dir, i, seeds.items[i]);
            delete_batch_run_artifacts(run_dir);
        }
    }

    double elapsed = wall_seconds_now() - start;
    printf("seed-list batch complete: %" PRIu32 " seeds, %" PRIu32 " dragon kills, %" PRIu32
           " incomplete, %" PRIu32 " failed, %.3f real seconds\n",
           seeds.count, dragon_kills, incomplete, failed, elapsed);
    if (best.valid) {
        printf("best world seed:           %" PRIu64 "\n", best_seed);
        printf("best event rng seed:       %" PRIu64 "\n", best.rng_seed);
        printf("best score:                %.3Le\n", best.score);
        printf("best route segments:       %" PRIu64 " / 3\n", best.route_segments_opened);
        printf("best crystals destroyed:   %d / %d\n", best.crystals_destroyed, CRYSTAL_COUNT);
        printf("best dragon health:        %d / %d\n", best.dragon_health, DRAGON_MAX_HEALTH);
        printf("best simulated years:      %.6Lf\n", best.simulated_years);
        printf("best log:                  %s\n", best_log);
        printf("copied best replay:        %s\n", copied_replay ? cfg->replay_path : "failed");
        printf("copied best replay jsonl:  %s\n", copied_jsonl ? cfg->replay_jsonl_path : "failed");
        if (cfg->export_schem) {
            printf("copied best schematics:    %" PRIu32 " -> %s\n", copied_schems, cfg->schem_dir);
        }
        if (cfg->export_world) {
            int export_rc = run_vanilla_world_export(cfg, best_seed, best.rng_seed, true);
            if (export_rc != 0) {
                free(children);
                free(handles);
                free_seed_list(&seeds);
                return export_rc;
            }
        }
    } else {
        printf("best run:                  none\n");
    }

    free(children);
    free(handles);
    free_seed_list(&seeds);
    return best.valid && best.exit_code == 0 ? 0 : 1;
#endif
}

static int run_seed_batch(int argc, char **argv, const SimConfig *cfg)
{
#ifndef _WIN32
    fprintf(stderr, "--seed-count parallel batch mode is currently implemented for Windows builds\n");
    return 2;
#else
    uint32_t jobs = cfg->batch_jobs ? cfg->batch_jobs : default_batch_jobs(cfg->seed_count);
    if (jobs > cfg->seed_count) {
        jobs = cfg->seed_count;
    }
    ensure_dir(cfg->batch_dir);

    typedef struct {
        PROCESS_INFORMATION pi;
        HANDLE log;
        uint64_t seed;
        char log_path[512];
    } BatchChild;

    BatchChild *children = (BatchChild *)calloc(jobs, sizeof(BatchChild));
    HANDLE *handles = (HANDLE *)calloc(jobs, sizeof(HANDLE));
    if (!children || !handles) {
        fprintf(stderr, "failed to allocate batch process table\n");
        free(children);
        free(handles);
        return 2;
    }

    printf("MCMacro batch: %" PRIu32 " seeds starting at %" PRIu64 ", %" PRIu32 " jobs\n",
           cfg->seed_count, cfg->seed, jobs);
    printf("batch directory: %s\n", cfg->batch_dir);

    uint32_t next = 0;
    uint32_t active = 0;
    uint32_t completed = 0;
    uint32_t dragon_kills = 0;
    uint32_t incomplete = 0;
    uint32_t failed = 0;
    double start = wall_seconds_now();

    while (completed < cfg->seed_count) {
        while (active < jobs && next < cfg->seed_count) {
            uint64_t seed = cfg->seed + (uint64_t)next;
            char seed_dir[512];
            snprintf(seed_dir, sizeof(seed_dir), "%s/seed_%" PRIu64, cfg->batch_dir, seed);
            ensure_dir(seed_dir);

            char log_path[512];
            snprintf(log_path, sizeof(log_path), "%s/run.log", seed_dir);
            SECURITY_ATTRIBUTES sa;
            memset(&sa, 0, sizeof(sa));
            sa.nLength = sizeof(sa);
            sa.bInheritHandle = TRUE;
            HANDLE log = CreateFileA(log_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                                     FILE_ATTRIBUTE_NORMAL, NULL);
            if (log == INVALID_HANDLE_VALUE) {
                fprintf(stderr, "could not create batch log: %s\n", log_path);
                failed++;
                completed++;
                next++;
                continue;
            }

            char cmd[8192];
            build_batch_child_command(cmd, sizeof(cmd), argc, argv, cfg, seed, seed_dir, false, 0);
            STARTUPINFOA si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            si.hStdOutput = log;
            si.hStdError = log;

            char mutable_cmd[8192];
            snprintf(mutable_cmd, sizeof(mutable_cmd), "%s", cmd);
            BOOL ok = CreateProcessA(NULL, mutable_cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
            if (!ok) {
                fprintf(stderr, "failed to launch seed %" PRIu64 " (error %lu)\n", seed, GetLastError());
                CloseHandle(log);
                failed++;
                completed++;
                next++;
                continue;
            }

            children[active].pi = pi;
            children[active].log = log;
            children[active].seed = seed;
            snprintf(children[active].log_path, sizeof(children[active].log_path), "%s", log_path);
            handles[active] = pi.hProcess;
            printf("started seed %" PRIu64 " -> %s\n", seed, log_path);
            active++;
            next++;
        }

        if (active == 0) {
            break;
        }

        DWORD wait = wait_for_any_child_process(handles, active);
        if (wait < WAIT_OBJECT_0 || wait >= WAIT_OBJECT_0 + active) {
            fprintf(stderr, "batch wait failed\n");
            failed += active;
            break;
        }
        uint32_t idx = (uint32_t)(wait - WAIT_OBJECT_0);
        DWORD code = 1;
        GetExitCodeProcess(children[idx].pi.hProcess, &code);
        if (code == 0) {
            dragon_kills++;
        } else if (code == 1) {
            incomplete++;
        } else {
            failed++;
        }
        printf("finished seed %" PRIu64 " exit=%lu log=%s\n",
               children[idx].seed, code, children[idx].log_path);
        CloseHandle(children[idx].pi.hThread);
        CloseHandle(children[idx].pi.hProcess);
        CloseHandle(children[idx].log);
        completed++;

        if (idx + 1 < active) {
            children[idx] = children[active - 1];
            handles[idx] = handles[active - 1];
        }
        active--;
    }

    for (uint32_t i = 0; i < active; ++i) {
        TerminateProcess(children[i].pi.hProcess, 1);
        CloseHandle(children[i].pi.hThread);
        CloseHandle(children[i].pi.hProcess);
        CloseHandle(children[i].log);
    }

    double elapsed = wall_seconds_now() - start;
    printf("batch complete: %" PRIu32 " seeds, %" PRIu32 " dragon kills, %" PRIu32
           " incomplete, %" PRIu32 " failed, %.3f real seconds\n",
           cfg->seed_count, dragon_kills, incomplete, failed, elapsed);
    free(children);
    free(handles);
    return failed ? 1 : 0;
#endif
}

static int run_rng_batch(int argc, char **argv, const SimConfig *cfg)
{
#ifndef _WIN32
    fprintf(stderr, "--rng-count parallel batch mode is currently implemented for Windows builds\n");
    return 2;
#else
    uint32_t jobs = cfg->batch_jobs ? cfg->batch_jobs : default_batch_jobs(cfg->rng_count);
    if (jobs > cfg->rng_count) {
        jobs = cfg->rng_count;
    }
    ensure_dir(cfg->batch_dir);

    typedef struct {
        PROCESS_INFORMATION pi;
        HANDLE log;
        uint32_t index;
        uint64_t rng_seed;
        char run_dir[512];
        char log_path[512];
    } RngBatchChild;

    RngBatchChild *children = (RngBatchChild *)calloc(jobs, sizeof(RngBatchChild));
    HANDLE *handles = (HANDLE *)calloc(jobs, sizeof(HANDLE));
    if (!children || !handles) {
        fprintf(stderr, "failed to allocate rng batch process table\n");
        free(children);
        free(handles);
        return 2;
    }

    uint64_t rng_base = cfg->rng_seed;
    printf("MCMacro rng batch: %" PRIu32 " event histories on world seed %" PRIu64 ", %" PRIu32 " jobs\n",
           cfg->rng_count, cfg->seed, jobs);
    printf("event rng seed base:        %" PRIu64 "\n", rng_base);
    printf("batch directory:            %s\n", cfg->batch_dir);

    uint32_t next = 0;
    uint32_t active = 0;
    uint32_t completed = 0;
    uint32_t dragon_kills = 0;
    uint32_t incomplete = 0;
    uint32_t failed = 0;
    BatchProgress best;
    memset(&best, 0, sizeof(best));
    char best_dir[512] = {0};
    char best_log[512] = {0};
    double start = wall_seconds_now();

    while (completed < cfg->rng_count) {
        while (active < jobs && next < cfg->rng_count) {
            uint64_t child_rng_seed = rng_base + (uint64_t)next;
            char run_dir[512];
            snprintf(run_dir, sizeof(run_dir), "%s/rng_%06" PRIu32, cfg->batch_dir, next);
            ensure_dir(run_dir);

            char log_path[512];
            snprintf(log_path, sizeof(log_path), "%s/run.log", run_dir);
            SECURITY_ATTRIBUTES sa;
            memset(&sa, 0, sizeof(sa));
            sa.nLength = sizeof(sa);
            sa.bInheritHandle = TRUE;
            HANDLE log = CreateFileA(log_path, GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                                     FILE_ATTRIBUTE_NORMAL, NULL);
            if (log == INVALID_HANDLE_VALUE) {
                fprintf(stderr, "could not create rng batch log: %s\n", log_path);
                failed++;
                completed++;
                next++;
                continue;
            }

            char cmd[8192];
            build_batch_child_command(cmd, sizeof(cmd), argc, argv, cfg, cfg->seed, run_dir,
                                      true, child_rng_seed);
            STARTUPINFOA si;
            PROCESS_INFORMATION pi;
            memset(&si, 0, sizeof(si));
            memset(&pi, 0, sizeof(pi));
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
            si.hStdOutput = log;
            si.hStdError = log;

            char mutable_cmd[8192];
            snprintf(mutable_cmd, sizeof(mutable_cmd), "%s", cmd);
            BOOL ok = CreateProcessA(NULL, mutable_cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi);
            if (!ok) {
                fprintf(stderr, "failed to launch rng run %" PRIu32 " seed %" PRIu64 " (error %lu)\n",
                        next, child_rng_seed, GetLastError());
                CloseHandle(log);
                failed++;
                completed++;
                next++;
                continue;
            }

            children[active].pi = pi;
            children[active].log = log;
            children[active].index = next;
            children[active].rng_seed = child_rng_seed;
            snprintf(children[active].run_dir, sizeof(children[active].run_dir), "%s", run_dir);
            snprintf(children[active].log_path, sizeof(children[active].log_path), "%s", log_path);
            handles[active] = pi.hProcess;
            printf("started rng run %" PRIu32 " seed %" PRIu64 " -> %s\n",
                   next, child_rng_seed, log_path);
            active++;
            next++;
        }

        if (active == 0) {
            break;
        }

        DWORD wait = wait_for_any_child_process(handles, active);
        if (wait < WAIT_OBJECT_0 || wait >= WAIT_OBJECT_0 + active) {
            fprintf(stderr, "rng batch wait failed\n");
            failed += active;
            break;
        }
        uint32_t idx = (uint32_t)(wait - WAIT_OBJECT_0);
        DWORD code = 1;
        GetExitCodeProcess(children[idx].pi.hProcess, &code);
        if (code == 0) {
            dragon_kills++;
        } else if (code == 1) {
            incomplete++;
        } else {
            failed++;
        }
        CloseHandle(children[idx].pi.hThread);
        CloseHandle(children[idx].pi.hProcess);
        CloseHandle(children[idx].log);

        BatchProgress progress = parse_batch_progress(children[idx].log_path,
                                                      children[idx].rng_seed,
                                                      (uint32_t)code);
        printf("finished rng run %" PRIu32 " seed %" PRIu64
               " exit=%lu score=%.3Le route=%" PRIu64 "/3 crystals=%d/%d dragon=%d/%d log=%s\n",
               children[idx].index, children[idx].rng_seed, code, progress.score,
               progress.route_segments_opened, progress.crystals_destroyed, CRYSTAL_COUNT,
               progress.dragon_health, DRAGON_MAX_HEALTH, children[idx].log_path);
        if (batch_progress_better(progress, best)) {
            best = progress;
            snprintf(best_dir, sizeof(best_dir), "%s", children[idx].run_dir);
            snprintf(best_log, sizeof(best_log), "%s", children[idx].log_path);
        }
        completed++;

        if (idx + 1 < active) {
            children[idx] = children[active - 1];
            handles[idx] = handles[active - 1];
        }
        active--;
    }

    for (uint32_t i = 0; i < active; ++i) {
        TerminateProcess(children[i].pi.hProcess, 1);
        CloseHandle(children[i].pi.hThread);
        CloseHandle(children[i].pi.hProcess);
        CloseHandle(children[i].log);
    }

    bool copied_replay = false;
    bool copied_jsonl = false;
    uint32_t copied_schems = 0;
    if (best.valid && best_dir[0]) {
        char src_replay[512];
        char src_jsonl[512];
        snprintf(src_replay, sizeof(src_replay), "%s/replay.tsv", best_dir);
        snprintf(src_jsonl, sizeof(src_jsonl), "%s/replay.jsonl", best_dir);
        copied_replay = copy_file_bytes(src_replay, cfg->replay_path);
        copied_jsonl = copy_file_bytes(src_jsonl, cfg->replay_jsonl_path);
        if (cfg->export_world_svg || cfg->world_only) {
            char src_world[512];
            snprintf(src_world, sizeof(src_world), "%s/world.svg", best_dir);
            (void)copy_file_bytes(src_world, cfg->world_svg_path);
        }
        if (cfg->export_schem) {
            char src_schem[512];
            snprintf(src_schem, sizeof(src_schem), "%s/schem", best_dir);
            copied_schems = copy_schem_files(src_schem, cfg->schem_dir);
        }
        for (uint32_t i = 0; i < cfg->rng_count; ++i) {
            char run_dir[512];
            snprintf(run_dir, sizeof(run_dir), "%s/rng_%06" PRIu32, cfg->batch_dir, i);
            delete_batch_run_artifacts(run_dir);
        }
    }

    double elapsed = wall_seconds_now() - start;
    printf("rng batch complete: %" PRIu32 " histories, %" PRIu32 " dragon kills, %" PRIu32
           " incomplete, %" PRIu32 " failed, %.3f real seconds\n",
           cfg->rng_count, dragon_kills, incomplete, failed, elapsed);
    if (best.valid) {
        printf("best rng seed:              %" PRIu64 "\n", best.rng_seed);
        printf("best score:                 %.3Le\n", best.score);
        printf("best route segments:        %" PRIu64 " / 3\n", best.route_segments_opened);
        printf("best crystals destroyed:    %d / %d\n", best.crystals_destroyed, CRYSTAL_COUNT);
        printf("best dragon health:         %d / %d\n", best.dragon_health, DRAGON_MAX_HEALTH);
        printf("best simulated years:       %.6Lf\n", best.simulated_years);
        printf("best log:                   %s\n", best_log);
        printf("copied best replay:         %s\n", copied_replay ? cfg->replay_path : "failed");
        printf("copied best replay jsonl:   %s\n", copied_jsonl ? cfg->replay_jsonl_path : "failed");
        if (cfg->export_schem) {
            printf("copied best schematics:     %" PRIu32 " -> %s\n", copied_schems, cfg->schem_dir);
        }
        if (cfg->export_world) {
            int export_rc = run_vanilla_world_export(cfg, cfg->seed, best.rng_seed, true);
            if (export_rc != 0) {
                free(children);
                free(handles);
                return export_rc;
            }
        }
    } else {
        printf("best run:                   none\n");
    }

    free(children);
    free(handles);
    return best.valid && best.exit_code == 0 ? 0 : 1;
#endif
}

int main(int argc, char **argv)
{
    Sim *sim = (Sim *)calloc(1, sizeof(*sim));
    if (!sim) {
        fprintf(stderr, "failed to allocate simulation state\n");
        return 2;
    }
    sim->cfg = parse_args(argc, argv);
    sim->rng.state = sim->cfg.rng_seed;

    if (sim->cfg.seed_list_path) {
        int rc = run_seed_list_batch(argc, argv, &sim->cfg);
        free(sim);
        return rc;
    }
    if (sim->cfg.seed_count > 1) {
        int rc = run_seed_batch(argc, argv, &sim->cfg);
        free(sim);
        return rc;
    }
    if (sim->cfg.rng_count > 1) {
        int rc = run_rng_batch(argc, argv, &sim->cfg);
        free(sim);
        return rc;
    }

    if (sim->cfg.calibration_report) {
        int rc = run_calibration_report(sim);
        free(sim);
        return rc;
    }
    if (sim->cfg.export_example_schems) {
        int rc = run_example_schematic_mode(sim);
        free(sim);
        return rc;
    }
    if (sim->cfg.world_only) {
        int rc = run_world_only_mode(sim);
        free(sim);
        return rc;
    }
    if (sim->cfg.hybrid_pumpkin) {
        int rc = run_hybrid_pumpkin_mode(sim);
        free(sim);
        return rc;
    }
    if (sim->cfg.hybrid_tnt) {
        int rc = run_hybrid_tnt_mode(sim);
        free(sim);
        return rc;
    }
    if (sim->cfg.hybrid_chain) {
        int rc = run_hybrid_chain_mode(sim);
        free(sim);
        return rc;
    }

    generate_world(sim);
    if (!sim->cfg.quiet) {
        printf("MCMacro: event-driven Minecraft self-beat simulator\n");
        printf("Conditioned on a self-beatable world after %" PRIu64 " abstract seeds.\n", sim->abstract_seeds_examined);
        printf("Stronghold=(%d,%d), mansion=(%d,%d), snowfield=(%d,%d), path=%d%%\n\n",
               sim->stronghold.x, sim->stronghold.y,
               sim->mansion.x, sim->mansion.y,
               sim->snowfield.x, sim->snowfield.y,
               sim->path_accessibility);
    }

    replay_add(sim, EVT_TNT_DISCOVERED, LOC_OVERWORLD, 0, 12, 12,
               "World generation found a rare valid world with a naturally completed End portal.");
    schedule_initial_events(sim);

    double real_start = wall_seconds_now();
    bool stopped_by_runtime = false;
    while (!sim->dragon_dead && sim->stats.queued_events_processed < sim->cfg.max_events) {
        if ((sim->stats.queued_events_processed & UINT64_C(0x3ff)) == 0 &&
            runtime_seconds_expired(sim, real_start)) {
            stopped_by_runtime = true;
            break;
        }
        Event ev;
        if (!heap_pop(&sim->heap, &ev)) {
            fprintf(stderr, "event queue emptied before dragon death\n");
            break;
        }
        advance_time(sim, ev.time);
        process_event(sim, &ev);
    }

    if (!sim->dragon_dead) {
        if (stopped_by_runtime) {
            fprintf(stderr, "simulation stopped before dragon death due to --runtime-seconds %.3f\n",
                    sim->cfg.runtime_seconds);
        } else {
            fprintf(stderr, "simulation stopped before dragon death; raise --max-events or inspect rates\n");
        }
    }

    write_replay(sim);
    double real_end = wall_seconds_now();
    sim->stats.real_seconds = real_end - real_start;
    print_summary(sim);

    int rc = sim->dragon_dead ? 0 : 1;
    if (sim->cfg.export_world) {
        int export_rc = run_vanilla_world_export(&sim->cfg, sim->cfg.seed, sim->cfg.rng_seed, true);
        if (export_rc != 0) {
            rc = export_rc;
        }
    }
    free(sim->heap.items);
    free(sim->replay.items);
    free(sim);
    return rc;
}
