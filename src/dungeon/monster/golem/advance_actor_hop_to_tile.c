#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/direction.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/item.h"
#include "dungeon/monster/golem.h"
#include "sdk/libgte.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Advance the actor's hop to its tile and finish the motion when its timer expires. */
void update_golem_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u16 facing_flags;
    u32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_data.halves.low = 7;
        body->action_work.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_work.height;
        if (body->action_data.halves.low != 0) {
            s32 target_x;
            s32 current_x;
            s32 target_y;
            s32 current_y;

            target_x = tile_origin(sprite->tile_x);
            current_x = position->x.w.i - TILE_SIZE / 2;

            position->velocity_x.v =
                ((target_x - current_x) << 16) / body->action_data.halves.low;
            target_y = tile_origin(sprite->tile_y);
            current_y = position->y.w.i - TILE_SIZE / 2;

            position->velocity_y.v =
                ((target_y - current_y) << 16) / body->action_data.halves.low;
            body->action_work.height =
                (-rsin(body->action_data.halves.low * (ANGLE_HALF_TURN / 7))) << 9;
        }

        body->height_offset.value += body->action_work.height;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_data.halves.low--;
        if (body->action_data.halves.low < 0) {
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
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            body->action_phase++;
        }

    /* fallthrough */
    default:
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 5);
    advance_status_timers(actor);

    if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
        g_dungeon_status.activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->creature.state_flags;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else {
        if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_flags);
            }
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_golem_turn;
        on_actor_status_updated(actor);
    }
}
