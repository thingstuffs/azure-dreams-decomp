#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/metal.h"
#include "dungeon/monster/death.h"
#include "dungeon/data.h"
#include "sdk/rand.h"
#include "shared/spell_ids.h"

enum {
    METAL_SPELL_RELEASE_FRAME = 4,
    METAL_SPELL_HOLD_TICKS = 32,
    METAL_SPELL_CHARGE_FRAME = 2,
    METAL_SPELL_CHARGE_TICKS = 22,
    METAL_SPELL_CHARGE_PARTICLES = 5,
    METAL_SPELL_LAST_SPARK_TICKS = 7,
    METAL_SPELL_BURST_SIZE = 20,
    METAL_SPELL_PARTICLE_COLOR = 0x00C0C0C0
};

static __inline__ s16 roll_metal_particle_offset(void) {
    return (rand() & 0x7F) - 0x40;
}

/* Metal draws particles inward while charging. Release creates a separate burst of up to 20 particles. */
void update_metal_spell_cast(ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    u16 particle;
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case ACTOR_CHARGED_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            body->action_phase++;
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, dispatch_monster_actions_without_special);
        return;
    }

    case ACTOR_CHARGED_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_with_sound_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_CHARGED_SPELL_CHARGE:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_timer = 0;
            body->action_phase++;
            return;
        }
        if (sprite->frame_index == METAL_SPELL_CHARGE_FRAME && spell_frame_stepped(sprite)) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = METAL_SPELL_CHARGE_TICKS;
        }
        if (sprite->frame_index < METAL_SPELL_CHARGE_FRAME) {
            return;
        }
        if (--body->action_timer <= 0) {
            body->action_timer = 0;
            body->action_phase++;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer < METAL_SPELL_LAST_SPARK_TICKS) {
            return;
        }
        for (particle = 0; particle < METAL_SPELL_CHARGE_PARTICLES; particle++) {
            s16 duration = roll_spell_particle_duration();
            s16 x = roll_metal_particle_offset();
            s16 y = roll_metal_particle_offset();
            s16 z = roll_metal_particle_offset();

            create_parent_return_effect(NODE_HEADER(body), 0, METAL_SPELL_PARTICLE_COLOR,
                                        duration, x, y, z);
        }
        return;

    case ACTOR_CHARGED_SPELL_RELEASE:
        if ((sprite->frame_index == METAL_SPELL_RELEASE_FRAME && spell_frame_stepped(sprite)) ||
            spell_pose_ended(sprite)) {
            release_spell_and_hold(body, sprite, METAL_SPELL_HOLD_TICKS);
            body->action_phase++;
            for (particle = 0; particle < METAL_SPELL_BURST_SIZE; particle++) {
                s32 unused_roll = roll_spell_particle_duration();

                spawn_parent_offset_random_motion_effect(
                    NODE_HEADER(body), 0, METAL_SPELL_PARTICLE_COLOR, unused_roll, 0, 0, 0);
            }
        }
        /* Fall through even before the release frame. */

    case ACTOR_CHARGED_SPELL_FINISH:
        advance_spell_recovery(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, metal_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_always_spending(body, actor, dispatch_monster_actions_without_special);
        return;
    }
}
