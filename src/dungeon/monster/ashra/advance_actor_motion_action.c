#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/ashra.h"
#include "dungeon/monster/turn_dispatch.h"
#include "shared/spell_ids.h"

enum {
    ASHRA_SPELL_RELEASE_FRAME = 14,
    ASHRA_SPELL_HOLD_TICKS = 3
};

/* Ashra starts its three-tick release hold on a step to frame 14, a loop,
 * animation end or an offscreen update. */
void update_ashra_spell_cast(ActorRecord *body, ObjectPosition *position,
                                 SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            try_cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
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
        advance_spell_pose(body, sprite, ASHRA_SPELL_RELEASE_FRAME, ASHRA_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, ashra_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_monster_actions_without_special);
        return;
    }
}
