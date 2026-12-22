#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"
#include "dungeon/monster/manoeva/direction_frames.h"

#include "dungeon/monster/manoeva.h"

/* Advance movement toward the target tile and finish the action when its timer expires. */
void hop_manoeva_to_tile(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    u16 target_distance;
    s16 move_ticks;
    u16 timer_next;
    u8 phase;
    s32 actor_flags;
    s32 tile_delta;
    s32 axis_pos;
    DungeonGlobalStatus *action_counter;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        timer_next = action->unk_9E - 1;
        action->unk_9E = timer_next;
        if ((s16)timer_next > 0) {
            break;
        }

        sprite->frameTable = manoeva_hop_launch_frames;
        select_sprite_entry(
            sprite,
            manoeva_hop_launch_frames[VIEW_DIRECTION(actor->facing)],
            0);
        action->action_state_flags |= 8;
        actor->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        action->unk_9E = 5;
        action->unk_A0.value = 0;
        action->action_phase++;
                        /* fallthrough */

    case 1:
        action->height_offset.value -= action->unk_A0.value;
        move_ticks = (action->unk_9E);
        if (move_ticks != 0) {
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
                (tile_delta << 16) / action->unk_9E;
            action->unk_A0.value =
                (-rsin(action->unk_9E * 0x199)) << 9;
        }

        action->height_offset.value += action->unk_A0.value;
        timer_next = action->unk_9E - 1;
        action->unk_9E = timer_next;
        if ((s16)timer_next < 0) {
            action->height_offset.value = 0;
            action->action_state_flags &= 0xFFF7;
            actor->flags1C |= ACTOR_GROUNDED;
            action->action_phase++;
        }
                        /* fallthrough */

    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            action->action_state_flags &= 0xFFF7;
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x,
                          sprite->tile_y);

            sprite->frameTable = manoeva_hop_landing_frames;
            select_sprite_entry(
                sprite,
                manoeva_hop_landing_frames[VIEW_DIRECTION(actor->facing)],
                0);
            action->action_phase++;
        }
        break;
    }

    timer_next = action->action_timer - 1;
    action->action_timer = timer_next;
    if ((s16)timer_next <= 0) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x,
                      sprite->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);

        action_counter = &g_dungeon_status;
        if (action_counter->activity_counts.parts.pending_movement_count != 0) {
            action_counter->activity_counts.parts.pending_movement_count--;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PLAYER_SIDE) {
            if (actor->action_flags & ACTOR_ACTION_PENDING) {
                actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            }
        } else if (!(actor_flags & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            if (actor_flags & ACTOR_PLAYER_AWARE) {
                actor->facing =
                    get_rounded_facing_and_rounding_flag(sprite->tile_x,
                                  sprite->tile_y,
                                  reference_tile_object.tile_x, reference_tile_object.tile_y, &target_distance);
            }
        }

        if (check_actor_floor_trap(sprite, actor) > 0) {
            action->unk_8C.handler = manoeva_action_resume_address;
            on_actor_status_updated(actor);
        }
    }
}
