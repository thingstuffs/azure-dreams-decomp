#include "shared/audio_commands.h"
#include "dungeon/effect/screen.h"
#include "slus/imports.h"
#include "shared/actor_status_ids.h"
#include "sdk/abs.h"
/* Directional attack trails, target sprite distortion, and homing particles. */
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



s32 rand();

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

void (*const dungeon_1852800_entry)(DistortionStrikeSpellBody *, ObjectPosition *, SpriteFrameState *) = update_noasled_spell;

/* SpellEffectHeader.phase of update_target_distortion_strike_spell. */
enum DistortionStrikePhase {
    DISTORTION_STRIKE_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead */
    DISTORTION_STRIKE_FLY = 1, /* to the target tile */
    DISTORTION_STRIKE_ARRIVE = 2, /* six ticks, then the target is held */
    DISTORTION_STRIKE_DISTORT = 3, /* press the target into the ground, wider and flatter at random, then hit it */
    DISTORTION_STRIKE_RECOVER = 0xF0, /* the target gets its size back */
    DISTORTION_STRIKE_WAIT_PARTS = 0xFF, /* wait until no part is left, then remove */
};

/* Moves a particle trail to a directional target, distorts its sprite, applies the attack, and
   restores its scale. */
void update_noasled_spell(DistortionStrikeSpellBody *strike, ObjectPosition *position, SpriteFrameState *effect_sprite) {
    ObjectNodeHeader *source_object;
    s32 step_x;
    s32 step_y;
    s32 ground_height;
    s32 color;
    s32 height_delta;
    s32 spawn_value;
    s32 height_step;
    s32 jitter_base;
    s32 scale_random;
    s32 random_x;
    s32 random_y;
    s32 random_height;
    s32 jitter_count;
    s32 count;
    s32 rounded_x;
    s32 rounded_y;
    s32 rounded_height;
    s32 origin_x;
    s32 origin_y;
    u16 scale_y;
    u16 spawn_state;
    u16 scale_x;
    ActorRecord *target;
    ObjectPosition *jitter_position_x;
    ObjectPosition *jitter_position_y;
    ObjectPosition *burst_position;
    ObjectPosition *burst_position_y;
    ObjectPosition *target_position;
    SpriteFrameState *source_sprite;
    SpriteFrameState *sprite;
    HomingParticleInit *particle_data;
    ActorRecord *source;
    ObjectNodeHeader *object;
    ObjectPosition *particle_position;
    ActorRecord *found_target;
    ObjectPosition *height_position;
    u32 sprite_flags;
    void *texture_source;
    void *particle_callback;
    SpriteSourceEntry *particle_texture;

    source = strike->timed.effect.caster;
    source_sprite = NODE_HEADER(source)->sprite;
    count = FACING_DIRECTION(source->facing);
    step_x = dir_step_x[count];
    step_y = dir_step_y[count];
    spawn_state = strike->timed.effect.phase;
    strike->timed.ticks_left--;
    source_object = NODE_HEADER(source);
    if (spawn_state >= DISTORTION_STRIKE_FLY && spawn_state <= DISTORTION_STRIKE_DISTORT) {
        count = 3;
        if ((s16) spawn_state < DISTORTION_STRIKE_DISTORT) {
            count = 5;
        }
        particle_callback = &update_shrinking_effect_sprite;
        particle_texture = &secondary_sprite;
        while (count >= 0) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                s32 scale;
                void *callback;
                ObjectPosition *spawn_position;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                spawn_position = object->position;
                callback = particle_callback;
                object->update_callback = callback;
                spawn_position->x.v = position->x.v;
                particle_data = NODE_BODY(object);
                object->position->y.v = position->y.v;
                for (jitter_count = 1; jitter_count >= 0; jitter_count--) {
                    spawn_value = rand();
                    jitter_position_x = object->position;
                    jitter_base = ((u16)(jitter_position_x->x.w.i)) - 0x10;
                    jitter_position_x->x.w.i = jitter_base + (spawn_value % 32);
                    spawn_value = rand(spawn_value, jitter_position_x, jitter_base);
                    jitter_position_y = object->position;
                    jitter_base = ((u16)(jitter_position_y->y.w.i)) - 0x10;
                    jitter_position_y->y.w.i = jitter_base + (spawn_value % 32);
                }
                particle_position = object->position;
                object->position->z.w.i =
                    sample_terrain_surface_height(particle_position->x.w.i, particle_position->y.w.i,
                        position->z.w.i - 0x30);
                height_position = object->position;
                if (height_position->z.w.i >= 0x200) {
                    height_position->z.w.i = position->z.w.i;
                }
                position->z.w.i =
                    object->position->z.w.i;
                color = 0xC0C0C0;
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
                particle_data->spell = &strike->timed;
                particle_data->unk_4C = 0;
            }
            count -= 1;
        }
    }
    switch (strike->timed.effect.phase) {
    case DISTORTION_STRIKE_WAIT_RELEASE:
        if (*strike->timed.effect.context & ACTION_SPELL_RELEASED) {
            found_target = scan_actor_along_heading(source, source_sprite->tile_x, source_sprite->tile_y, source->facing,
                get_spell_range(SPELL_NOASLED));
            source->target = found_target;
            if (found_target == NULL) {
                source->target_tile_x = source_sprite->tile_x;
                source->target_tile_y = source_sprite->tile_y;
            } else {
                sprite = NODE_HEADER(found_target)->sprite;
                if (!(sprite->flags & SPRITE_OFFSCREEN) || !(effect_sprite->flags & SPRITE_OFFSCREEN)) {
                    source->target_tile_x = sprite->tile_x;
                    source->target_tile_y = sprite->tile_y;
                } else {
                    strike->timed.effect.phase = DISTORTION_STRIKE_RECOVER;
                    return;
                }
            }
            position->x.v = source_object->position->x.v;
            position->y.v = source_object->position->y.v;
            position->z.v = source_object->position->z.v;
            count = abs(source->target_tile_x - source_sprite->tile_x);
            jitter_count = abs(source->target_tile_y - source_sprite->tile_y);
            if (count < jitter_count) {
                count = jitter_count;
            }
            strike->timed.ticks_left = count * 4;
            position->velocity_x.v = step_x << 0x14;
            position->velocity_y.v = step_y << 0x14;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            strike->timed.effect.phase += 1;
            return;
        }
        break;

    case DISTORTION_STRIKE_FLY:
        if (strike->timed.ticks_left >= 0) {
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            return;
        }
        strike->timed.ticks_left = 6;
        strike->timed.effect.phase += 1;
        return;

    case DISTORTION_STRIKE_ARRIVE:
        if (strike->timed.ticks_left <= 0) {
            sprite_flags = ACTOR_MOTION_HELD;
            target = source->target;
            if (target == NULL) {
                strike->timed.effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
                return;
            }
            target->flags14 |= sprite_flags;
            strike->timed.ticks_left = 0x14;
            strike->timed.effect.phase += 1;
            return;
        }
        return;

    case DISTORTION_STRIKE_DISTORT:
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
            position->z.w.i - 0x30);
        for (count = 3; count >= 0; count--) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != NULL) {
                void *callback;
                register_node(object, project_sprite_chain);
                particle_data = NODE_BODY(object);
                sprite = object->sprite;
                callback = &update_homing_brightening_effect;
                object->update_callback = callback;
                rounded_x = rand();
                random_x = rounded_x;
                burst_position = object->position;
                origin_x = (u16)position->x.w.i;
                particle_data->target_x = origin_x;
                if (random_x < 0) {
                    rounded_x = random_x + 0x7F;
                }
                burst_position->x.w.i = ((origin_x + (random_x - ((rounded_x >> 7) << 7)))
                    - 0x40);
                rounded_y = rand(origin_x, burst_position);
                random_y = rounded_y;
                burst_position_y = object->position;
                origin_y = (u16)position->y.w.i;
                particle_data->target_y = origin_y;
                burst_position_y->y.w.i = ((origin_y + (random_y % 128))
                    - 0x40);
                rounded_height = rand(origin_y, burst_position_y);
                random_height = rounded_height;
                burst_position = object->position;
                particle_data->target_z = ground_height;
                burst_position->z.w.i = (ground_height + (random_height % 64)) - 0x80;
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
                particle_data->spell = &strike->timed;
                particle_data->unk_4C = 0;
            }
        }
        /* Reuse the object header view to preserve the target register through the height update. */
        object = NODE_HEADER(source->target);
        target_position = object->position;
        height_delta = target_position->z.w.i - 0x18;
        height_delta = ground_height - height_delta;
        height_step = height_delta / 10;
        target_position->z.w.i += height_step;
        sprite = object->sprite;
        if (sprite->scale_x >= 0x21C1) {
            sprite->scale_x = ONE * 2;
        }
        scale_random = rand();
        sprite->scale_x = sprite->scale_x + ((scale_random & 0x1FF) + 0x100);
        if (sprite->scale_y < 0x76C) {
            sprite->scale_y = ONE / 2;
        }
        sprite->scale_y = sprite->scale_y - ((rand() & 0xFF) + 0x80);
        if (strike->timed.ticks_left > 0) {
            return;
        }
        if (source->target == NULL) {
            strike->timed.effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
            return;
        }
        apply_attack_power_and_element_effects(source->target, 8, strike->timed.effect.variant, ACTOR_ELEMENT_WIND, source->facing, source, 2);
        strike->timed.ticks_left = 6;
        strike->timed.effect.phase = DISTORTION_STRIKE_RECOVER;
        return;

    case DISTORTION_STRIKE_RECOVER:
        sprite = NODE_HEADER(source->target)->sprite;
        scale_x = sprite->scale_x;
        scale_y = sprite->scale_y;
        sprite->scale_x = scale_x + ((ONE - scale_x) >> 2);
        sprite->scale_y = scale_y + ((ONE - scale_y) >> 2);
        if (strike->timed.ticks_left <= 0) {
            sprite->scale_x = sprite->scale_y = ONE;
            strike->timed.effect.phase = DISTORTION_STRIKE_WAIT_PARTS;
            source->target->flags14 &= ~ACTOR_MOTION_HELD;
            return;
        }
        return;

    case DISTORTION_STRIKE_WAIT_PARTS:
        if (strike->timed.particle_flags & SPELL_PART_ALIVE) {
            strike->timed.particle_flags &= ~SPELL_PART_ALIVE;
            return;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(strike);
    }
}

