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
#include "dungeon/actor/state_ids.h"

/* Advance the action delay, reset motion, and select the next handler. */
void damp_death_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor_data) {
    s16 delay;
    s32 tracked_actor;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_clamped_actor_value_delta(actor_data);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        body->action_phase++;

        if (actor_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, death_frame_set);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
            return;
        }
        if (actor_data->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            delay = 8;
        } else {
            delay = -1;
        }
        body->action_timer = delay;
                        /* fall through */

    case ACTOR_RECOIL_IN_PLACE_WAIT:
        motion->velocity_x.v = motion->velocity_y.v = 0;
        if (body->action_timer > 0) {
            body->action_timer--;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }
        if (body->action_timer != 0) {
            return;
        }
        if (actor_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, death_frame_set);
            return;
        } else {
            body->action_timer = 2;
            body->action_phase++;
        }
        return;

    case ACTOR_RECOIL_IN_PLACE_SETTLE:
        if (body->action_timer != 0) {
            motion->velocity_x.v = motion->velocity_y.v = 0;
        }
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        tracked_actor = ((s32)g_dungeon_status.pending_display_owner);
        if (tracked_actor == (s32)NODE_HEADER(actor_data)) {
            g_dungeon_status.pending_display_owner = tracked_actor & 0x7FFFFFFF;
        }
        body->action_callback.handler = death_action_resume_address;
        return;

    default:
        return;
    }
}
