#include "engine/scene.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/action_continuations.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/monster/naplass.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/def_table.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/spell_ids.h"

/* The sprite frame that cues spell release for Naplass. */
enum NaplassSpellFrame {
    NAPLASS_SPELL_PARTICLE_START = 1, /* Start the particle countdown and open the emission window */
    NAPLASS_SPELL_PARTICLE_END = 2, /* Allow particles through this last emission frame */
    NAPLASS_SPELL_RELEASE_FRAME = 6, /* Release the spell and pause the casting pose for three ticks */
};

/* Cast Naplass's spell: emit batches of up to ten particles that start ahead and home in on the sprite's attachment
 * point. Then stop and recenter Naplass, resume action selection and advance the status timers. */
void update_naplass_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    void (*particle_callback)(NaplassHomingParticleBody *, ObjectPosition *, SpriteFrameState *) =
        update_shrinking_homing_effect;
    ActorAbility *ability;
    s16 is_combined;
    SVECTOR origin;
    SVECTOR attachment;
    s32 direction_x;
    s32 direction_y;
    SpriteSourceEntry *effect_base;
    s32 abs_x;
    s32 abs_y;
    SpriteFrameState *target_sprite;
    s32 index;
    ObjectNodeHeader *particle;
    NaplassHomingParticleBody *particle_fields;
    is_combined = SPELL_CAST_NORMAL;
    index = FACING_DIRECTION(actor->creature.facing);
    direction_x = dir_step_x[index];
    direction_y = dir_step_y[index];
    switch (body->action_phase) {
    case ACTOR_SPELL_CAST: {
        ActorRecord *target;

        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_COMBINED_2:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_COMBINED_1:
                is_combined = SPELL_CAST_COMBINED;
            /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                ability = NULL;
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
            }
        }
        if (ability->id != SPELL_NONE) {
            body->action_state_flags &= ~ACTION_SPELL_RELEASED;
            if (is_combined != SPELL_CAST_NORMAL) {
                target = primary_actor_record;
                actor->creature.target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
                target = actor->creature.target;
                if (target != NULL) {
                    target_sprite = NODE_HEADER(target)->sprite;
                    actor->creature.target_tile_x = target_sprite->tile_x;
                    actor->creature.target_tile_y = target_sprite->tile_y;
                }
            } else {
                actor->creature.target = scan_actor_along_heading(
                    actor,
                    sprite->tile_x,
                    sprite->tile_y,
                    actor->creature.facing,
                    SPELL_CAST_SCAN_TILES);
                abs_x = abs(actor->creature.target_tile_x);
                abs_y = abs(actor->creature.target_tile_y);
                actor->creature.target_tile_x = abs_x;
                actor->creature.target_tile_y = abs_y;
            }
            origin.vx = position->x.w.i;
            origin.vy = position->y.w.i;
            origin.vz = position->z.w.i;
            if (create_actor_spell_effect(actor, ability, is_combined,
                                          &body->action_state_flags) == NULL) {
                return;
            }
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
            play_sound_if_enabled(AUDIO_SPELL_CAST);
            body->tail.scratch.naplass.particle_ticks = -1;
            body->action_phase++;
            return;
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = NULL;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;
    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if (sprite->frame_index == NAPLASS_SPELL_PARTICLE_START &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) {
            body->tail.scratch.naplass.particle_ticks = 4;
        }
        if (sprite->frame_index >= NAPLASS_SPELL_PARTICLE_START && sprite->frame_index <= NAPLASS_SPELL_PARTICLE_END &&
            sprite->frameTable != naplass_direction_frames) {
            if (get_sprite_attachment_offset(
                    sprite->source, sprite, &attachment, 1) == NULL) {
                attachment.vx = attachment.vy = attachment.vz = 0;
            }
            body->tail.scratch.naplass.particle_ticks--;
            if (body->tail.scratch.naplass.particle_ticks >= 0) {
                index = 9;
                effect_base = &secondary_sprite;
                for (; index >= 0; index--) {
                    SpriteFrameState *particle_sprite;
                    particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
                    if (particle != NULL) {

                        register_node(particle, project_sprite_chain);
                        particle_sprite = particle->sprite;

                        particle->update_callback = particle_callback;

                        particle->position->x.w.i =
                            position->x.w.i + attachment.vx +
                            (direction_x << TILE_SHIFT) + (generate_random_value() & 0x3F) - 0x1F;
                        particle->position->y.w.i =
                            position->y.w.i + attachment.vy +
                            (direction_y << TILE_SHIFT) + (generate_random_value() & 0x3F) - 0x1F;
                        particle->position->z.v =
                            position->z.v;
                        particle_fields = NODE_BODY(particle);
                        particle_fields->target_x = position->x.w.i + attachment.vx;
                        particle_fields->target_y = position->y.w.i + attachment.vy;
                        particle_fields->target_z = position->z.w.i + attachment.vz;
                        particle_fields->frames_left = 4;
                        particle_sprite->scale_x = particle_sprite->scale_y = ONE * 3 / 8;
                        particle_sprite->tpage_abr = BLEND_ADD_QUARTER;
                        particle_sprite->frame_entry = effect_base;
                        particle_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        particle_sprite->source = effect_base->source;
                        particle_sprite->frame_index = 0;
                        particle_sprite->frame_ticks = 0;
                        particle_sprite->color.word = 0x707070;
                        particle_fields->phase = NAPLASS_PARTICLE_SHRINK;
                    }
                }
            }
        }
        if ((sprite->frame_index == NAPLASS_SPELL_RELEASE_FRAME &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 3;
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        body->action_timer--;
        if (body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if ((sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) == 0) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != naplass_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, naplass_direction_frames, actor->creature.facing);
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_callback.handler = dispatch_monster_actions_with_special;
        advance_status_timers(actor);
        if (actor->creature.pending_turn_updates > 0) {
            actor->creature.pending_turn_updates--;
        }
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;

    default:
        return;
    }
}
