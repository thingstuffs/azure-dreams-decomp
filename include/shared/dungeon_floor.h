#ifndef SHARED_DUNGEON_FLOOR_H
#define SHARED_DUNGEON_FLOOR_H
#include "common.h"

/* Dungeon floor state. The two objects below are separate, not fields of one struct. */

/* A floor state flag word; its bits are tested, set and cleared. */
extern int dungeon_floor_flags;

/* dungeon_rooms is the floor's room table, 0x14-byte records indexed by a room number. A room number is a map
 * cell: the corridor builder connect_rooms_with_corridor walks cells as idx % generation_room_columns and idx /
 * generation_room_columns and joins room rectangles. Tiles and actors carry an s8 room index, -1 = none. */
/* A room entry carries tile coordinates and the selector used for routing. */
typedef struct DungeonRoomEntry {
    unsigned char x;
    unsigned char y;
    short kind;
} DungeonRoomEntry;

/* One room rectangle in the current floor room table; generation routines populate it.
 * Tile and actor room indices select these entries. An index of -1 means no room. */
typedef struct DungeonRoom {
    /* 0x00 */ unsigned short x; /* room rectangle starting column, in map tiles */
    /* 0x02 */ unsigned short y; /* room rectangle starting row, in map tiles */
    /* 0x04 */ unsigned short w; /* room rectangle width, in map tiles */
    /* 0x06 */ unsigned short h; /* room rectangle height, in map tiles */
    /* 0x08 */ unsigned short base_height;
    /* 0x0A */ short active; /* nonzero when this generation cell contains a real room */
    /* 0x0C */ unsigned short flags; /* room state bits; ROOM_HOLY_BEAM while a holy item protects the room: actors not on the side of the player keep out */
    /* 0x0E */ short entry_count;
    /* 0x10 */ DungeonRoomEntry *entries;
} DungeonRoom; /* size 0x14 */

extern DungeonRoom dungeon_rooms[];


/* Resident generation state at 0x80081468. The recorded floor and room
 * count also have their own link symbols at offsets four and six. */
typedef struct DungeonFloorGenerationState {
    int seed;
    short floor_number;
    short room_count;
} DungeonFloorGenerationState;

extern DungeonFloorGenerationState floor_generation_state;
extern s16 current_dungeon_floor;

#define DUNGEON_TOP_FLOOR 40 /* the last floor of the story: the ending starts there */

/* GameState.dungeon_mode_state. */
enum DungeonMode {
    DUNGEON_MODE_STORY = 0,
    DUNGEON_MODE_FIRST_VISIT = 1, /* the first floor of the first visit: its own room without monsters or items, and several actions are refused */
    DUNGEON_MODE_SECOND_TOWER = 2        /* the way in is on floor 2 after the ending (try_add_second_tower_entry): tile sets and monsters by chance, no story events, more kinds of items */
};
/* Story floor whose generation keeps object slot zero for Beldo while F_veldil_dungeon_deatta is clear. */
enum { BELDO_ENCOUNTER_FLOOR = 31 };

#endif
