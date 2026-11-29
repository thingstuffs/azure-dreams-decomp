#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/nyuel.h"

extern u8 nyuel_action_resume_address[];
extern u8 nyuel_frame_set[];

/* Updates decaying movement and tile alignment before advancing or finishing the action. */
void update_decaying_movement_and_alignment(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *tile_state, ActorRecord *actor_data) {
    s16 timer;
    s32 tracked_actor;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(actor_data);
        motion->velocity_x.v =
            dir_step_x[(actor_data->movement_facing >> 9) & 7] << 19;
        motion->velocity_y.v =
            dir_step_y[(actor_data->movement_facing >> 9) & 7] << 19;
        action->action_phase++;

        if (actor_data->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, tile_state, nyuel_frame_set);
            return;
        }
        if (tile_state->flags & 0x8000) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        if (actor_data->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer = 8;
        } else {
            timer = -1;
        }
        action->action_timer = timer;
                        /* fall through */

    case 1:
    {
        s32 velocity_x = motion->velocity_x.v;
        motion->velocity_x.v = velocity_x - velocity_x / 4;
    }
        {
            s32 velocity_y = motion->velocity_y.v;
            motion->velocity_y.v = velocity_y - velocity_y / 4;
        }
        if (action->action_timer > 0) {
            action->action_timer = action->action_timer - 1;
        } else if (tile_state->flags & 0x6000) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (actor_data->hp != 0) {
            action->action_timer = 8;
            action->action_phase++;
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        begin_actor_display_action(action, motion, tile_state, nyuel_frame_set);
        return;

    case 2:
        timer = (action->action_timer);
        if (timer > 0) {
            {
                s32 target_pos = tile_state->tile_x << 6;
                s32 current_pos = motion->x.w.i - 0x20;
                motion->velocity_x.v =
                    ((target_pos - current_pos) << 16) / timer;
            }
            {
                s32 target_pos = tile_state->tile_y << 6;
                s32 current_pos = motion->y.w.i - 0x20;
                motion->velocity_y.v =
                    ((target_pos - current_pos) << 16) / action->action_timer;
            }
        }
        timer = action->action_timer - 1;
        action->action_timer = timer;
        if ((s32)(timer << 16) > 0) {
            return;
        }
        if ((tile_state->flags & 0x6000) &&
            actor_data->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, tile_state, nyuel_frame_set);
            return;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, tile_state->tile_x, tile_state->tile_y);

            tracked_actor = ((s32)g_dungeon_status.pending_display_owner);
            if (tracked_actor == (s32)((u8 *)actor_data - 0x20)) {
                g_dungeon_status.pending_display_owner = tracked_actor & 0x7FFFFFFF;
            }
            action->unk_8C.address = nyuel_action_resume_address;
            return;
        }

    default:
        return;
    }
}
