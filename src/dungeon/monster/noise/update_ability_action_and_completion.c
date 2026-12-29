#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "dungeon/monster/noise_frames.h"
#include "shared/spell_ids.h"

enum {
    NOISE_SPELL_HOLD_TICKS = 15,
    NOISE_SPELL_RELEASE_TICKS = 19,
    NOISE_SPELL_BURST_SIZE = 10,
    NOISE_SPELL_FIRST_BURST = 14,
    NOISE_SPELL_LAST_BURST = 9,
    NOISE_SPELL_PARTICLE_COLOR = 0x00C0C0
};

/* Noise emits points only during a six-tick window before release. */
void update_ability_action_and_completion(ActorRecord *body, ObjectPosition *position,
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
            start_countdown_and_advance(body, NOISE_SPELL_RELEASE_TICKS);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_noise_behavior);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_with_sound_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_HELD_SPELL_RELEASE: {
        s16 particle;

        if (--body->action_timer <= 0 || spell_pose_ended(sprite)) {
            release_spell_and_advance(body);
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = NOISE_SPELL_HOLD_TICKS;
        }

        /* The hold resets the timer outside the burst window. */
        if (body->action_timer < NOISE_SPELL_LAST_BURST ||
            body->action_timer > NOISE_SPELL_FIRST_BURST) {
            return;
        }
        for (particle = 0; particle < NOISE_SPELL_BURST_SIZE; particle++) {
            s32 unused_roll = roll_spell_particle_duration();

            spawn_random_velocity_offset_effect(
                NODE_HEADER(body), 0, NOISE_SPELL_PARTICLE_COLOR, unused_roll, 0, 0, 0);
        }
        return;
    }

    case ACTOR_HELD_SPELL_FINISH:
        advance_spell_recovery(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        if (sprite->frameTable != noise_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, noise_direction_frames, actor->creature.facing);
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, update_noise_behavior);
        return;
    }
}
