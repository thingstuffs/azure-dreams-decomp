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

/* Reposition the current entity relative to the origin using the selected offset. */
void relocate_multi_form_actor(s32 offset_index, s32 unused_1, s32 unused_2, s32 unused_3)
{
    s16 delta[2] = { 0, -12 };
    ObjectNodeHeader *object;
    ActorRecord *state;
    SpriteFrameState *sprite;
    void *motion;
    u8 *step;
    SpriteFrameState *origin;

    object = beldo_actor_nodes;
    state = NODE_BODY(object);
    sprite = object->sprite;
    motion = object->position;

    sprite->flags &= ~SPRITE_HIDDEN;

    update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                  (state->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

    origin = &reference_tile_object;
    step = (u8 *)&delta[offset_index * 2];
    sprite->tile_x = origin->tile_x + step[0];
    sprite->tile_y = origin->tile_y + step[2];

    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

    cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                  (state->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
}
