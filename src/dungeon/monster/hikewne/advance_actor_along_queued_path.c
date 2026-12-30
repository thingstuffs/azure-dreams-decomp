#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_status.h"
#include "dungeon/level.h"
#include "dungeon/monster/hikewne_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/monster/hikewne.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"

/* Advances the actor along its queued path and updates movement timing. */
void advance_actor_along_queued_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                     ActorRecord *actor) {
    s32 step_count;
    u8 *anim_table;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s32 occupancy_mask;
    s32 ground_height;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }
    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    anim_table = sprite->frameTable;
    if (anim_table != hikewne_direction_frames && anim_table != hikewne_alt_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, hikewne_direction_frames, actor->creature.facing);
    }

    if (sprite->tile_x == actor->creature.path_x[actor->creature.action_param] &&
        sprite->tile_y == actor->creature.path_y[actor->creature.action_param]) {
        ground_height = (u16)actor->creature.ground_height;
        body->height_offset.parts.high += 32;
        actor->creature.ground_height = ground_height - 32;
        actor->creature.action_param++;
    } else {
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        update_map_cell_flags_with_item_limit(old_x, old_y, occupancy_mask);

        sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
        sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param++;

        new_x = sprite->tile_x;
        new_y = sprite->tile_y;
        occupancy_mask = TILE_OTHER_SIDE_COUNT_MASK;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            occupancy_mask = TILE_PLAYER_SIDE_COUNT_MASK;
        }
        set_tile_flags_or_count_occupant(new_x, new_y, occupancy_mask);

        actor->creature.facing = get_rounded_facing_and_rounding_flag(
            old_x, old_y, sprite->tile_x, sprite->tile_y,
            &body->action_state_flags);
    }
    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = NULL;
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;

    if (g_dungeon_status.flags & TURN_FAST) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->creature.movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
