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

/* Advance an actor action through animation completion and status checks. */
void advance_actor_action_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u16 reset_offset;
    u16 value_before_reset;
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = uboat_action_frames;
        select_sprite_entry(sprite,
                      uboat_action_frames[VIEW_DIRECTION(actor->facing)],
                      0);
        body->action_phase++;
        return;

    case ACTOR_REST_WAIT:
        if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
            return;
        }
        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, sprite, 0) != 0) {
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
        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }
        if (actor_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, sprite, actor);
            value_before_reset = body->height_offset.parts.high;
            reset_offset = body->action_work.parts.high;
            body->action_work.parts.high = 0;
            body->action_count = 0;
            body->height_offset.parts.high = value_before_reset - reset_offset;
            update_actor_action_transition(body, position, sprite, actor);
            return;
        }
        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor, NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }
        sprite->frameTable = u_boat_motion_frames;
        select_sprite_entry(sprite,
                      u_boat_motion_frames[VIEW_DIRECTION(actor->facing)],
                      0);
        actor->flags1C |= ACTOR_HOVERING;
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        actor->flags1C &= ~ACTOR_MP_EMPTY;
        body->action_callback.handler = update_actor_turn_and_action;

        return;
    }
}
