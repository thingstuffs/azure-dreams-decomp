#ifndef DUNGEON_LEVEL_TILE_FLAGS_H
#define DUNGEON_LEVEL_TILE_FLAGS_H

#include "common.h"
#include "dungeon/level/map_cell_flags.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
s16 check_neighbor_tile_blocking(u32 direction_bits, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

/* Return whether the tile ahead in the given direction is blocked or has no floor. x and y are world coordinates. */
s16 is_next_tile_blocked_or_without_floor(u16 x, u16 y, s16 height, s16 direction_bits);

/* Finds an eligible actor at a map tile. */
struct ActorRecord *find_eligible_entry_at_coordinates(struct ActorRecord *entry,
                                                      s32 input_x, s32 input_y);

#endif
