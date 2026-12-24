#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/player/actor_sprite_sources.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"


/* Advance the actor action state, updating its animation and the dungeon action count. */
void advance_actor_action_count(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 actor_flags;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->frameTable = actor_action_frames;
        select_record_entry_and_value(sprite,
            actor_action_frames[VIEW_DIRECTION(actor->facing)],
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
            finish_actor_parent_motion(body, position, sprite, actor);
            return;
        }
        if (actor->pending_turn_updates == 0) {
            return;
        }
        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }
        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->mp == 0) {
            return;
        }
        sprite->frameTable = actor_action_frames;
        select_record_entry_and_value(sprite,
            actor_action_frames[VIEW_DIRECTION(actor->facing)],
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
        actor->flags1C &= ~(ACTOR_ASLEEP | ACTOR_MP_EMPTY);
        body->action_callback.handler = update_actor_facing_animation;
        return;
    default:
        return;
    }
}
