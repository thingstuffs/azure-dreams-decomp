#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/monster/garuda_frames.h"
#include "shared/spell_ids.h"

enum {
    GARUDA_SPELL_RELEASE_FRAME = 3
};

/* Garuda creates the two rows before requesting the cast sound and releases without a hold. */
void cast_garuda_targeted_spell(ActorRecord *body, ObjectPosition *position,
                                SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            SVECTOR cast_origin;

            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_origin.vx = position->x.w.i;
            cast_origin.vy = position->y.w.i;
            cast_origin.vz = position->z.w.i;

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            show_spell_rows(&cast_origin, ability);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, dispatch_garuda_actions);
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
        if ((sprite->frame_index != GARUDA_SPELL_RELEASE_FRAME || !spell_frame_stepped(sprite)) &&
            !spell_pose_ended(sprite)) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, garuda_action_recover_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_garuda_actions);
        return;
    }
}
