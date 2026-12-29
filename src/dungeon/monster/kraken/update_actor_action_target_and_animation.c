#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/kraken.h"
#include "dungeon/monster/kraken_frames.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "dungeon/effect/sprite.h"
#include "shared/spell_ids.h"

enum {
    KRAKEN_SPELL_RELEASE_TICKS = 6,
    KRAKEN_SPELL_IMAGE_TICKS = 10
};

/* Kraken casts with a second sprite and plays a recovery pose. */
void update_kraken_spell_cast(ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;
    BlockSpriteBody *visual = NODE_BODY(body->action_data.nodes[0]);
    SpriteFrameState *effect_sprite = visual->entries;

    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST: {
        ActorAbility *ability;

        SELECT_SPELL_ABILITY(actor, ability, combined_cast);
        if (ability->id != SPELL_NONE) {
            aim_spell(body, actor, sprite, ability, combined_cast);
            visual->flags &= ~BLOCK_SPRITES_HIDDEN;
            SELECT_VIEW_FRAMES(effect_sprite, kraken_spell_effect_direction_frames, actor->creature.facing);

            if (!try_start_spell_effect(body, actor, ability, combined_cast)) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            create_two_effect_groups(position, sprite, actor, KRAKEN_SPELL_IMAGE_TICKS);
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            start_countdown_and_advance(body, KRAKEN_SPELL_RELEASE_TICKS);
            return;
        }

        spend_empty_spell_turn(position, sprite, actor);
        return_from_empty_spell(body, actor, update_actor_animation_and_dispatch);
        return;
    }

    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        resume_pose_and_advance(body, sprite);
        /* Fall through so the next phase starts this tick. */

    case ACTOR_HELD_SPELL_RELEASE:
        advance_spell_countdown(body, sprite);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, kraken_spell_finish_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_HELD_SPELL_FINISH:
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        /* Going offscreen alone does not hide the child or switch the main frames. */
        if (sprite->frameTable != kraken_direction_frames && (sprite->flags & SPRITE_ANIM_DONE)) {
            visual->flags |= BLOCK_SPRITES_HIDDEN;
            body->tail.scratch.kraken.unk_A8 = 0;
            SELECT_VIEW_FRAMES(sprite, kraken_direction_frames, actor->creature.facing);
        }

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, update_actor_animation_and_dispatch);
        return;
    }
}
