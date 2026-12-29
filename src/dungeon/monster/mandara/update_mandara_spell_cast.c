#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/mandara.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/spell_ids.h"

enum {
    MANDARA_SPELL_RELEASE_FRAME = 3,
    MANDARA_SPELL_HOLD_TICKS = 14,
    MANDARA_SPELL_IMAGE_TICKS = 16
};

/* Mandara casts with two groups of jittering copies that follow it. */
void update_mandara_spell_cast(ActorRecord *body, ObjectPosition *position,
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
            create_two_effect_groups(position, sprite, actor, MANDARA_SPELL_IMAGE_TICKS);
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_mandara_behavior);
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
        advance_spell_pose(body, sprite, MANDARA_SPELL_RELEASE_FRAME, MANDARA_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, mandara_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_mandara_behavior);
        return;
    }
}
