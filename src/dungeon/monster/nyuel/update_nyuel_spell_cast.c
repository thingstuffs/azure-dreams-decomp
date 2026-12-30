#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/monster/nyuel_frames.h"
#include "shared/spell_ids.h"

enum {
    NYUEL_SPELL_RELEASE_FRAME = 3,
    NYUEL_SPELL_HOLD_TICKS = 1
};

/* The one-tick hold ends on the same update that releases the spell. */
void update_nyuel_spell_cast(ActorRecord *body, ObjectPosition *position,
                              SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_linked_effect_and_advance(body, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_nyuel_turn);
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
        advance_spell_pose(body, sprite, NYUEL_SPELL_RELEASE_FRAME, NYUEL_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, nyuel_idle_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_nyuel_turn);
        return;
    }
}
