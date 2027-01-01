#ifndef TOWN_MAP_VARIANT_DATA_H
#define TOWN_MAP_VARIANT_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"
#include "shared/game_state.h"

/* TownSpawnEntry.flags. The lists are data of the scenes. A list may offer several entries for one place: they stand
 * one after the other, a spawn is tried for the first that is not active, whose bit agrees and that passes the view
 * test (flag 0x10 or scene 12 overrides a failed one); then, spawned or not, the rest up to the one with
 * TOWN_SPAWN_GROUP_END or TOWN_SPAWN_LIST_END is skipped. */
enum TownSpawnFlags {
    TOWN_SPAWN_WHILE_CLEAR = 0x1,  /* spawned while resident bit bitmap_bit is clear; without it, while that is set */
    TOWN_SPAWN_DOOR_REVERSED = 0x8, /* a door: the result of check_door_status_inverted is the opposite */
    TOWN_SPAWN_OUT_OF_VIEW = 0x10, /* spawned and kept outside the view too */
    TOWN_SPAWN_HIGH = 0x20,        /* the ground is looked for from 192 units up, not from 64 */
    TOWN_SPAWN_GROUP_END = 0x40,
    TOWN_SPAWN_LIST_END = 0x80,    /* follows the last entry */
    TOWN_SPAWN_END_MASK = 0xC0
};

/* TownSpawnEntry.callback: the stored lists hold a bare index into town_object_callbacks. The routines that copy a list for
 * use (populate_and_dispatch_entry_records, copy_records_with_control_bits) keep it in bits 0 to 15 and add the two upper
 * bits as a mark and the entry index (24 to 29) and the number (16 to 22) of the object set, which the scripted key names as
 * the second resource. Without the mark spawn_town_entry_object takes the word as the address of the routine: a list of the
 * resident program stores one. creation_argument marks its resource key by the same two bits. */
#define SPAWN_WORD_KEY 0xC0000000
#define SPAWN_WORD_IS_KEY(word) (((word) & SPAWN_WORD_KEY) == SPAWN_WORD_KEY)
#define SPAWN_KEY_ENTRY(entry) ((entry) << 24)
#define SPAWN_KEY_NUMBER(number) (((number) << 16) | SPAWN_WORD_KEY)

struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* The update routine of an object that is to be spawned. UNION: SPAWN_WORD_IS_KEY(word) decides: with the mark bits 0 to 15 of
 * word are an index into town_object_callbacks, without it routine is the routine itself. A stored list has the bare index. */
typedef union TownSpawnCallback {
    u32 word;
    void (*routine)(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
} TownSpawnCallback;

/* The entry walker passes these twenty-byte records to the town object spawner. */
typedef struct TownSpawnEntry {
    u8 active; /* its address is saved so object cleanup can clear it */
    u8 flags; /* enum TownSpawnFlags */
    s16 bitmap_bit;
    u8 facing_index;
    u8 state_index;
    u8 item_slot;
    u8 variant;
    /* UNION: in the lists that populate_and_dispatch_entry_records copies, `active` of the source entry decides what the argument is.
     * An entry with it set holds a routine, which is called with the address of the output slot; no such entry was found in the
     * lists that the object sets name. Any other entry holds value: 0, a resource key (the copying routines write it), the script
     * of the object, or for a door the address of its InputRecord or of a table of them. So value is as wide as an address.
     * map_change: the row of a door (callback 0x50) with variant 0, which change_door_map reads as one InputRecord. */
    union {
        unsigned long resource_key_or_address;
        void (*routine)(struct TownSpawnEntry *slot);
        const struct InputRecord *map_change;
    } creation_argument;
    TownSpawnCallback callback;
    u16 x_offset;
    u16 y_offset;
} TownSpawnEntry;

typedef s32 (*TownRectangleCallback)(void);

/* An appended rectangle owns a terminated list of spawn groups and an optional setup callback. */
typedef struct TownRectangle {
    u16 origin_x;
    u16 origin_y;
    s16 x_offset;
    s16 y_offset;
    s16 width;
    s16 height;
    TownSpawnEntry **entry_list;
    TownRectangleCallback callback;
} TownRectangle;

/* One 32-byte row of a scene bank: the 67 stored building records and the map variants share this layout. The
 * object-set builders index both banks with it and hang the select lists on position_entry. */
typedef struct TownBuildingRecord {
    u8 tile_entry;
    u8 tile_entry_enabled;
    u8 weight_flags;
    u8 kind;
    u8 slot_width;
    u8 slot_height;
    u8 partner_building_id;
    u8 linked_building_id;
    s16 availability_bit;
    s16 referenced_by_lot;
    TownRectangle position_entry;
} TownBuildingRecord;

/* TownBuildingRecord.kind controls how the building qualifies for a lot. */
enum TownBuildingKind {
    BUILD_KIND_VACANT_LOT = 1, /* Stands once in the town, on a free lot of its size */
    BUILD_KIND_PARTNER = 4, /* Search ordinary lots for the required partner building */
    BUILD_KIND_PARTNER_ALT = 8, /* Use the same partner and pending order checks on ordinary lots */
    BUILD_KIND_HUT_UPGRADE = 16, /* Require the partner building on the monster hut lot */
};

/* The 34 eight-byte slots end where town_map_variants begins. */
typedef struct TownBuildingSlotRectangle {
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 kind;
    u8 unk_05;
    u8 first_building_id;
    u8 second_building_id;
} TownBuildingSlotRectangle;

/* Selected town-map variant byte at 0x800D381A. */
extern u8 town_map_variant;
extern TownBuildingRecord town_building_records[67];
extern TownBuildingSlotRectangle town_building_slot_rectangles[TOWN_LOT_COUNT];
extern TownBuildingRecord town_map_variants[];

extern u16 building_map_grid_cells[];

extern CdReadCommand town_map_kind_5_default_resource;

extern CdReadCommand town_map_shared_second_resource;

/* The spawn list copiers pack an entry ID and an object set number into TownSpawnEntry.callback. */
enum SpawnKeyField {
    SPAWN_ENTRY_SOURCE_SHIFT = 8, /* Move the entry ID in the object set flags down to the low bits */
    SPAWN_ENTRY_INDEX_MASK = 0x3F, /* Keep the six entry bits from the object set before packing the callback key */
    SPAWN_SET_NUMBER_MASK = 0xFF, /* Keep the low byte of the object set index for the callback key */
};

/* The two scene list copiers measure a TownSpawnEntry in words. */
#define TOWN_SPAWN_WORDS 5 /* Copy one complete twenty-byte spawn record before patching its key */

#endif
