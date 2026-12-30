#include "shared/entity.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "dungeon/monster/saber_frames.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/saber.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"

/* Move Saber one path tile, hopping only for an uphill step on screen outside fast turns. Divide eight ticks by the
 * path length, or use zero on fast turns. */
void advance_entity_along_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor) {
    s32 next_x;
    s32 next_y;
    s32 step_count;
    s32 tile_mask;
    s16 heading;
    s16 move_result;
    s16 x;
    s32 y;

    if ((s8)actor->creature.movement_queue_state <= 0) {
        return;
    }

    if (body->action_id != ACTOR_STATE_WALK) {
        body->height_offset.value = 0;
        position->velocity_z.v = 0;
        body->fall_ticks = 0;
    }

    if (actor->creature.movement_queue_state <= actor->creature.action_param) {
        return;
    }

    if (sprite->frameTable != saber_move_direction_frames) {
        SELECT_VIEW_FRAMES(sprite, saber_move_direction_frames, actor->creature.facing);
    }

    x = sprite->tile_x;
    y = sprite->tile_y;
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    update_map_cell_flags_with_item_limit(x, y, tile_mask);

    heading = get_rounded_facing_and_rounding_flag(
        x,
        y,
        actor->creature.path_x[actor->creature.action_param],
        actor->creature.path_y[actor->creature.action_param],
        &body->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, sprite, actor, HEIGHT_STEP);

    sprite->tile_x =
        actor->creature.path_x[actor->creature.action_param];
    tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
    sprite->tile_y =
        actor->creature.path_y[actor->creature.action_param];
    actor->creature.action_param++;

    next_x = sprite->tile_x;
    next_y = sprite->tile_y;

    if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
        tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
    }
    set_tile_flags_or_count_occupant(next_x, next_y, tile_mask);

    actor->creature.facing = heading;
    if (move_result == MOVE_UP) {
        if (!(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_monster_hop_to_tile_from_ground(body, position, sprite, actor);
            body->action_callback.handler = NULL;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = NULL;
        }
    } else {
        body->action_id = ACTOR_STATE_WALK;
        body->action_callback.handler = NULL;
    }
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
