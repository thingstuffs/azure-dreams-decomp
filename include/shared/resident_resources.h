#ifndef SHARED_RESIDENT_RESOURCES_H
#define SHARED_RESIDENT_RESOURCES_H
#include "common.h"


/* Exact access views shared across registered binary consumers. */
/* Signed key and bitmap-bit value in the resident zero-terminated mapping table. */
/* Borrowed key-to-bitmap mapping table rooted at resident_bitmap_key_map.
 * set_resident_bits_for_matching_key follows entries until the zero-key terminator. */
typedef struct ResidentBitmapEntry {
    short key; /* lookup key matched against the request; zero terminates the table */
    short value; /* bitmap bit identifier passed to set_resident_bitmap_bit for a matching key */
} ResidentBitmapEntry;

/* Town and Dungeon each place a resource_cache_records table in a separate backing range. Both
 * loaders use this entry layout.
 * install_resource_descriptor_at_front writes the three-part key of the packed descriptor it loaded (kind is
 * descriptor bit 23, group its top byte, id the next bits) and the allocated size; find_resource_index_by_key
 * matches all three keys and stops at the group -1 terminator that reset_resource_entry writes; the movers copy
 * entries and sum_resource_bytes adds the sizes to find an entry's data in the cache buffer. */
typedef struct ResourceCacheEntry {
    /* 0x00 */ signed char kind;
    /* 0x01 */ signed char group; /* -1 ends the list */
    /* 0x02 */ short id;
    /* 0x04 */ int size; /* bytes of cache buffer the entry's data takes */
} ResourceCacheEntry;
extern ResourceCacheEntry resource_cache_records[];
extern u8 *town_resource_buffer;

/* Four-byte rows at game state +0x35C4. The two script setters update
 * the active sound and, for a pair, the value restored after use. */
typedef struct SpeakerSoundEntry {
    u8 query_count;
    u8 unk_01;
    u8 current;
    u8 fallback;
} SpeakerSoundEntry;

/* Category/index pair in the twenty-entry table shared by resource slot operations. */
/* One of twenty resident item-data slot keys; alloc_item_data_slot fills a free pair.
 * The category/index pair selects the item record that receives the associated 19-byte data block. */
typedef struct ResourceCategoryPair {
    short a; /* item category index; the pair (0,0) identifies a free slot */
    short b; /* record index within the item category */
} ResourceCategoryPair;

/* Signed cached object code and state selector in D_80083D78. */

/* Twelve-byte resource-read state with one active word and two opaque signed words. */
typedef struct ResourceReadState {
    int map_base;
    int pad4;
    int pad8;
} ResourceReadState;

extern u8 cached_selection_row_left_template[12];
extern u8 cached_selection_row_middle_template[12];
extern u8 cached_item_secondary_cursor[];

extern u8 menu_leaf_template_6[12];
extern u8 shared_decode_staging_buffer[16400];

/* One row of a zero-terminated packed resource list (types-once verdict 3, DF-06): the dungeon and town copies of
 * the D54C module walk the same rows. packed_key holds the flag (bit 23), group (bits 24-29) and ID (bits 16-22)
 * that ensure_resource_at_front takes; a zero descriptor ends the list (find_packed_resource_descriptor returns
 * the descriptor word, whose first word the caller reads as a block count). */
typedef struct PackedResourceEntry {
    u32 packed_key;
    u32 *descriptor;
} PackedResourceEntry;

struct TownServiceTable;
struct TownResourceLinks;
struct TownSceneBanks;
struct GameState;
struct TownBuildingSlotRectangle;

/* town_resource_context (0x801131B8): the resident resource/controller context. initialize_town_resource_context
 * (town/menu/window.c) fills it and publishes it at 0x80016000; submit_object_resource_data fills the first six
 * words for the current object in both images, and both images' cache movers use the buffer at +0x2C
 * (types-once verdict 3: one object, formerly DungeonCacheState and func_8009FE60_TownState). */
typedef struct TownResourceContext {
    s32 slot;
    s32 bank;
    s32 entry_index;
    s32 resource_id;
    s32 extra_group;
    s32 extra_id;
    u32 *event_flags;
    s32 *script_variables;
    struct TownServiceTable *services;
    struct TownResourceLinks *links;
    u8 pad_28[4];
    u8 *cache_buffer;
    struct TownSceneBanks *banks;
    PackedResourceEntry *resources;
    struct GameState *game;
    struct TownBuildingSlotRectangle *rectangles;
    u8 *progress;
} TownResourceContext;

extern TownResourceContext town_resource_context;

/* The packed spawn key and the object view that submit_object_resource_data reads in both images' copy of the
 * D54C module (one routine compiled twice: dungeon/func_7FFED9F8 and town/func_8008D9F8): a pooled scene object
 * whose +0x98 spawn entry carries the packed resource key in its words at +8/+C. */
typedef struct ScriptedSpawnKey {
    u8 pad0[8];
    u32 flags0;
    u32 flags1;
} ScriptedSpawnKey;

typedef struct ScriptedSceneObject {
    u8 pad0[0x48];
    u8 *script;
    u8 pad4C[0x14];
    s32 value60;
    u8 pad64[0x34];
    ScriptedSpawnKey *item98;
} ScriptedSceneObject;

void ensure_packed_resource_list(PackedResourceEntry *entries);

#endif
