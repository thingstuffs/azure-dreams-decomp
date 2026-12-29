#ifndef DUNGEON_LEVEL_ROOM_COUNT_DATA_H
#define DUNGEON_LEVEL_ROOM_COUNT_DATA_H

#include "common.h"

/* Signed room count at 0x8008146E, shared by generation and room queries. */
extern s16 dungeon_room_count;

/* Room count required to exclude the player room when Garuda or Picket relocates. */
enum RelocationRoomLimit {
    RELOCATION_MIN_ROOMS_TO_AVOID = 2, /* Reject the player’s room if the dungeon contains another room */
};

#endif
