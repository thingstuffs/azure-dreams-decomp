#ifndef TOWN_MAP_VARIANT_DATA_H
#define TOWN_MAP_VARIANT_DATA_H

#include "common.h"

/* The entry walker passes these twenty-byte records to the town object spawner. */
typedef struct TownSpawnEntry {
    u8 active; /* its address is saved so object cleanup can clear it */
    u8 flags;
    s16 bitmap_bit;
    u8 facing_index;
    u8 state_94;
    u8 state_95;
    u8 variant;
    u32 creation_argument; /* packed resource key; door spawns use an address-valued key */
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

/* Two scans add the slot offset to the game page before accessing
 * the pair at +0x33A4. Each step advances this address by two bytes. */
typedef struct TownBuildingSlotCursor {
    u8 pad_00[0x33A4];
    u8 building_id;
    u8 palette;
} TownBuildingSlotCursor;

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

extern u32 town_map_kind_5_default_resource[2];

extern u32 town_map_shared_second_resource[2];

#endif
