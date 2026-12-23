#include "dungeon/monster/snowman_hop_data.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/snowman_frames.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"

/* Updates a timed movement arc, its animations, and the actor's completion state. */
void update_timed_movement_arc(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 move_ticks;
    s32 target_x;
    s32 pos_x;
    s32 height;
    s32 arc_offset;
    s32 pos_y;
    s32 next_move_ticks;
    s32 actor_flags;
    u16 direction_aux;
    DungeonGlobalStatus *globals;

    switch (body->action_phase) {
    case ACTOR_HOP_TAKE_OFF:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        sprite->frameTable = snowman_slot_b_hop_direction_frames;
        select_sprite_entry(
            sprite,
            snowman_slot_b_hop_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->flags1C &= ~ACTOR_GROUNDED;
        body->action_count = 5;
        body->action_data.height = 0;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_HOP_AIRBORNE:
        move_ticks = body->action_count;
        body->height_offset.value -= body->action_data.height;
        if (move_ticks != 0) {
            target_x = sprite->tile_x;
            pos_x = motion->x.w.i;
            target_x <<= 6;
            pos_x -= TILE_SIZE / 2;

            motion->velocity_x.v = ((target_x - pos_x) << 16) / move_ticks;

            pos_y = motion->y.w.i;
            pos_y -= TILE_SIZE / 2;
            motion->velocity_y.v =
                (((sprite->tile_y << 6) - pos_y) << 16) /
                body->action_count;

            body->action_data.height =
                (-rsin(body->action_count * 0x199)) << 10;
        }

        height = body->height_offset.value;
        arc_offset = body->action_data.height;
        height += arc_offset;
        next_move_ticks = --body->action_count;
        body->height_offset.value = height;
        if (next_move_ticks < 0) {
            body->height_offset.value = 0;
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            actor->flags1C |= ACTOR_GROUNDED;
            body->action_phase++;
        }

    /* fallthrough */
    case ACTOR_HOP_LAND:
        if (actor->flags1C & ACTOR_GROUNDED) {
            body->action_state_flags &= ~ACTION_NO_GRAVITY;
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            sprite->frameTable = snowman_slot_b_landing_direction_frames;
            select_sprite_entry(
                sprite,
                snowman_slot_b_landing_direction_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_phase++;
        }
        break;

    case ACTOR_HOP_RECOVER:
        if (sprite->frameTable == snowman_frame_set_5) {
            break;
        }
        sprite->frameTable = snowman_frame_set_5;
        select_sprite_entry(
            sprite,
            snowman_frame_set_5[VIEW_DIRECTION(actor->facing)],
            0);
        break;
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return;
    }

    motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    globals = &g_dungeon_status;
    if (globals->activity_counts.parts.pending_movement_count != 0) {
        globals->activity_counts.parts.pending_movement_count--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x,
                sprite->tile_y,
                reference_tile_object.tile_x,
                reference_tile_object.tile_y,
                &direction_aux);
        }
    }
    if (check_actor_floor_trap(sprite, actor) > 0) {
        body->action_callback.handler = update_snowman_behavior;
        on_actor_status_updated(actor);
    }
}
