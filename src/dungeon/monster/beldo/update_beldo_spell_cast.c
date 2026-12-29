#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/beldo.h"
#include "dungeon/monster/beldo_frames.h"
#include "dungeon/monster/beldo/expanding_fade.h"
#include "shared/spell_ids.h"

enum BeldoSpellPhase {
    BELDO_SPELL_CAST,
    BELDO_SPELL_WAIT_CD,
    BELDO_SPELL_WIND_UP,
    BELDO_SPELL_EXTRA_WAIT,
    BELDO_SPELL_FADE,
    BELDO_SPELL_PAUSE,
    BELDO_SPELL_RELEASE,
    BELDO_SPELL_RECOVER,
    BELDO_SPELL_FINISH
};

enum {
    BELDO_SPELL_WIND_UP_LIMIT = 8,
    BELDO_SPELL_EXTRA_WAIT_LIMIT = 15,
    BELDO_SPELL_FADE_LIMIT = 3,
    BELDO_SPELL_PAUSE_LIMIT = 10
};

/* Beldo carries the fade timer into the pause and finishes on a separate tick. */
void update_beldo_spell_cast(ActorRecord *body, ObjectPosition *position,
                                     SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case BELDO_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            body->action_timer = 0;
            body->action_phase++;
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_beldo_turn_action);
        return;
    }

    case BELDO_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_with_sound_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case BELDO_SPELL_WIND_UP:
        /* Each limit tests the timer value before the increment. */
        if (body->action_timer++ < BELDO_SPELL_WIND_UP_LIMIT &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_SPELL_EXTRA_WAIT:
        if (body->action_work.parts.high != 0 &&
            body->action_timer++ < BELDO_SPELL_EXTRA_WAIT_LIMIT &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
        SELECT_VIEW_FRAMES(sprite, beldo_spell_direction_frames, actor->creature.facing);
        return;

    case BELDO_SPELL_FADE:
        create_beldo_expanding_fade(body, position, sprite, actor);
        if (body->action_timer++ < BELDO_SPELL_FADE_LIMIT && !spell_pose_ended(sprite)) {
            return;
        }
        sprite->flags |= SPRITE_ANIM_PAUSED;
        body->action_phase++;
        return;

    case BELDO_SPELL_PAUSE:
        /* The count runs on from the first tick of the fade. */
        sprite->flags |= SPRITE_ANIM_PAUSED;
        if (body->action_timer++ < BELDO_SPELL_PAUSE_LIMIT &&
            !(sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        return;

    case BELDO_SPELL_RELEASE:
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        body->action_timer = 0;
        body->action_phase++;
        return;

    case BELDO_SPELL_RECOVER:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        body->action_phase++;
        /* Frames that already stand also keep their count and height. */
        if (sprite->frameTable == beldo_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, beldo_direction_frames, actor->creature.facing);
        body->action_count = 0;
        body->height_offset.parts.high = HOVER_HEIGHT;
        return;

    case BELDO_SPELL_FINISH:
        if (action_slot_occupied()) {
            return;
        }
        /* Always spends an update, here before the target tile is cleared. */
        return_to_turn_handler(body, actor, update_beldo_turn_action);
        actor->creature.pending_turn_updates--;
        clear_order_and_fade_cd(actor);
        return;
    }
}
