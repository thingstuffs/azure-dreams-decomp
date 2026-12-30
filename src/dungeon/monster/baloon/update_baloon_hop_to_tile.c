#include "dungeon/monster/baloon_frames.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor.h"
#include "dungeon/monster/baloon.h"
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
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Hops Baloon to its tile without gravity and shows the landing pose; when the action timer runs out, centers
 * Baloon, spends the step's MP and checks for a trap. */
void update_baloon_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u16 facing_flags;
    s32 target_x;
    s32 x_offset;
    s32 y_offset;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        body->tail.scratch.baloon.timer++;
        if (body->tail.scratch.baloon.timer < 2) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, baloon_hop_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->tail.scratch.baloon.timer = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        body->height_offset.value -= body->action_data.height;
        if (body->tail.scratch.baloon.timer != 0) {
            target_x = tile_origin(sprite->tile_x);
            x_offset = position->x.w.i - TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - x_offset) << 16) / body->tail.scratch.baloon.timer;
            y_offset = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - y_offset) << 16) /
                body->tail.scratch.baloon.timer;
            body->action_data.height =
                (-rsin(body->tail.scratch.baloon.timer * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }
        body->height_offset.value += body->action_data.height;
        body->tail.scratch.baloon.timer--;
        if (body->tail.scratch.baloon.timer < 0) {
            body->height_offset.parts.high = -16;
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
            SELECT_VIEW_FRAMES(sprite, baloon_landing_direction_frames, actor->creature.facing);
            body->action_phase++;
        }
        break;
        break;
    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable != baloon_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, baloon_direction_frames, actor->creature.facing);
            body->action_count = 0;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer <= 0) {
        s32 actor_flags;

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, MP_PER_STEP_OR_WAIT);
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
            body->action_callback.handler = update_baloon_turn;
            on_actor_status_updated(actor);
        }
    }
}
