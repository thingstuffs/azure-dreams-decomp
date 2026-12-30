#include "common.h"
#include "shared/vector.h"
#include "dungeon/level.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo/command_ticks_data.h"
#include "dungeon/player/object.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Shows Beldo and puts it on a tile diagonal to the player, moving its tile occupancy along. */
void shift_beldo_entity_tile(s32 offset_index) {
    SignedPair16 offsets[1] = { { 1, -1 } };
    ObjectNodeHeader *object = beldo_active_entity;
    ActorRecord *actor = NODE_BODY(object);
    SpriteFrameState *sprite = object->sprite;
    ObjectPosition *position = object->position;

    sprite->flags &= ~SPRITE_HIDDEN;
    update_map_cell_flags_with_item_limit(
        sprite->tile_x, sprite->tile_y,
        (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

    sprite->tile_x = reference_tile_object.tile_x + offsets[offset_index].x;
    sprite->tile_y = reference_tile_object.tile_y + offsets[offset_index].y;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                     (actor->creature.state_flags & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK
                                                                                       : TILE_OTHER_SIDE_COUNT_MASK);
}
