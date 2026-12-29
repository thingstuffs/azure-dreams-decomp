#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/golem.h"
#include "dungeon/monster/golem_frames.h"
#include "shared/spell_ids.h"

enum {
    GOLEM_SPELL_RELEASE_FRAME = 4,
    GOLEM_SPELL_HOLD_TICKS = 1,
    GOLEM_SPELL_EFFECT_FRAME = 3
};

/* The effect and release normally land on consecutive frames. */
void update_golem_spell_cast(ActorRecord *body, ObjectPosition *position,
                                     SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_LATE_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            try_cast_linked_and_advance(body, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_golem_actor_behavior);
        return;
    }

    case ACTOR_LATE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_LATE_SPELL_WAIT_FRAMES:
        if ((sprite->frame_index == GOLEM_SPELL_EFFECT_FRAME && spell_frame_stepped(sprite)) ||
            spell_pose_ended(sprite)) {
            create_actor_animation_effect(body, position, sprite);
            body->action_phase++;
        }
        /* Fall through even while waiting for the effect frame. */

    case ACTOR_LATE_SPELL_FINISH:
        advance_spell_pose(body, sprite, GOLEM_SPELL_RELEASE_FRAME, GOLEM_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, golem_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_golem_actor_behavior);
        return;
    }
}