/* Set flag 0x20 and apply a randomized effect to an eligible attached object. */
void try_apply_attached_actor_status(ActorRecord *owner) {
    u32 flags;
    ActorRecord *object;

    object = owner->target;
    if (object != NULL) {
        flags = object->flags14;
        if (flags & ACTOR_RESIST_PARALYSIS) return;
        if (flags & ACTOR_ELEMENT_FIRE) {
            object->flags1C |= ACTOR_PARALYZED;
            set_or_clear_actor_status_slot(owner->target, STATUS_PARALYSIS, (rand() & 0x3F) | 0x20);
        }
    }
}

/* Decreases paired state values by 0x80, invokes the state handler, and sets flags. */
void update_shrinking_effect_sprite(HomingShrinkParticle *owner, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 adjusted_value;

    adjusted_value = sprite->scale_y - 0x80;
    sprite->scale_x = sprite->scale_y = adjusted_value;
    owner->spell->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        NODE_MARK_REMOVE(owner);
    }
}

/* Ease the position toward its target, brighten the primitive, and flag completion. */
void update_homing_brightening_effect(HomingBrightenParticle *effect, struct ObjectPosition *position, SpriteFrameState *sprite) {
    TimedSpellBody *owner;

    position->x.w.i += (effect->target_x - position->x.w.i) / 12;
    position->y.w.i += (effect->target_y - position->y.w.i) / 12;
    position->z.w.i += (effect->target_z - position->z.w.i) / 10;
    sprite->color.word += 0xC0C0C;
    owner = effect->spell;
    owner->particle_flags |= SPELL_PART_ALIVE;
    advance_sprite_animation_and_textures(sprite);
    if ((u8) sprite->color.word >= 0x91U) {
        NODE_MARK_REMOVE(effect);
    }
}
