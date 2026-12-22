#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/actor_action.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/weadog.h"
#include "dungeon/actor/state_ids.h"


/* Advance a timed entity state transition, clearing motion and updating its handler. */
void advance_actor_timed_transition(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity_data) {
    s32 timer_signed;
    s32 timer_unsigned;
    s32 timer_init;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_clamped_actor_value_delta(entity_data);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        body->action_phase++;

        if (entity_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, 0);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
            return;
        }

        timer_init = -1;
        if (entity_data->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer_init = 8;
        }
        body->action_timer = timer_init;
    /* fallthrough */
    case ACTOR_RECOIL_IN_PLACE_WAIT:
        timer_signed = body->action_timer;
        timer_unsigned = (u16)body->action_timer;
        if (timer_signed > 0) {
            body->action_timer = timer_unsigned - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = 0;
        }

        if (body->action_timer != 0) {
            return;
        }
        if (entity_data->hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_display_action(body, motion, sprite, 0);
            return;
        }
        body->action_timer = 1;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_IN_PLACE_SETTLE:
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity_data)) {
            *(s32 *)&g_dungeon_status.pending_display_owner &= 0x7FFFFFFF;
        }
        body->action_callback.handler = weadog_action_resume_address;

        return;
    default:
        return;
    }
}
