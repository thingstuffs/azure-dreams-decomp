#ifndef DUNGEON_LEVEL_TILE_FLAGS_H
#define DUNGEON_LEVEL_TILE_FLAGS_H

#include "common.h"
#include "dungeon/level/map_cell_flags.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
s16 check_neighbor_tile_blocking(u32 direction_bits, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* From world x and y, check the tile ahead. Return 0 for a faceless cell, otherwise 1 if blocked or the sampled
 * height exceeds 0x200, else 0. */
s16 is_next_tile_blocked_or_without_floor(u16 x, u16 y, s16 height, s16 direction_bits);

/* Search the actor ring after entry for a targetable actor on this tile. Exclude entry and return null if none
 * qualifies. */
struct ActorRecord *find_eligible_entry_at_coordinates(struct ActorRecord *entry,
                                                       s32 input_x, s32 input_y);

#endif
