#ifndef TOWN_MAP_VARIANT_DATA_H
#define TOWN_MAP_VARIANT_DATA_H

#include "common.h"
#include "engine/scene/command_words.h"

/* TownSpawnEntry.flags. The lists are data of the scenes. A list may offer several entries for one place: they stand one after
 * the other, the first one whose bit agrees is spawned, and the rest up to the one with TOWN_SPAWN_GROUP_END is skipped. */
enum TownSpawnFlags {
    TOWN_SPAWN_WHILE_CLEAR = 0x1,  /* spawned while resident bit bitmap_bit is clear; without it, while that is set */
    TOWN_SPAWN_DOOR_REVERSED = 0x8, /* a door: the result of check_door_status_inverted is the opposite */
    TOWN_SPAWN_OUT_OF_VIEW = 0x10, /* spawned and kept outside the view too */
    TOWN_SPAWN_HIGH = 0x20,        /* the ground is looked for from 192 units up, not from 64 */
    TOWN_SPAWN_GROUP_END = 0x40,
    TOWN_SPAWN_LIST_END = 0x80,    /* follows the last entry */
    TOWN_SPAWN_END_MASK = 0xC0
};

/* The entry walker passes these twenty-byte records to the town object spawner. */
typedef struct TownSpawnEntry {
    u8 active; /* its address is saved so object cleanup can clear it */
    u8 flags; /* enum TownSpawnFlags */
    s16 bitmap_bit;
    u8 facing_index;
    u8 state_94;
    u8 state_95;
    u8 variant;
    /* UNION: in the lists that populate_and_dispatch_entry_records copies, `active` of the source entry decides what the argument is.
     * An entry with it set holds a routine, which is called with the address of the output slot; no such entry was found in the
     * lists that the object sets name. Any other entry holds value: 0, a resource key (the copying routines write it), the script
     * of the object, or for a door the address of its InputRecord or of a table of them. So value is as wide as an address. */
    union { unsigned long value; void (*routine)(struct TownSpawnEntry *slot); } creation_argument;
    u32 callback_id; /* target address or tagged callback-table index; in the scripted key, the second resource */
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
    u8 type_flags;
    u8 kind;
    u8 slot_width;
    u8 slot_height;
    u8 partner_building_id;
    u8 linked_building_id;
    s16 availability_bit;
    s16 marked;
    TownRectangle position_entry;
} TownBuildingRecord;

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
extern TownBuildingSlotRectangle town_building_slot_rectangles[34];
extern TownBuildingRecord town_map_variants[];

extern u16 building_map_grid_cells[];

extern CdReadCommand town_map_kind_5_default_resource;

extern CdReadCommand town_map_shared_second_resource;

#endif
