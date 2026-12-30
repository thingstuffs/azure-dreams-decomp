#include "engine/scene.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/actor.h"
#include "shared/audio_commands.h"
#include "shared/slus_callbacks.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/monster/ifrit.h"
#include "shared/actor_action_flags.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/effect/particle.h"
#include "sdk/libc.h"

#include "dungeon/item.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

#define SPELL_ELEMENT_COUNT 3

#define INIT_IFRIT_IMPACT(state, ticks, image, node, caster) { \
    (state)->color_step = 0; \
    (state)->lifetime = (ticks); \
    (image) = (node)->sprite; \
    (image)->animation_resource = (caster)->animation_resource; \
    (image)->scale_x = (image)->scale_y = ONE; \
    (image)->flags = (caster)->flags; \
}

/* The sprite frame that cues spell release for Ifrit. */
#define IFRIT_SPELL_RELEASE_FRAME 3 /* Pause the pose, release the spell and start visible impact sparks */

/* Initial values of action_timer during the Ifrit spell release. */
enum IfritSpellTimer {
    IFRIT_SPELL_HOLD_TICKS = 6, /* Hold the pose and impact sparks briefly after releasing the spell */
    IFRIT_PRE_RELEASE_TIMER = 30000, /* Keep the countdown positive until the animation reaches the release cue */
};

/* Starts a targeted spell with two rows of effects, emits impact particles at the sprite attachment, then
 * restores idle. */
void update_ifrit_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    SVECTOR pos;
    SVECTOR delta;
    s16 combined_cast;
    s32 particle_index;
    ActorAbility *ability;
    ObjectNodeHeader *effect;
    ActorImpactEffectBody *effect_state;
    struct SpriteFrameState *target_or_effect_sprite;
    ActorRecord *combined_target;
    s32 abs_x;
    s32 abs_y;
    s32 cast_state_flags;

    combined_cast = SPELL_CAST_NORMAL;
    switch (body->action_phase) {
    case ACTOR_HELD_SPELL_CAST:
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        } else {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
                break;
            }
        }
        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (combined_cast != SPELL_CAST_NORMAL) {
                combined_target = primary_actor_record;
                actor->creature.target = combined_target;
                target_or_effect_sprite = NODE_HEADER(combined_target)->sprite;
                actor->creature.target_tile_x = target_or_effect_sprite->tile_x;
                actor->creature.target_tile_y = target_or_effect_sprite->tile_y;
            } else {
                if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                    if (actor->creature.target != NULL) {
                        target_or_effect_sprite = NODE_HEADER(actor->creature.target)->sprite;
                        actor->creature.target_tile_x = target_or_effect_sprite->tile_x;
                        actor->creature.target_tile_y = target_or_effect_sprite->tile_y;
                    }
                } else {
                    actor->creature.target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->creature.facing, SPELL_CAST_SCAN_TILES);
                    abs_x = abs(actor->creature.target_tile_x);
                    abs_y = abs(actor->creature.target_tile_y);
                    actor->creature.target_tile_x = abs_x;
                    actor->creature.target_tile_y = abs_y;
                }
            }

            pos.vx = position->x.w.i;
            pos.vy = position->y.w.i;
            pos.vz = position->z.w.i;
            if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) != NULL) {
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                play_sound_if_enabled(AUDIO_SPELL_CAST);
                create_two_row_object_group(&pos, (ability->id - 1) % SPELL_ELEMENT_COUNT);
                body->action_timer = IFRIT_PRE_RELEASE_TIMER;
                body->action_phase++;
                return;
            }
            return;
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            g_dungeon_status.active_actor = NULL;
            primary_actor_record->action_data.halves.high--;
            advance_status_timers(actor);
            actor->creature.pending_turn_updates--;
            body->action_callback.handler = dispatch_monster_actions_without_special;
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }
    case ACTOR_HELD_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_HELD_SPELL_RELEASE:
        if (get_sprite_attachment_offset(sprite->source, sprite, &delta, 0) == NULL) {
            delta.vx = delta.vy = delta.vz = 0;
        }
        if ((sprite->frame_index == IFRIT_SPELL_RELEASE_FRAME && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = IFRIT_SPELL_HOLD_TICKS;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                cast_state_flags = body->action_state_flags;
                body->action_state_flags = cast_state_flags | IFRIT_IMPACT_SPARKS;
                effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                if (effect != NULL) {
                    register_node(effect, project_sprite_chain);
                    effect_state = NODE_BODY(effect);
                    effect->update_callback = tick_object_motion_and_expire;
                    effect->position->x.w.i =
                        position->x.w.i + delta.vx;
                    effect->position->y.w.i =
                        position->y.w.i + delta.vy;
                    effect->position->z.w.i =
                        position->z.w.i + delta.vz;
                    INIT_IFRIT_IMPACT(effect_state, 4, target_or_effect_sprite, effect, sprite);
                    target_or_effect_sprite->clut = sprite->clut;
                    target_or_effect_sprite->color.word = sprite->color.word;
                    select_sprite_entry(target_or_effect_sprite, 0x2D, 0);
                }
            }
        }

        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_state_flags &= ~IFRIT_IMPACT_SPARKS;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (body->action_state_flags & IFRIT_IMPACT_SPARKS) {
            for (particle_index = 7; particle_index >= 0; particle_index--) {
                effect = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                if (effect != NULL) {
                    register_node(effect, project_sprite_chain);
                    effect->update_callback = tick_object_motion_and_expire;
                    effect->position->x.w.i =
                        position->x.w.i + delta.vx + (rand() & 0xF) - 8;
                    effect->position->y.w.i =
                        position->y.w.i + delta.vy + (rand() & 0xF) - 8;
                    effect->position->z.w.i =
                        position->z.w.i + delta.vz + (rand() & 0xF) - 8;
                    effect->position->velocity_x.v =
                        ((rand() & 0xFF) - 0x80) << 11;
                    effect->position->velocity_y.v =
                        ((rand() & 0xFF) - 0x80) << 11;
                    effect->position->velocity_z.v =
                        -(rand() & 0xFF) << 12;
                    effect_state = NODE_BODY(effect);
                    INIT_IFRIT_IMPACT(effect_state, 7, target_or_effect_sprite, effect, sprite);
                    target_or_effect_sprite->clut = sprite->clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS);
                    target_or_effect_sprite->tpage_abr = BLEND_ADD_QUARTER;
                    target_or_effect_sprite->color.word = COLOR_NEUTRAL;
                    target_or_effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    select_sprite_entry(target_or_effect_sprite, 0x2F, 0);
                }
            }
        }

        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            SELECT_VIEW_FRAMES(sprite, ifrit_spell_finish_direction_frames, actor->creature.facing);
            body->action_phase++;
            return;
        }
        return;
    case ACTOR_HELD_SPELL_FINISH:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != ifrit_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, ifrit_direction_frames, actor->creature.facing);
        }
        if (g_dungeon_status.active_actor == NULL) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            body->action_callback.handler = dispatch_monster_actions_without_special;
            advance_status_timers(actor);
            if (actor->creature.pending_turn_updates > 0) {
                actor->creature.pending_turn_updates--;
            }
            actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        }

        return;
    default:
        return;
    }
}
