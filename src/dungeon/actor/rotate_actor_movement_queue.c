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
    s32 status_result;
    u8 next_x;
    u8 next_y;

    if (actor->movement_queue_state & PATH_LENGTH_MASK) {
        status_result = (s16) get_entity_effect_value(actor, STATUS_NO_TILE_OCCUPANCY);
        if (status_result == 0) {
            s32 flags;
            u8 tile_x;
            u8 tile_y;

            flags = actor->flags1C;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            clear_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (flags & ACTOR_PLAYER_SIDE) {
                clear_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, clear_mask);
        }
        next_x = actor->path_x[0];
        next_y = actor->path_y[0];
        memmove(actor->path_x, actor->path_x + 1, 0xF);
        actor->path_x[actor->movement_queue_state - 1] = sprite->tile_x;
        actor->path_y[actor->movement_queue_state - 1] = sprite->tile_y;
        sprite->tile_x = next_x;
        sprite->tile_y = next_y;
        actor->ground_height = actor->action_param;
        actor->facing =  actor->movement_facing;
        if (status_result == 0) {
            s32 flags;
            u8 tile_x;
            u8 tile_y;

            flags = actor->flags1C;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            set_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (flags & ACTOR_PLAYER_SIDE) {
                set_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            cycle_map_cell_flags(tile_x, tile_y, set_mask);
        }
        actor->action_param = 0;
    }
}
