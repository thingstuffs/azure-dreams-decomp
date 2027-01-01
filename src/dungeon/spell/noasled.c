/* Noasled leaves a ground trail, flattens the target sprite and resets both scales to ONE after the hit. */
#include "shared/audio_commands.h"
#include "dungeon/effect/screen.h"
#include "slus/imports.h"
#include "shared/actor_status_ids.h"
#include "sdk/abs.h"
#include "modules/dungeon_ovl_1852800.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/group_callback_bodies.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "engine/node/allocation.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/direction.h"
#include "engine/node/registration.h"
#include "shared/spell_ids.h"
#include "sdk/rand.h"

/* Both groups initialize the spell link and the tail. Only the burst sets the target coordinates. */
typedef struct HomingParticleInit {
    /* PAD: Bytes 0x04-0x0B, 0x12-0x4B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    TimedSpellBody *spell;
    u8 pad_04[8];
    u16 target_x;
    u16 target_y;
    s16 target_z;
    u8 pad_12[0x3A];
    s16 unk_4C;
} HomingParticleInit;

void (*const noasled_entry)(TimedSpellBody *, ObjectPosition *, SpriteFrameState *) = update_noasled_spell;

/* SpellEffectHeader.phase of update_noasled_spell. */
enum DistortionStrikePhase {
    DISTORTION_STRIKE_WAIT_RELEASE = 0, /* wait for the release, then aim at the first actor ahead; if it and the
                                         * spell are both off screen, skip the flight and the hit */
    DISTORTION_STRIKE_FLY = 1, /* to the target tile */
    DISTORTION_STRIKE_ARRIVE = 2, /* six ticks, then hold the target; without a target go to
                                   * DISTORTION_STRIKE_WAIT_PARTS */
    DISTORTION_STRIKE_DISTORT = 3, /* press the target into the ground, wider and flatter at random, then hit it */
    DISTORTION_STRIKE_RECOVER = 0xF0, /* the target gets its size back */
    DISTORTION_STRIKE_WAIT_PARTS = 0xFF, /* wait until no part is left, then remove */
};

/* Moves a particle trail to a directional target, distorts its sprite, applies the attack, and
   restores its scale. */
void update_noasled_spell(TimedSpellBody *strike, ObjectPosition *position, SpriteFrameState *effect_sprite) {
    ObjectNodeHeader *source_object;
    s32 step_x;
    s32 step_y;
    s32 ground_height;
    s32 color;
    s32 scale_random;
    s32 jitter_count;
    s32 facing_count_or_distance;
    u16 strike_phase;
    ActorRecord *target;
    ObjectPosition *target_position;
    SpriteFrameState *source_sprite;
    SpriteFrameState *sprite;
    HomingParticleInit *particle_data;
    ActorRecord *source;
    ObjectNodeHeader *object;
    ActorRecord *found_target;
    u32 sprite_flags;
    void *texture_source;
    SpriteSourceEntry *particle_texture;

    source = strike->effect.caster;
    source_sprite = NODE_HEADER(source)->sprite;
    facing_count_or_distance = FACING_DIRECTION(source->creature.facing);
    step_x = dir_step_x[facing_count_or_distance];
    step_y = dir_step_y[facing_count_or_distance];
    strike_phase = strike->effect.phase;
    strike->ticks_left--;
    source_object = NODE_HEADER(source);
    if (strike_phase >= DISTORTION_STRIKE_FLY && strike_phase <= DISTORTION_STRIKE_DISTORT) {
        facing_count_or_distance = 3;
        if ((s16)strike_phase < DISTORTION_STRIKE_DISTORT) {
            facing_count_or_distance = 5;
        }
        particle_texture = &secondary_sprite;
        while (facing_count_or_distance >= 0) {
            object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                s32 scale;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                object->update_callback = update_shrinking_effect_sprite;
                object->position->x.v = position->x.v;
                particle_data = NODE_BODY(object);
                object->position->y.v = position->y.v;
                for (jitter_count = 1; jitter_count >= 0; jitter_count--) {
                    object->position->x.w.i += rand() % 32 - 16;
                    object->position->y.w.i += rand() % 32 - 16;
                }
                object->position->z.w.i =
                    sample_terrain_surface_height(object->position->x.w.i, object->position->y.w.i,
                                                  position->z.w.i - 48);
                if (object->position->z.w.i >= TERRAIN_NO_FLOOR) {
                    object->position->z.w.i = position->z.w.i;
                }
                position->z.w.i = object->position->z.w.i;
                color = COLOR_BRIGHT_GRAY;
                scale = 0x1400;
                sprite_flags = sprite->flags;
                sprite->scale_x = sprite->scale_y = scale;
                sprite->tpage_abr = 0;
                sprite->color.word = color;
                sprite->frame_entry = particle_texture;
                sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->flags = sprite_flags;
                texture_source = particle_texture->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->source = texture_source;
                particle_data->spell = strike;
                particle_data->unk_4C = 0;
            }
            facing_count_or_distance -= 1;
        }
    }
    switch (strike->effect.phase) {
    case DISTORTION_STRIKE_WAIT_RELEASE:
        if (*strike->effect.context & ACTION_SPELL_RELEASED) {
            found_target = scan_actor_along_heading(source, source_sprite->tile_x, source_sprite->tile_y,
                                                    source->creature.facing, get_spell_range(SPELL_NOASLED));
            source->creature.target = found_target;
            if (found_target == NULL) {
                source->creature.target_tile_x = source_sprite->tile_x;
                source->creature.target_tile_y = source_sprite->tile_y;
            } else {
                sprite = NODE_HEADER(found_target)->sprite;
                if (!(sprite->flags & SPRITE_OFFSCREEN) || !(effect_sprite->flags & SPRITE_OFFSCREEN)) {
                    source->creature.target_tile_x = sprite->tile_x;
                    source->creature.target_tile_y = sprite->tile_y;
                } else {
                    strike->effect.phase = DISTORTION_STRIKE_RECOVER;
                    return;
                }
            }
            position->x.v = source_object->position->x.v;
            position->y.v = source_object->position->y.v;
            position->z.v = source_object->position->z.v;
            facing_count_or_distance = abs(source->creature.target_tile_x - source_sprite->tile_x);
            jitter_count = abs(source->creature.target_tile_y - source_sprite->tile_y);
            if (facing_count_or_distance < jitter_count) {
                facing_count_or_distance = jitter_count;
            }
            strike->ticks_left = facing_count_or_distance * 4;
            position->velocity_x.v = step_x << 20;
            position->velocity_y.v = step_y << 20;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            strike->effect.phase += 1;
            return;
        }
        break;

    case DISTORTION_STRIKE_FLY:
        if (strike->ticks_left >= 0) {
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            return;
        }
        strike->ticks_left = 6;
        strike->effect.phase += 1;
        return;

    case DISTORTION_STRIKE_ARRIVE:
        if (strike->ticks_left <= 0) {
            target = source->creature.target;
            if (target == NULL) {
                strike->effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
                return;
            }
            target->creature.property_flags |= ACTOR_MOTION_HELD;
            strike->ticks_left = 20;
            strike->effect.phase += 1;
            return;
        }
        return;

    case DISTORTION_STRIKE_DISTORT:
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      position->z.w.i - 48);
        for (facing_count_or_distance = 3; facing_count_or_distance >= 0; facing_count_or_distance--) {
            object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                register_node(object, project_sprite_chain);
                particle_data = NODE_BODY(object);
                sprite = object->sprite;
                object->update_callback = update_homing_brightening_effect;
                object->position->x.w.i = (particle_data->target_x = position->x.w.i) + rand() % 128 - 64;
                object->position->y.w.i = (particle_data->target_y = position->y.w.i) + rand() % 128 - 64;
                object->position->z.w.i = (particle_data->target_z = ground_height) + rand() % 64 - 128;
                color = 0x101010;
                sprite_flags = sprite->flags;
                sprite->scale_x = sprite->scale_y = ONE;
                sprite->tpage_abr = BLEND_ADD;
                sprite->color.word = color;
                sprite->frame_entry = homing_particle_sprite_entries;
                sprite_flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->flags = sprite_flags;
                texture_source = homing_particle_sprite_entries[0].source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->source = texture_source;
                particle_data->spell = strike;
                particle_data->unk_4C = 0;
            }
        }
        /* Reuse the object header view to preserve the target register through the height update. */
        object = NODE_HEADER(source->creature.target);
        target_position = object->position;
        target_position->z.w.i += (ground_height + 0x18 - target_position->z.w.i) / 10;
        sprite = object->sprite;
        if (sprite->scale_x >= 0x21C1) {
            sprite->scale_x = ONE * 2;
        }
        scale_random = rand();
        sprite->scale_x += (scale_random & 0x1FF) + 0x100;
        if (sprite->scale_y < 0x76C) {
            sprite->scale_y = ONE / 2;
        }
        sprite->scale_y -= (rand() & 0xFF) + 0x80;
        if (strike->ticks_left > 0) {
            return;
        }
        if (source->creature.target == NULL) {
            strike->effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
            return;
        }
        apply_attack_power_and_element_effects(source->creature.target, 8, strike->effect.variant, ACTOR_ELEMENT_WIND,
                                               source->creature.facing, source, 2);
        strike->ticks_left = 6;
        strike->effect.phase = DISTORTION_STRIKE_RECOVER;
        return;

    case DISTORTION_STRIKE_RECOVER:
        sprite = NODE_HEADER(source->creature.target)->sprite;
        sprite->scale_x += (ONE - sprite->scale_x) >> 2;
        sprite->scale_y += (ONE - sprite->scale_y) >> 2;
        if (strike->ticks_left <= 0) {
            sprite->scale_x = sprite->scale_y = ONE;
            strike->effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
            source->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
            return;
        }
        return;

    case DISTORTION_STRIKE_WAIT_PARTS:
        if (strike->particle_flags & SPELL_PART_ALIVE) {
            strike->particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(strike);
    }
}

