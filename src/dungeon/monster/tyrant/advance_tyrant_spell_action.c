#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "dungeon/monster/tyrant_frames.h"
#include "shared/spell_ids.h"

enum {
    TYRANT_SPELL_RELEASE_FRAME = 8,
    TYRANT_SPELL_HOLD_TICKS = 3
};

/* Tyrant scans ahead for every ordinary spell, even one with a chosen target. */
void advance_tyrant_spell_action(ActorRecord *body, ObjectPosition *position,
                                 SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast) {
                actor->creature.target = primary_actor_record;
                copy_target_tile(actor, NODE_HEADER(actor->creature.target)->sprite);
            } else {
                scan_for_spell_target(actor, sprite);
            }
            try_cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_tyrant_behavior);
        return;
    }

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_SPELL_FINISH:
        advance_spell_pose(body, sprite, TYRANT_SPELL_RELEASE_FRAME, TYRANT_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, tyrant_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_tyrant_behavior);
        return;
    }
}
