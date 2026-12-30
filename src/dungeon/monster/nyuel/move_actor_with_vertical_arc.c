#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/direction.h"
#include "dungeon/actor.h"
#include "dungeon/monster/nyuel.h"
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
#include "dungeon/monster/nyuel_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Start Nyuel's six-count hop on a step to frame one, animation completion or an offscreen update. At action
 * timeout, charge a base 3/256 MP, advance statuses and check for a trap. */
void update_nyuel_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    u16 facing_aux;
    s32 move_ticks;
    s32 x_delta;
    s32 axis_pos;
    s16 next_move_ticks;
    s32 actor_flags;
    DungeonGlobalStatus *counter_base;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!((sprite->frame_index == 1 &&
               (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            break;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = 6;
        body->action_work.height = 0;
        body->action_phase++;
                        /* fall through */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_work.height;
        if (move_ticks != 0) {
            x_delta = sprite->tile_x;
            axis_pos = position->x.w.i;
            x_delta <<= TILE_SHIFT;
            axis_pos -= TILE_SIZE / 2;
            x_delta -= axis_pos;
            x_delta <<= 16;
            position->velocity_x.v = x_delta / move_ticks;
            axis_pos = position->y.w.i - TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - axis_pos) << 16) /
                body->action_count;
            body->action_work.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / 6))) << 9;
        }
        body->height_offset.value += body->action_work.height;
        next_move_ticks = --body->action_count;
        if (next_move_ticks < 0) {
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
            SELECT_VIEW_FRAMES(sprite, nyuel_idle_direction_frames, actor->creature.facing);
            body->action_phase++;
        }

        break;
    default:
        break;
    }
    body->action_timer--;
    if (body->action_timer <= 0) {
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        spend_actor_mp(actor, 3);
        advance_status_timers(actor);

        counter_base = &g_dungeon_status;
        if (counter_base->activity_counts.parts.pending_movement_count != 0) {
            counter_base->activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->creature.action_flags & ACTOR_ACTION_PENDING) {
                actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->creature.facing = get_rounded_facing_and_rounding_flag(
                    sprite->tile_x, sprite->tile_y,
                    reference_tile_object.tile_x, reference_tile_object.tile_y, &facing_aux);
            }
        }
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_nyuel_turn;
            on_actor_status_updated(actor);
        }
    }
}