/* Paralyses the caster's target for a random time if it is of the fire element and can be paralysed. */
void paralyze_fire_element_target(ActorRecord *owner) {
    u32 flags;
    ActorRecord *target;

    target = owner->creature.target;
    if (target != NULL) {
        flags = target->creature.property_flags;
        if (flags & ACTOR_RESIST_PARALYSIS) return;
        if (flags & ACTOR_ELEMENT_FIRE) {
            target->creature.state_flags |= ACTOR_PARALYZED;
            set_or_clear_actor_status_slot(owner->creature.target, STATUS_PARALYSIS, (rand() & 0x3F) | 0x20);
        }
    }
}

/* Shrinks the trail sprite, marks a spell part alive and removes the sprite when its animation ends. */
void update_shrinking_effect_sprite(HomingShrinkParticle *particle, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    u16 scale;

    scale = sprite->scale_y - 0x80;
    sprite->scale_x = sprite->scale_y = scale;
    particle->spell->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(particle);
    }
}

/* Ease the position toward its target, brighten the primitive, and flag completion. */
void update_homing_brightening_effect(HomingBrightenParticle *effect, struct ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    TimedSpellBody *owner;

    position->x.w.i += (effect->target_x - position->x.w.i) / 12;
    position->y.w.i += (effect->target_y - position->y.w.i) / 12;
    position->z.w.i += (effect->target_z - position->z.w.i) / 10;
    sprite->color.word += 0xC0C0C;
    owner = effect->spell;
    owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if ((u8)sprite->color.word >= 0x91U) {
        NODE_MARK_REMOVE(effect);
    }
}
