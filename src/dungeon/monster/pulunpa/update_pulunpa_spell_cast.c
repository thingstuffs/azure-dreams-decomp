#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/monster/pulunpa_frames.h"
#include "shared/spell_ids.h"

enum {
    PULUNPA_SPELL_RELEASE_FRAME = 7,
    PULUNPA_SPELL_HOLD_TICKS = 1
};

/* Pulunpa starts its one-tick release hold on a step to frame 7, a loop,
 * animation end or an offscreen update. The hold expires that tick. */
void update_pulunpa_spell_cast(ActorRecord *body, ObjectPosition *position,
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
        return_from_empty_spell(body, actor, dispatch_monster_actions_without_special);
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
        advance_spell_pose(body, sprite, PULUNPA_SPELL_RELEASE_FRAME, PULUNPA_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, pulunpa_idle_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, dispatch_monster_actions_without_special);
        return;
    }
}
