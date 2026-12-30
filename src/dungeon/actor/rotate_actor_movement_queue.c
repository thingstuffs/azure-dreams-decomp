#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "sdk/libc.h"



#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/tile.h"

/* Rotates queued coordinates into the current position and updates tile flags. */
void rotate_actor_movement_queue(SpriteFrameState *sprite, ActorRecord *actor) {
    s32 clear_mask;
    s32 set_mask;
    s32 no_occupancy;
    u8 next_x;
    u8 next_y;

    if (actor->creature.movement_queue_state & PATH_LENGTH_MASK) {
        no_occupancy = get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY);
        if (no_occupancy == 0) {
            s32 state_flags;
            u8 tile_x;
            u8 tile_y;

            state_flags = actor->creature.state_flags;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, clear_mask);
        }
        next_x = actor->creature.path_x[0];
        next_y = actor->creature.path_y[0];
        memmove(actor->creature.path_x, actor->creature.path_x + 1, 0xF);
        actor->creature.path_x[actor->creature.movement_queue_state - 1] = sprite->tile_x;
        actor->creature.path_y[actor->creature.movement_queue_state - 1] = sprite->tile_y;
        sprite->tile_x = next_x;
        sprite->tile_y = next_y;
        actor->creature.ground_height = actor->creature.action_param;
        actor->creature.facing =  actor->creature.movement_facing;
        if (no_occupancy == 0) {
            s32 state_flags;
            u8 tile_x;
            u8 tile_y;

            state_flags = actor->creature.state_flags;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            set_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (state_flags & ACTOR_PLAYER_SIDE) {
                set_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            set_tile_flags_or_count_occupant(tile_x, tile_y, set_mask);
        }
        actor->creature.action_param = 0;
    }
}
