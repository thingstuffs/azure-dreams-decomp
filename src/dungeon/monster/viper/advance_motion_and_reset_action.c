#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/viper.h"
#include "dungeon/monster/viper_frames.h"
#include "dungeon/monster/turn_dispatch.h"
#include "shared/spell_ids.h"

enum {
    VIPER_SPELL_RELEASE_FRAME = 6,
    VIPER_SPELL_HOLD_TICKS = 8,
    VIPER_SPELL_HOLD_FRAME = 7
};

/* Viper normally releases one frame before starting the timed hold. */
void update_viper_spell_cast(ActorRecord *body, ObjectPosition *position,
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
        return_from_empty_spell(body, actor, dispatch_monster_actions_with_special);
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
        if ((sprite->frame_index == VIPER_SPELL_RELEASE_FRAME && spell_frame_stepped(sprite)) ||
            spell_pose_ended(sprite)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        /* Offscreen starts the hold too. Animation end alone only releases the spell. */
        if ((sprite->frame_index == VIPER_SPELL_HOLD_FRAME && spell_frame_stepped(sprite)) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = VIPER_SPELL_HOLD_TICKS;
        }
        tick_spell_hold(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, viper_idle_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_monster_actions_with_special);
        return;
    }
}
