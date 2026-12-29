#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/actor_action.h"
#include "dungeon/player/object.h"
#include "dungeon/actor.h"
#include "dungeon/monster/weadog.h"
#include "dungeon/actor/state_ids.h"


/* Apply the monster's pending HP change with no recoil movement; at 0 HP start its defeat, otherwise settle it on its
 * tile and hand back to its behavior. */
void update_weadog_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity_data) {
    s32 timer_signed;
    s32 timer_unsigned;
    s32 timer_init;

    switch (body->action_phase) {
    case ACTOR_RECOIL_IN_PLACE_HIT:
        apply_actor_hp_delta(entity_data);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        body->action_phase++;

        if (entity_data->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, 0);
            return;
        }
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase = ACTOR_RECOIL_IN_PLACE_SETTLE;
            return;
        }

        timer_init = RECOIL_WAIT_FOR_ANIMATION;
        if (entity_data->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) {
            timer_init = ACTOR_RECOIL_FALLBACK_TICKS;
        }
        body->action_timer = timer_init;
    /* fallthrough */
    case ACTOR_RECOIL_IN_PLACE_WAIT:
        timer_signed = body->action_timer;
        timer_unsigned = (u16)body->action_timer;
        if (timer_signed > RECOIL_WAIT_DONE) {
            body->action_timer = timer_unsigned - 1;
        } else if (sprite->flags & SPRITE_ANIM_DONE) {
            body->action_timer = RECOIL_WAIT_DONE;
        }

        if (body->action_timer != RECOIL_WAIT_DONE) {
            return;
        }
        if (entity_data->creature.hp == 0) {
            motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
            begin_actor_defeat_with_frames(body, motion, sprite, 0);
            return;
        }
        body->action_timer = 1;
        body->action_phase++;
        return;
    case ACTOR_RECOIL_IN_PLACE_SETTLE:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }

        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

        if (g_dungeon_status.pending_display_owner == NODE_HEADER(entity_data)) {
            g_dungeon_status.pending_display_owner = DISPLAY_OWNER_DONE(g_dungeon_status.pending_display_owner);
        }
        body->action_callback.handler = dispatch_monster_actions_with_special;

        return;
    default:
        return;
    }
}
