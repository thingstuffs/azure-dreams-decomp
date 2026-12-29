#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_frames.h"
#include "shared/spell_ids.h"

enum {
    BELDO_LARGE_SPELL_RELEASE_TICKS = 8
};

/* The current form determines which facing frames to restore. */
void update_large_beldo_spell_cast(ActorRecord *body, ObjectPosition *position,
                                   SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            start_countdown_and_advance(body, BELDO_LARGE_SPELL_RELEASE_TICKS);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_multi_form_actor_control);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_with_sound_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_HELD_SPELL_RELEASE:
        if (--body->action_timer > 0 && !spell_pose_ended(sprite)) {
            return;
        }
        release_spell_and_advance(body);
        return;

    case ACTOR_HELD_SPELL_FINISH:
        clear_finished_spell_timer(body);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        /* BYTES: select_view_frames_if_changed does the same as these four tests but compiles to other code. */
        switch (body->tail.scratch.beldo_large.pose) {
        case BELDO_FORM_FIRST:
            if (sprite->frameTable != beldo_initial_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_UNUSED:
            if (sprite->frameTable != beldo_variant_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_SECOND:
            if (sprite->frameTable != beldo_mid_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, actor->creature.facing);
            }
            break;
        case BELDO_FORM_THIRD:
            if (sprite->frameTable != beldo_final_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, actor->creature.facing);
            }
            break;
        }

        if (action_slot_occupied()) {
            return;
        }
        /* Always spends an update, here before the target tile is cleared. */
        return_to_turn_handler(body, actor, update_multi_form_actor_control);
        actor->creature.pending_turn_updates--;
        clear_order_and_fade_cd(actor);
        return;
    }
}
