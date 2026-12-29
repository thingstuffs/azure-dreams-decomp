#include "dungeon/monster/spell_turn.h"
#include "dungeon/monster/maximum_frames.h"
#include "dungeon/monster/sentinel_sprite.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/monster/turn_dispatch.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "shared/slus_callbacks.h"
#include "shared/spell_ids.h"

enum {
    MAXIMUM_SPELL_RELEASE_FRAME = 4,
    MAXIMUM_SPELL_HOLD_TICKS = 3,
    MAXIMUM_SPELL_CHILD_TABLE = 45,
    MAXIMUM_SPELL_CHILD_HEIGHT = 128
};

/* Maximum adds a translucent child sprite above the caster. */
void cast_maximum_spell_with_child_sprite(ActorRecord *body, ObjectPosition *position,
                                          SpriteFrameState *sprite, ActorRecord *actor) {
    s16 combined_cast = SPELL_CAST_NORMAL;
    SentinelSpriteNode *child_effect;
    SpriteFrameState *child_sprite;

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

            /* Allocation failure skips only the child. The spell has already started. */
            child_effect = (SentinelSpriteNode *)allocate_list_node(
                NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
            body->action_work.effect_node = child_effect;
            if (child_effect == NULL) {
                return;
            }
            register_node(&child_effect->header, project_sprite_chain);
            child_effect->header.update_callback = advance_sprite_removing_on_sentinel;
            child_effect->header.position->x.v = position->x.v;
            child_effect->header.position->y.v = position->y.v;
            child_effect->header.position->z.v =
                position->z.v - WORLD_UNITS(MAXIMUM_SPELL_CHILD_HEIGHT);
            child_effect->body.removal_sentinel = SENTINEL_SPRITE_ACTIVE;
            child_sprite = child_effect->header.sprite;
            child_effect->body.facing = actor->creature.facing;

            child_sprite->animation_resource = sprite->animation_resource;
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_sprite->flags = sprite->flags;
            child_sprite->clut = sprite->clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
            child_sprite->tpage_abr = 0;
            child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_sprite->color.word = sprite->color.word;
            select_sprite_entry(child_sprite, MAXIMUM_SPELL_CHILD_TABLE, 0);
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
        if (body->action_work.effect_node != NULL) {
            child_effect = body->action_work.effect_node;
            child_sprite = child_effect->header.sprite;
            if (spell_pose_ended(child_sprite)) {
                /* The child's update handles removal. */
                child_effect->body.removal_sentinel = SENTINEL_SPRITE_REMOVE;
                body->action_work.effect_node = NULL;
            }
        }
        advance_spell_pose(body, sprite, MAXIMUM_SPELL_RELEASE_FRAME, MAXIMUM_SPELL_HOLD_TICKS);
        if (!spell_pose_ended(sprite)) {
            return;
        }
        stop_at_tile_center(position, sprite);
        select_view_frames_if_changed(sprite, actor, maximum_direction_frames);

        if (action_slot_occupied()) {
            return;
        }
        finish_turn_spending_if_left(body, sprite, actor, dispatch_monster_actions_without_special);
        return;
    }
}
