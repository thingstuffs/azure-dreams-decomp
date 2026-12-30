#include "dungeon/monster/u_boat_frames.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor/state.h"

#include "dungeon/monster/u_boat.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"

/* Keep U-Boat down while its MP is zero, handling damage, pushes, lifts and turns; then let it hover, clear the
 * MP-empty flag and resume. */
void wait_u_boat_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    u16 bob_offset;
    u16 height_offset;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        SELECT_VIEW_FRAMES(sprite, uboat_sleep_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, sprite, NULL) != 0) {
                return;
            }
        }
        /*
         * BUG: after a Mazarr seed restores MP, this waits on the pending EXP owner, which can be this U-Boat
         * itself. Allow its own pending level-up to proceed.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }
        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            height_offset = body->height_offset.parts.high;
            bob_offset = body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = height_offset - bob_offset;
            update_carried_u_boat(body, position, sprite, actor);
            return;
        }
        if (actor->creature.pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, u_boat_motion_frames, actor->creature.facing);
        actor->creature.state_flags |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~ACTOR_MP_EMPTY;
        body->action_callback.handler = update_u_boat_turn;

        return;
    }
}
