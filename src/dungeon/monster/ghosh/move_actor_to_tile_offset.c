#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/tile_object.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Reposition the current object using an indexed offset from the reference coordinates. */
void move_actor_to_tile_offset(s32 offset_index) {
    u8 offsets[6][2] = { { 1, 244 }, { 8, 248 }, { 8, 249 }, { 6, 7 }, { 248, 248 }, { 1, 242 } };
    s32 old_tile_mask;
    u8 *xy_offset;
    ObjectPosition *position;
    SpriteFrameState *object;
    SpriteFrameState *origin;
    ObjectNodeHeader *state;
    ActorRecord *status;
    s32 status_flags;
    s32 x;
    s32 y;
    s32 updated_y;

    state = ghosh_actor_node;
    object = state->sprite;
    old_tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    status = NODE_BODY(state);
    position = state->position;
    object->flags &= ~SPRITE_HIDDEN;
    x = object->tile_x;
    y = object->tile_y;
    if (status->creature.state_flags & ACTOR_PLAYER_SIDE) {
        old_tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, old_tile_mask);
    origin = &reference_tile_object;
    xy_offset = offsets[offset_index];
    object->tile_x = origin->tile_x + xy_offset[0];
    object->tile_y = origin->tile_y + xy_offset[1];
    set_record_integer_tile_center(position, object->tile_x, object->tile_y);
    status_flags = status->creature.state_flags;
    x = object->tile_x;
    updated_y = object->tile_y;
    if (status_flags & ACTOR_PLAYER_SIDE) {
        set_tile_flags_or_count_occupant(x, updated_y, TILE_PLAYER_SIDE_COUNT_MASK);
    } else {
        set_tile_flags_or_count_occupant(x, updated_y, TILE_OTHER_SIDE_COUNT_MASK);
    }
}
