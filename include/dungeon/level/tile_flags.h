#ifndef DUNGEON_LEVEL_TILE_FLAGS_H
#define DUNGEON_LEVEL_TILE_FLAGS_H

#include "common.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
s16 check_neighbor_tile_blocking(u32 direction_bits, struct ObjectPosition *motion, struct SpriteFrameState *sprite);

/* Occupancy bits in the flag halfword at +4 of a six-byte map cell; map loading supplies the cells.
 * cycle_map_cell_flags sets these bits; update_map_cell_flags_with_item_limit clears them, retaining item occupancy
 * while count_floor_items_at_tile reports two or more entries. The other cell fields include encoded counters. */
enum TileFlags {
    TILE_HAS_OBJECT = 0x20, /* floor object/fixed-marker occupancy; neighboring-tile blockage checks include this bit */
    TILE_HAS_ITEM = 0x800, /* ground item occupancy; clearing is deferred while at least two items still occupy the tile */
};

void cycle_map_cell_flags(s16 x, s16 y, u16 flags);

/* Coordinates and height are passed in words and narrowed by the callee. */
s16 check_layer_offset_height(u16 x, u16 y, s16 height, s16 direction_bits);

/* Finds an eligible actor at a map tile. */
struct ActorRecord *find_eligible_entry_at_coordinates(struct ActorRecord *entry,
                                                      s32 input_x, s32 input_y);

#endif
