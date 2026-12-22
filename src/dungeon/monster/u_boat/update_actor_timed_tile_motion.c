#include "dungeon/monster/u_boat_frames.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "dungeon/data.h"


#include "dungeon/monster/u_boat.h"
#include "dungeon/item.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"

/* Updates timed actor movement, landing animations, and the next action. */
void update_actor_timed_tile_motion(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 action_ticks;
    s32 actor_flags;
    u16 target_distance;
    s32 phase;
    u8 *anim_table_2;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        anim_table_2 = uboat_timed_motion_frames;

        sprite->frameTable = anim_table_2;
        select_sprite_entry(sprite,
            anim_table_2[VIEW_DIRECTION(actor->facing)],
            1);
        action->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->tail.scratch.u_boat.ticks = 5;
        action->unk_A4.value = 0;
        action->action_phase++;
                        /* fallthrough */
    case 1:
    {
        s32 move_ticks;
        s16 next_move_ticks;

        move_ticks = action->tail.scratch.u_boat.ticks;
        action->height_offset.value -= action->unk_A4.value;
        if (move_ticks != 0) {
            s32 tile_delta;
            s32 axis_pos;

            tile_delta = sprite->tile_x << 6;
            axis_pos = motion->x.w.i;
            axis_pos -= 0x20;
            tile_delta -= axis_pos;
            motion->velocity_x.v = (tile_delta << 16) / move_ticks;

            axis_pos = motion->y.w.i;
            tile_delta = sprite->tile_y << 6;
            axis_pos -= 0x20;
            tile_delta -= axis_pos;
            motion->velocity_y.v =
                (tile_delta << 16) / action->tail.scratch.u_boat.ticks;
            action->unk_A4.value =
                -rsin(action->tail.scratch.u_boat.ticks * 0x199) << 9;
        }

        action->height_offset.value += action->unk_A4.value;
        next_move_ticks = action->tail.scratch.u_boat.ticks - 1;
        action->tail.scratch.u_boat.ticks = next_move_ticks;
        if (next_move_ticks < 0) {
            action->height_offset.parts.high = -0x10;
            action->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }
    }
                        /* fallthrough */
    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            u8 *anim_table;

            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            anim_table = uboat_timed_motion_frames_alt;

            sprite->frameTable = anim_table;
            select_sprite_entry(sprite,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
            action->action_phase++;
        }
        break;
    case 3:
    {
        u8 *anim_table = uboat_default_frames;

        if (sprite->frameTable != anim_table) {
            sprite->frameTable = anim_table;
            select_sprite_entry(sprite,
                anim_table[VIEW_DIRECTION(actor->facing)],
                0);
            if (action->tail.scratch.u_boat.state == 0) {
                create_owner_linked_directional_object(action, motion, sprite);
            }
        }
    }
        break;
    }

    action_ticks = action->action_timer - 1;
    action->action_timer = action_ticks;
    if ((action_ticks << 16) > 0) {
        return;
    }

    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    spend_actor_mp(actor, 0x10);
    advance_status_timers(actor);

    if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
        g_dungeon_status.activity_counts.parts.pending_movement_count = (u16)g_dungeon_status.activity_counts.parts.pending_movement_count - 1;
    }
    actor_flags = actor->flags1C;

    if (actor_flags & ACTOR_PLAYER_SIDE) {
        if (actor->action_flags & ACTOR_ACTION_PENDING) {
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
    } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
        if (actor_flags & ACTOR_PLAYER_AWARE) {
            actor->facing = get_rounded_facing_and_rounding_flag(
                sprite->tile_x, sprite->tile_y,
                reference_tile_object.tile_x, reference_tile_object.tile_y, &target_distance);
        }
    }

    if (check_actor_floor_trap(sprite, actor) <= 0) {
        return;
    }
    action->unk_8C.handler = update_actor_turn_and_action;
    on_actor_status_updated(actor);
}
