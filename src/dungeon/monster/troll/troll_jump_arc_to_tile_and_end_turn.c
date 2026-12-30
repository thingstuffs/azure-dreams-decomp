#include "shared/direction.h"
#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/troll/troll_jump_arc_to_tile_and_end_turn.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Steer Troll along a sine arc to the tile centre. When the action timer expires, pay the step cost, advance
 * statuses and check for a trap. */
void update_troll_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    s32 arc_ticks;
    s32 target_x;
    s32 world_x;
    s32 height;
    s32 arc_offset;
    s32 world_y;
    s32 next_arc_ticks;
    s32 actor_flags;
    u16 facing_flags;
    DungeonGlobalStatus *dungeon_status;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        arc_ticks = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (arc_ticks != 0) {
            target_x = sprite->tile_x;
            world_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            world_x -= TILE_SIZE / 2;

            position->velocity_x.v =
                ((target_x - world_x) << 16) / arc_ticks;

            world_y = position->y.w.i;
            world_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - world_y) << 16) /
                body->action_count;

            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height = body->height_offset.value;
        arc_offset = body->action_work.height;
        height += arc_offset;
        next_arc_ticks = --body->action_count;
        body->height_offset.value = height;
        if (next_arc_ticks < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fall through */
    case ACTOR_HOP_LAND:
        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }
        break;
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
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
            actor->creature.facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &facing_flags);
        }
    }
    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_troll_turn;
        on_actor_status_updated(actor);
    }
}
