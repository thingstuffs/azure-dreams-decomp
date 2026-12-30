#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/kid_frames.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor/state_ids.h"

/* Keeps a hovering monster (Kid, Kraken, Univern) down while its MP is zero, handling damage, pushes, lifts and turns,
 * then lets it hover, clears the MP-empty flag and resumes. */
void wait_hovering_monster_mp_recovery_and_restart_bob(ActorRecord *body, ObjectPosition *position,
                                                       SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectPosition *saved_position;
    DungeonGlobalStatus *dungeon_state;
    s32 direction;

    saved_position = position;

    switch (body->action_phase) {
    case ACTOR_REST_BEGIN: {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        sprite->frameTable = kid_sleep_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_sleep_direction_frames[direction & DIRECTION_MASK], 0);
        body->action_phase++;
        return;
    }

    case ACTOR_REST_WAIT:
        if (actor->creature.mp != 0) {
            DungeonGlobalStatus *counter_state;

            sprite->frameTable = kid_reset_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_sprite_entry(sprite, kid_reset_direction_frames[direction & DIRECTION_MASK], 0);
            actor->creature.state_flags |= ACTOR_HOVERING;
            counter_state = &g_dungeon_status;
            counter_state->activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        dungeon_state = &g_dungeon_status;
        if (dungeon_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if ((actor->creature.hp_delta != 0) &&
            apply_healing_or_begin_recoil(body, saved_position, sprite, NULL)) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, saved_position, sprite, actor);
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, saved_position, sprite, actor);
            body->tail.scratch.kid.bob_frame = 0;
            update_carried_monster(body, saved_position, sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            ActorRecord *previous_actor;
            ActorRecord *owner = primary_actor_record;

            previous_actor = NODE_BODY(owner->creature.previous_actor_header);
            if (move_actor_after_in_turn_order(actor,
                                               previous_actor) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);
        if (actor->creature.mp == 0) {
            return;
        }

        sprite->frameTable = kid_reset_direction_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_sprite_entry(sprite, kid_reset_direction_frames[direction & DIRECTION_MASK], 0);
        actor->creature.state_flags |= ACTOR_HOVERING;
        dungeon_state->activity_counts.parts.pending_action_count++;

        body->action_phase++;
        return;

    case ACTOR_REST_END: {
        DungeonGlobalStatus *counter_state;

        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }

        counter_state = &g_dungeon_status;
        counter_state->activity_counts.parts.pending_action_count--;
        actor->creature.state_flags &= ~(ACTOR_MP_EMPTY | ACTOR_ASLEEP);
        body->action_callback.handler = update_kid_turn;
        return;
    }

    default:
        return;
    }
}
