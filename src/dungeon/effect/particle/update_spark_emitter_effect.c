#include "slus.h"
#include "dungeon/effect/screen.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "dungeon/effect/particle/entry_play_sound_if_enabled.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"

M2C_UNK func_800245BC();
void spark_particle_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawns particles, moves the effect, and restores its owner after the fade. */
void update_spark_emitter_effect(DirectionalParticleChainBody *effect, ObjectPosition *position) {
    s16 state;
    s32 burst_speed;
    s32 burst_kind;
    s16 burst_height;
    s32 random_drop;
    s32 effect_index;
    ActorRecord *owner;
    SpriteFrameState *owner_sprite;
    SpriteFrameState *sprite;
    ObjectPosition *debris;
    SparkMotionBody *spark;
    ObjectPosition *owner_position;
    ObjectNodeHeader *particle;

    if (effect->state == 0) {
        if (!(effect->chain_index & 1)) {
            func_800245BC(NODE_HEADER(effect), rand() & 7, 0xF0, (rand() & 0xFF) | 0x80, 0, 0,
                (s16)(-0x20 - (rand() & 0x1F)));
        }
        particle = allocate_flagged_object_node(0x212);
        if (particle != NULL) {
            s32 random_offset;

            spark = NODE_BODY(particle);
            spark->remaining_ticks = 9;
            particle->update_callback = spark_particle_update_address;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            debris = particle->position;
            debris->x.w.i = position->x.w.i + ((rand() & 0x1F) - 0x10);
            debris->y.w.i = position->y.w.i + ((rand() & 0x1F) - 0x10);
            debris->z.w.i = position->z.w.i + ((rand() & 7) - 4);
            sprite = particle->sprite;
            sprite->scale_x = 0x2000;
            sprite->scale_y = 0x1000;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
            select_record_entry_and_value(sprite, spark_sprite_entries, 0);
            advance_sprite_animation_and_textures(sprite);
            advance_sprite_animation_and_textures(sprite);
        }
        effect->timer--;
        if ((s16)effect->timer <= 0) {
            if (effect->has_target != 0) {
                for (effect_index = 0; effect_index < 4; effect_index++) {
                    burst_kind = rand() & 7;
                    burst_speed = (rand() & 0xFF) | 0x80;
                    random_drop = rand() & 0x1F;
                    burst_height = -0x20;
                    burst_height -= random_drop;
                    func_800245BC(NODE_HEADER(effect), burst_kind, 0xF0, burst_speed, 0, 0, burst_height);
                }
                for (effect_index = 0; effect_index < 2; effect_index++) {
                    particle = allocate_flagged_object_node(0x212);
                    spark = NODE_BODY(particle);
                    if (particle != NULL) {
                        s32 random_offset = 0xB;

                        spark->remaining_ticks = 0xD;
                        owner_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        spark->velocity_x = ((rand() & 0x7FFF) << 5) - 0x80000;
                        spark->velocity_y = ((rand() & 0x7FFF) << 5) - 0x80000;
                        spark->velocity_z = ((rand() & 0x3FFF) << 5) - 0x80000;
                        debris = particle->position;
                        debris->x.w.i = owner_position->x.w.i + ((rand() & 0xF) - 8);
                        debris->y.w.i = owner_position->y.w.i + ((rand() & 1) - 1);
                        debris->z.w.i = (owner_position->z.w.i - 0x20);
                        sprite = particle->sprite;
                        sprite->scale_x = sprite->scale_y = 0x1000;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
                    }
                }
                for (effect_index = 0; effect_index < 2; effect_index++) {
                    particle = allocate_flagged_object_node(0x212);
                    if (particle != NULL) {
                        s32 random_offset;

                        spark = NODE_BODY(particle);
                        spark->remaining_ticks = 0xB;
                        owner_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                        debris = particle->position;
                        debris->x.w.i = owner_position->x.w.i + ((rand() & 0xF) - 8);
                        debris->y.w.i = owner_position->y.w.i + ((rand() & 1) - 1);
                        debris->z.w.i = owner_position->z.w.i;
                        sprite = particle->sprite;
                        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x80;
                        sprite->depth_bias = 7;
                        if (effect_index == 0) {
                            sprite->scale_x = 0x1000;
                            sprite->scale_y = 0x2000;
                            debris->z.w.i -= 0x14;
                        } else {
                            sprite->scale_x = 0x2000;
                            sprite->scale_y = 0x1000;
                        }
                        select_record_entry_and_value(sprite, spark_sprite_entries, 0);
                    }
                }
                if (effect->chain_index == 4) {
                    apply_attack_power_and_element_effects(effect->target, 0x10, effect->spell_variant, 1,
                        (effect->direction << 9), effect->caster, 2);
                    if (effect->chain_index == 4) {
                        effect->state = 1;
                        owner = effect->target;
                        owner_sprite = NODE_HEADER(owner)->sprite;
                        owner->flags1C |= ACTOR_NO_STATUS_TINT;
                        owner_sprite->color.c.r = owner_sprite->color.c.g = owner_sprite->color.c.b = 0x30;
                        effect->timer = 0;
                    } else {
                        NODE_HEADER(effect)->flags |= NODE_REMOVE;
                        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                        return;
                    }
                } else {
                    NODE_HEADER(effect)->flags |= NODE_REMOVE;
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                    return;
                }
            } else {
                effect->state = 1;
            }
        }

        if (check_adjacent_tile_height_clearance(position->x.w.i, position->y.w.i, position->z.w.i,
            effect->target) == 0) {
            position->x.v += effect->velocity_x;
            position->y.v += effect->velocity_y;
            position->z.v += effect->velocity_z;
        } else {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
    state = effect->state;
    if (state == 1) {
        effect->timer++;
        if ((s16)effect->timer >= 0x15) {
            if ((effect->chain_index == 4) && (effect->has_target == state)) {
                effect->target->flags1C &= ~ACTOR_NO_STATUS_TINT;
                owner_sprite = NODE_HEADER(effect->target)->sprite;
                owner_sprite->color.c.r = owner_sprite->color.c.g = owner_sprite->color.c.b = 0x80;
            }
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
