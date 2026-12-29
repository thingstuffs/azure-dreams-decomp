#ifndef SHARED_DUNGEON_FLOOR_H
#define SHARED_DUNGEON_FLOOR_H
#include "common.h"

/* Dungeon floor state. The two objects below are separate, not fields of one struct. */

/* Controls floor rules such as monster spawning and whether terrain can be flattened. */
extern int dungeon_floor_flags;

/* Generation fills dungeon_rooms with 0x14-byte rectangles indexed by grid cell. Divide the index by
 * generation_room_columns for the row and take the remainder for the column. Sprites store the room containing
 * their tile and actors store a route room, with -1 for none. */
/* A room entry carries tile coordinates and the selector used for routing. */
typedef struct DungeonRoomEntry {
    unsigned char x;
    unsigned char y;
    short kind;
} DungeonRoomEntry;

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

/* DungeonRoom.active distinguishes unused slots and generated room types. */
enum RoomActivity {
    ROOM_INACTIVE = 0, /* This slot holds no room */
    ROOM_ORDINARY = 1, /* A room without a special feature */
    ROOM_ITEM_TAG = 2, /* Use the same tag for a room with scattered items and for a room only marked for items */
    ROOM_MONSTER_DEN = 3, /* Mark the room selected for a monster den */
    ROOM_TRAPS = 4, /* Mark the room selected for trap placement */
};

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

/* Upper bounds for the saved dungeon floor and recorded floor progress. */
enum FloorProgressLimit {
    FLOOR_PROGRESS_MAX = 99, /* Keep the saved and deepest floor numbers at or below this floor */
    FLOOR_PROGRESS_LIMIT = 100, /* Clamp the floor number when it reaches this exclusive bound */
};

#endif
