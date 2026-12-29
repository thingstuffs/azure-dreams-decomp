#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Reveals Selfi, moves it to the tile at the chosen offset from the player and updates the occupancy of both tiles. */
void move_selfi_to_tile_offset(s32 offset_index) {
    const GhoshBossTileOffsets *offset_table;
    GhoshBossTileOffsets offsets;
    s32 old_cell_mask;
    s32 new_cell_mask;
    u8 *offset_bytes;
    SpriteFrameState *origin;
    u8 old_x;
    u8 old_y;
    u8 new_x;
    u8 new_y;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ActorRecord *actor;


    offset_table = ghosh_boss_tile_offsets;
    offsets = *offset_table;
    old_cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
    actor = NODE_BODY(ghosh_boss_node);
    sprite = ghosh_boss_node->sprite;
    position = ghosh_boss_node->position;
    sprite->flags &= ~SPRITE_HIDDEN;
    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        old_cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, old_cell_mask);
    origin = &reference_tile_object;
    offset_bytes = offsets.tile[offset_index];
    sprite->tile_x = origin->tile_x + offset_bytes[0];
    sprite->tile_y = origin->tile_y + offset_bytes[1];
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    new_x = sprite->tile_x;
    new_y = sprite->tile_y;
    new_cell_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        new_cell_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(new_x, new_y, new_cell_mask);
}
