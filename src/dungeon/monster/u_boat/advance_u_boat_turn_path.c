#include "dungeon/monster/u_boat_frames.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/monster/dragon/display_orientation.h"
#include "shared/entity.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/barong.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/monster/u_boat.h"
#include "engine/entity.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item/position.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/monster/action_entries.h"

/* Takes the next tile of U-Boat's path, submerged or not. Submerged it keeps its frames and claims no tile. */
void advance_u_boat_turn_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 tile_flags;
    s32 direction;
    s16 move_result;
    s16 effect_status;
    s16 old_x_early;
    s16 old_x;
    s16 old_y;
    s32 step_count;

    if (((s8)actor->creature.movement_queue_state > 0) &&
        (actor->creature.movement_queue_state > actor->creature.action_param)) {
        if ((body->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) &&
            (sprite->frameTable != uboat_direction_frames)) {
            SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
            if (body->tail.scratch.u_boat.sprite_copy_count == 0) {
                create_owner_linked_directional_object(body, position, sprite);
            }
        }
        old_x_early = sprite->tile_x;
        old_y = sprite->tile_y;
        effect_status = get_entity_effect_value(&actor->creature, STATUS_NO_TILE_OCCUPANCY);
        old_x = old_x_early;
        if (effect_status == 0) {
            s32 tile_x;
            s32 tile_y;
            s32 actor_flags;
            s32 tile_mask;

            tile_x = old_x;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            actor_flags = actor->creature.state_flags;
            tile_y = old_y;
            if (actor_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }
        direction = get_rounded_facing_and_rounding_flag(old_x, old_y,
                                                         actor->creature.path_x[actor->creature.action_param],
                                                         actor->creature.path_y[actor->creature.action_param],
                                                         &body->action_state_flags);
        move_result = check_movement_clearance_and_height(direction, sprite, actor, HEIGHT_STEP);
        sprite->tile_x = actor->creature.path_x[actor->creature.action_param];
        sprite->tile_y = actor->creature.path_y[actor->creature.action_param];
        actor->creature.action_param++;
        if (effect_status == 0) {
            s32 new_x;
            s32 new_y;

            tile_flags = TILE_OTHER_SIDE_COUNT_MASK;
            new_x = sprite->tile_x;
            new_y = sprite->tile_y;
            if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_flags = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            set_tile_flags_or_count_occupant(new_x, new_y, tile_flags);
        }
        actor->creature.facing = direction;
        if (move_result == MOVE_UP && (body->tail.scratch.u_boat.submerged == U_BOAT_SURFACED) &&
            !(g_dungeon_status.flags & TURN_FAST) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            begin_monster_hop_to_tile(body, position, sprite, actor);
            body->action_callback.handler = NULL;
            actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = NULL;
            actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        }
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
}
