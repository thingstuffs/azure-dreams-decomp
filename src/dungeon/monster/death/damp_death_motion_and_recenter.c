#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/actor_status_flags_g00165.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"

/* Advance the action delay, reset motion, and select the next handler. */
void damp_death_motion_and_recenter(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *action_info, ActorRecord *actor_data) {
    s16 delay;
    s32 tracked_actor;

    switch (action->action_phase) {
    case 0:
        apply_clamped_actor_value_delta(actor_data);
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        action->action_phase++;

        if (actor_data->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, action_info, death_frame_set);
            return;
        }
        if (action_info->flags & SPRITE_OFFSCREEN) {
            action->action_timer = 0;
            action->action_phase = 2;
            return;
        }
        if (actor_data->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            delay = 8;
        } else {
            delay = -1;
        }
        action->action_timer = delay;
                        /* fall through */

    case 1:
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        if (action->action_timer > 0) {
            action->action_timer = action->action_timer - 1;
        } else if (action_info->flags & SPRITE_ANIM_DONE) {
            action->action_timer = 0;
        }
        if (action->action_timer != 0) {
            return;
        }
        if (actor_data->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(action, motion, action_info, death_frame_set);
            return;
        } else {
            action->action_timer = 2;
            action->action_phase++;
        }
        return;

    case 2:
        if (action->action_timer != 0) {
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
        }
        delay = action->action_timer - 1;
        action->action_timer = delay;
        if ((s32)(delay << 16) > 0) {
            return;
        }
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, action_info->tile_x, action_info->tile_y);

        tracked_actor = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_actor == (s32)NODE_HEADER(actor_data)) {
            g_dungeon_status.pending_display_owner = tracked_actor & 0x7FFFFFFF;
        }
        action->unk_8C.handler = death_action_resume_address;
        return;

    default:
        return;
    }
}
