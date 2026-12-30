#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor.h"
#include "common.h"
#include "shared/direction.h"
#include "shared/actor_action_flags.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/monster/barong.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/monster/barong_action_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates an actor's arcing move to its tile and finishes the action when its timer expires. */
void update_barong_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height_offset;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 facing_flags;
    DungeonGlobalStatus *action_globals;
    u8 *idle_anims;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF: {
        u8 *phase_anims;

        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        phase_anims = barong_jump_takeoff_frames;
        SELECT_VIEW_FRAMES(sprite, phase_anims, actor->creature.facing);
        sprite->scale_y = ONE;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_count = HOP_FRAMES;
        body->action_data.height = 0;
        body->action_phase++;
    }
                        /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = position->x.w.i;
            target_x <<= TILE_SHIFT;
            pos_x -= TILE_SIZE / 2;
            position->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = position->y.w.i;
            pos_y -= TILE_SIZE / 2;
            position->velocity_y.v =
                ((tile_origin(sprite->tile_y) - pos_y) << 16) /
                body->action_count;

            body->action_data.height =
                (-rsin(body->action_count * (ANGLE_HALF_TURN / HOP_FRAMES))) << 10;
        }

        height_offset = body->height_offset.value;
        arc_offset = body->action_data.height;
        height_offset += arc_offset;
        next_move_ticks = --body->action_count;
        body->height_offset.value = height_offset;
        if (next_move_ticks < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->creature.state_flags |= ACTOR_GROUNDED;
            body->action_phase++;
        }
                        /* fallthrough */
    case ACTOR_HOP_LAND: {
        u8 *phase_anims;

        if (actor->creature.state_flags & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            phase_anims = barong_jump_landing_frames;
            SELECT_VIEW_FRAMES(sprite, phase_anims, actor->creature.facing);
            sprite->scale_y = ONE * 3 / 4;
            body->action_phase++;
        }
    } break;
    case ACTOR_HOP_RECOVER:
        idle_anims = barong_direction_frames;
        if (sprite->frameTable != idle_anims) {
            SELECT_VIEW_FRAMES(sprite, idle_anims, actor->creature.facing);
            sprite->scale_y = ONE;
        }
        break;
    }

    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    sprite->scale_y = ONE;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 3);
    advance_status_timers(actor);

    action_globals = &g_dungeon_status;
    if (action_globals->activity_counts.parts.pending_movement_count != 0) {
        action_globals->activity_counts.parts.pending_movement_count--;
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
                    sprite->tile_x,
                    sprite->tile_y,
                    reference_tile_object.tile_x,
                    reference_tile_object.tile_y,
                    &facing_flags);
            }
        }
    }

    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_barong_turn;
        on_actor_status_updated(actor);
    }
}
