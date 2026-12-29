#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/dreamin.h"
#include "shared/spell_ids.h"

enum {
    DREAMIN_SPELL_RELEASE_FRAME = 5,
    DREAMIN_SPELL_HOLD_TICKS = 32
};

/* Dreamin starts the pose and the sound without the two rows of sprites. */
void cast_dreamin_targeted_spell(ActorRecord *body, ObjectPosition *position,
                                 SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            copy_unused_spell_origin(position);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            start_pose_with_sound(sprite);
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, dispatch_dreamin_actions);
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
        advance_spell_pose(body, sprite, DREAMIN_SPELL_RELEASE_FRAME, DREAMIN_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, dreamin_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_dreamin_actions);
        return;
    }
}
