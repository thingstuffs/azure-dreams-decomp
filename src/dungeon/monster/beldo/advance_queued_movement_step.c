#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/level.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/data.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Advances a queued movement step and updates position, direction, and timing. */
void advance_queued_movement_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_mask;
    s32 step_count;
    s32 old_x;
    s32 old_y;

    if ((s8)actor->movement_queue_state <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (sprite->frameTable != beldo_frame_set_1) {
        sprite->frameTable = beldo_frame_set_1;
        select_sprite_entry(
            sprite,
            beldo_frame_set_1[VIEW_DIRECTION(actor->facing)],
            0);
        sprite->frame_ticks = 1;
        body->action_work.parts.high = 0;
        body->action_count = 0;
    }

    if (sprite->tile_x == actor->path_x[actor->action_param] &&
        sprite->tile_y == actor->path_y[actor->action_param]) {
        u16 remaining_offset = actor->ground_height;
        body->height_offset.parts.high += 0x20;
        actor->ground_height = remaining_offset - 0x20;
        actor->action_param++;
    } else {
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

        sprite->tile_x =
            actor->path_x[actor->action_param];
        sprite->tile_y =
            actor->path_y[actor->action_param];
        actor->action_param++;

        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);

        actor->facing =
            get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                          sprite->tile_y, &body->action_state_flags);
    }
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
