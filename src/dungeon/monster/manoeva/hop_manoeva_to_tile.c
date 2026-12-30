#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/monster/manoeva/direction_frames.h"

#include "dungeon/monster/manoeva.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* After the windup, hop Manoeva along a sine arc to the tile centre. When the action timer expires, pay the step
 * cost, advance statuses and check for a trap. */
void update_manoeva_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    u16 facing_flags;
    s16 move_ticks;
    s32 actor_flags;
    s32 tile_delta;
    s32 axis_pos;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_count--;
        if (body->action_count > 0) {
            break;
        }

        SELECT_VIEW_FRAMES(sprite, manoeva_hop_launch_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fallthrough */

    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_work.height;
        move_ticks = body->action_count;
        if (move_ticks != 0) {
            tile_delta = sprite->tile_x << TILE_SHIFT;
            axis_pos = position->x.w.i;
            axis_pos -= TILE_SIZE / 2;
            tile_delta -= axis_pos;
            position->velocity_x.v = (tile_delta << 16) / move_ticks;

            axis_pos = position->y.w.i;
            tile_delta = tile_origin(sprite->tile_y);
            axis_pos -= TILE_SIZE / 2;
            tile_delta -= axis_pos;
            position->velocity_y.v =
                (tile_delta << 16) / body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 9;
        }

        body->height_offset.value += body->action_work.height;
        body->action_count--;
        if (body->action_count < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fallthrough */

    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x,
                                           sprite->tile_y);

            SELECT_VIEW_FRAMES(sprite, manoeva_hop_landing_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x,
                                       sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
        advance_status_timers(actor);

        dungeon_status = &g_dungeon_status;
        if (dungeon_status->activity_counts.parts.pending_movement_count != 0) {
            dungeon_status->activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x, sprite->tile_y, reference_tile_object.tile_x,
                                                         reference_tile_object.tile_y, &facing_flags);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_manoeva_turn;
            on_actor_status_updated(actor);
        }
    }
}
