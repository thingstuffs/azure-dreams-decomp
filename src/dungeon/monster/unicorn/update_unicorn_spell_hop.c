#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/unicorn.h"
#include "dungeon/data.h"
#include "shared/spell_ids.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum UnicornSpellPhase {
    UNICORN_SPELL_CAST = 0, /* start the spell, or end when the ability slot is empty */
    UNICORN_SPELL_WIND_UP = 1, /* play the first frames, then jump off; off screen go to WAIT_CD */
    UNICORN_SPELL_RISE = 2, /* rise for eight ticks */
    UNICORN_SPELL_WAIT_CD = 3, /* wait until the CD queue is empty */
    UNICORN_SPELL_RELEASE = 4, /* let the spell go at frame 1 or when the pose ends or is off screen; at that end take the hop frames */
    UNICORN_SPELL_RECOVER = 5, /* play the last frames */
    UNICORN_SPELL_FINISH = 0xFF, /* end the pose, wait until the action slot is free, then give control back */
};

enum {
    UNICORN_SPELL_RELEASE_FRAME = 1,
    UNICORN_SPELL_RISE_TICKS = 8,
    UNICORN_SPELL_RELEASE_TIMER = 3 /* stored at the release, but no phase counts it down */
};

/* Unicorn skips the rise offscreen, but still goes through recovery. */
void update_unicorn_spell_cast(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;

    switch (body->action_phase) {
    case UNICORN_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            cast_with_rows_and_advance(body, position, sprite, actor, ability, combined_cast);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor,
                                dispatch_monster_actions_without_special_wait_on_level_up);
        return;
    }

    case UNICORN_SPELL_WIND_UP:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = UNICORN_SPELL_WAIT_CD;
            return;
        }
        if ((sprite->flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_hop_direction_frames, actor->creature.facing);
        body->action_state_flags |= ACTION_NO_GRAVITY;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_timer = UNICORN_SPELL_RISE_TICKS;
        position->velocity_z.v = WORLD_UNITS(-16);
        body->action_phase++;
        return;

    case UNICORN_SPELL_RISE:
        position->velocity_z.v += WORLD_UNITS(1);
        if (--body->action_timer > 0) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_cast_direction_frames, actor->creature.facing);
        position->velocity_z.v = 0;
        body->action_phase++;
        return;

    case UNICORN_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case UNICORN_SPELL_RELEASE:
        if ((sprite->frame_index != UNICORN_SPELL_RELEASE_FRAME || !spell_frame_stepped(sprite)) &&
            !spell_pose_ended(sprite)) {
            return;
        }
        body->action_timer = UNICORN_SPELL_RELEASE_TIMER;
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_hop_direction_frames, actor->creature.facing);
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        actor->creature.state_flags |= ACTOR_GROUNDED;
        body->action_phase++;
        return;

    case UNICORN_SPELL_RECOVER:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, unicorn_spell_recovery_direction_frames, actor->creature.facing);
        body->action_phase = UNICORN_SPELL_FINISH;
        return;

    case UNICORN_SPELL_FINISH:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, unicorn_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor,
                                     dispatch_monster_actions_without_special_wait_on_level_up);
        return;
    }
}
