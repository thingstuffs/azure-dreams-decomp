#ifndef SHARED_RESIDENT_RESOURCES_H
#define SHARED_RESIDENT_RESOURCES_H

#include "shared/town_pointees.h"

/* Plain C types throughout: some readers do not include common.h. */
/* Signed key and bitmap-bit value in the resident zero-terminated mapping table. */
/* Borrowed key-to-bitmap mapping table rooted at resident_bitmap_key_map.
 * set_resident_bits_for_matching_key follows entries until the zero-key terminator. */
typedef struct ResidentBitmapEntry {
    short key; /* lookup key matched against the request; zero terminates the table */
    short bit_index; /* bitmap bit identifier passed to set_resident_bitmap_bit for a matching key */
} ResidentBitmapEntry;

/* Town and Dungeon each place a resource_cache_records table in a separate backing range. Both
 * loaders use this entry layout.
 * install_resource_descriptor_at_front writes the three-part key of the packed descriptor it loaded (kind is
 * descriptor bit 23, group bits 24 to 29, id bits 16 to 22) and the allocated size; find_resource_index_by_key
 * matches all three keys and stops at the group -1 terminator that reset_resource_entry writes; the movers copy
 * entries and sum_resource_bytes adds the sizes to find an entry's data in the cache buffer. */
typedef struct ResourceCacheEntry {
    /* 0x00 */ signed char kind;
    /* 0x01 */ signed char group; /* -1 ends the list */
    /* 0x02 */ short id;
    /* 0x04 */ int size; /* bytes of cache buffer the entry's data takes */
} ResourceCacheEntry;

/* ResourceCacheEntry.group holds the group key or the marker ending the cache list. */
enum ResourceCacheGroup {
    RESOURCE_CACHE_END = -1, /* End the cache search at the first cleared entry */
};
extern ResourceCacheEntry resource_cache_records[];
extern unsigned char *town_resource_buffer;

/* Four-byte rows at game state +0x35C4. The two script setters update
 * the active sound and, for a pair, the value restored after use. */
typedef struct SpeakerSoundEntry {
    unsigned char query_count;
    unsigned char unk_01;
    unsigned char current;
    unsigned char fallback;
} SpeakerSoundEntry;

/* Category/index pair in the twenty-entry table shared by resource slot operations. */
/* One of twenty resident item-data slot keys; alloc_item_data_slot fills a free pair.
 * The category/index pair selects the item record that receives the associated 19-byte data block. */
typedef struct ResourceCategoryPair {
    short category; /* item category index; the pair (0,0) identifies a free slot */
    short record_index; /* record index within the item category */
} ResourceCategoryPair;

extern unsigned char cached_selection_row_left_template[12];
extern unsigned char cached_selection_row_middle_template[12]; /* also the right piece of a heading row of the save screen */
extern unsigned char cached_item_secondary_cursor[];

extern unsigned char menu_cursor_template[12];
extern unsigned char dungeon_scratch_ring_buffer[16400];

struct CdReadDescriptor;
/* One row of a zero-terminated packed resource list (types-once verdict 3, DF-06): the dungeon and town copies of
 * the D54C module walk the same rows. packed_key holds the flag (bit 23), group (bits 24-29) and ID (bits 16-22)
 * that ensure_resource_at_front takes; a zero descriptor ends the list (find_packed_resource_descriptor returns
 * the CD header, whose byte count the caller rounds up to the next
 * sector boundary above it). */
typedef struct PackedResourceEntry {
    unsigned int packed_key;
    struct CdReadDescriptor *descriptor; /* the scene list builders store the CD header of the matching object set here */
} PackedResourceEntry;

struct TownServiceTable;
struct TownBuildingRecord;
struct TownSpawnEntry;
struct GameState;
struct TownBuildingSlotRectangle;

/* town_resource_context (0x801131B8): the resident resource/controller context. initialize_town_resource_context
 * (town/menu/window.c) fills it and stores its address in the word at 0x80016000. Scene code reaches it there as
 * town_scene_root, the root of the loaded town scene. run_town_object_script fills slot, bank, entry_index and
 * resource_id for an object with a tagged creation argument, and extra_group and object_set_index as well when its
 * callback word is tagged too, in both images, and both images' cache movers use the buffer at +0x2C. */
typedef struct TownResourceContext {
    /* 0x00 */ int slot; /* object slot, passed on to the selected scene choice */
    /* 0x04 */ int bank;
    /* 0x08 */ int entry_index; /* scene entry: indexes event_data and the rows of a bank */
    /* 0x0C */ int resource_id;
    /* 0x10 */ int extra_group;
    /* 0x14 */ int object_set_index; /* index of the current row in the scene's object-set table */
    /* 0x18 */ unsigned int *event_flags; /* resident flag bitmap, 32 flags per word */
    /* 0x1C */ ScriptVariableBlock *position; /* borrowed from runtime_script_state */
    /* 0x20 */ struct TownServiceTable *services;
    /* 0x24 */ TownResourceLinks *links;
    /* 0x28 */ struct TownSpawnEntry *spawn_entries;
    /* 0x2C */ unsigned char *cache_buffer;
    /* 0x30 */ struct TownBuildingRecord **banks; /* bank 0: buildings, bank 1: map variants */
    /* 0x34 */ PackedResourceEntry *resources;
    /* 0x38 */ struct GameState *town_state; /* the resident game state */
    /* 0x3C */ struct TownBuildingSlotRectangle *rectangles;
    /* 0x40 */ TownProgressEntry *event_data; /* saved progress entries, by entry_index or a fixed slot */
} TownResourceContext;

extern TownResourceContext town_resource_context;

void ensure_packed_resource_list(PackedResourceEntry *entries);

#endif
