#include "shared/entity.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/troll/troll_jump_arc_to_tile_and_end_turn.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"

/* Animate movement to the target tile and finalize the actor when the timer expires. */
void troll_jump_arc_to_tile_and_end_turn(ActorRecord *animation, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *actor) {
    s32 state;
    s32 arc_ticks;
    s32 target_x;
    s32 world_x;
    s32 height;
    s32 arc_offset;
    s32 world_y;
    s32 next_arc_ticks;
    s32 ticks_left;
    s32 actor_flags;
    u16 coord_result;
    DungeonGlobalStatus *global_base;

    state = animation->action_phase;
    switch (state) {
    case 0:
        animation->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        animation->unk_9E = 5;
        animation->unk_A0.value = 0;
        animation->action_phase++;
                        /* fall through */
    case 1:
        arc_ticks = animation->unk_9E;
        animation->height_offset.value -= animation->unk_A0.value;
        if (arc_ticks != 0) {
            target_x = tile->tile_x;
            world_x = motion->x.w.i;
            target_x <<= 6;
            world_x -= 0x20;

            motion->velocity_x.v =
                ((target_x - world_x) << 16) / arc_ticks;

            world_y = motion->y.w.i;
            world_y -= 0x20;
            motion->velocity_y.v =
                (((tile->tile_y << 6) - world_y) << 16) /
                animation->unk_9E;

            animation->unk_A0.value =
                (-rsin(animation->unk_9E * 0x199)) << 10;
        }

        height = animation->height_offset.value;
        arc_offset = animation->unk_A0.value;
        next_arc_ticks = (u16)animation->unk_9E;
        height += arc_offset;
        next_arc_ticks -= 1;
        animation->unk_9E = next_arc_ticks;
        animation->height_offset.value = height;
        if ((next_arc_ticks << 16) < 0) {
            animation->height_offset.value = 0;
            animation->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            animation->action_phase++;
        }
                        /* fall through */
    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            animation->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, tile->tile_x, tile->tile_y);
            animation->action_phase++;
        }
        break;
    default:
        break;
    }

    ticks_left = (u16)animation->action_timer - 1;
    animation->action_timer = ticks_left;
    if ((ticks_left << 16) > 0) {
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, tile->tile_x, tile->tile_y);
    spend_actor_mp(actor, 4);
    advance_status_timers(actor);

    global_base = &g_dungeon_status;
    if (global_base->activity_counts.parts.pending_movement_count != 0) {
        (*(u16 *)&global_base->activity_counts.parts.pending_movement_count)--;
    }

    actor_flags = actor->flags1C;
    if (actor_flags & 0x2000) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & 0x410)) {
        if (actor_flags & 0x20000) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                tile->tile_x,
                tile->tile_y,
                reference_tile_object.tile_position.parts.tile_x,
                reference_tile_object.tile_position.parts.tile_y,
                &coord_result);
        }
    }
    if ((check_actor_floor_trap(tile, actor) << 16) > 0) {
        animation->unk_8C.handler = update_troll_behavior;
        on_actor_status_updated(actor);
    }
}
