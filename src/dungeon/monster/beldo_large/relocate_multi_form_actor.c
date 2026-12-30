#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/beldo_large.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Reveal the multi-form actor and move it twelve tiles toward smaller Y from the player, updating the map's tile
 * occupancy. */
void relocate_multi_form_actor(s32 offset_index) {
    SignedPair16 offsets[1] = { { 0, -12 } };
    ObjectNodeHeader *object = beldo_actor_node;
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
