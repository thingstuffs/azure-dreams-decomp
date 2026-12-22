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

M2C_UNK func_800245BC();
void spark_particle_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawns particles, moves the effect, and restores its owner after the fade. */
void update_spark_emitter_effect(DirectionalParticleChainBody *effect, ObjectPosition *position) {
    s16 state;
    s16 effect_type;
    s32 spark_speed;
    s32 burst_speed;
    s32 spark_kind;
    s32 burst_kind;
    s16 burst_height;
    s32 random_drop;
    s32 effect_index;
    s32 neutral_color;
    s32 double_scale;
    s32 unit_scale;
    u16 ticks_left;
    u16 fade_ticks;
    ActorRecord *owner;
    ActorRecord *owner_flags;
    SpriteFrameState *owner_sprite;
    SpriteFrameState *sprite;
    ObjectPosition *debris;
    SparkMotionBody *spark;
    ObjectPosition *owner_position;
    ObjectNodeHeader *particle;

    if (effect->state == 0) {
        if (!(effect->chain_index & 1)) {
            spark_kind = rand() & 7;
            spark_speed = (rand() & 0xFF) | 0x80;
            func_800245BC(NODE_HEADER(effect), spark_kind, 0xF0, spark_speed, 0, 0,
                (s32) (s16) (-0x20 - (rand() & 0x1F)));
        }
        particle = allocate_flagged_object_node(0x212);
        if (particle != NULL) {
            s32 random_offset;
            s32 coordinate;
            s32 random_offset_3;
            s32 coordinate_3;
            s32 random_offset_2;
            s32 coordinate_2;

            spark = NODE_BODY(particle);
            spark->remaining_ticks = 9;
            particle->update_callback = spark_particle_update_address;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            debris = particle->position;
            random_offset = rand() & 0x1F;
            coordinate = ((u16) position->x.w.i);

            coordinate -= 0x10;
            coordinate += random_offset;
            debris->x.w.i = (s16) coordinate;
            random_offset_3 = rand() & 0x1F;
            coordinate_3 = ((u16) position->y.w.i);

            coordinate_3 -= 0x10;
            coordinate_3 += random_offset_3;
            debris->y.w.i = (s16) coordinate_3;
            random_offset_2 = rand() & 7;
            coordinate_2 = ((u16) position->z.w.i);

            coordinate_2 -= 4;
            coordinate_2 += random_offset_2;
            debris->z.w.i = (s16) coordinate_2;
            sprite = particle->sprite;
            sprite->scale_x = 0x2000;
            sprite->scale_y = 0x1000;
            sprite->color.c.b = 0x80;
            sprite->color.c.g = 0x80;
            sprite->color.c.r = 0x80;
            select_record_entry_and_value(sprite, spark_sprite_entries, 0);
            advance_sprite_animation_and_textures(sprite);
            advance_sprite_animation_and_textures(sprite);
        }
        ticks_left = effect->timer - 1;
        effect->timer = ticks_left;
        if ((ticks_left << 0x10) <= 0) {
            if (effect->has_target != 0) {
                for (effect_index = 0; effect_index < 4; effect_index++) {
                    burst_kind = rand() & 7;
                    burst_speed = (rand() & 0xFF) | 0x80;
                    random_drop = rand() & 0x1F;
                    burst_height = -0x20;
                    burst_height -= random_drop;
                    func_800245BC(NODE_HEADER(effect), burst_kind, 0xF0, burst_speed, 0, 0, burst_height);
                }
                effect_index = 0;
                do {
                    particle = allocate_flagged_object_node(0x212);
                    spark = NODE_BODY(particle);
                    if (particle != NULL) {
                        s32 random_offset = 0xB;
                        s32 coordinate;

                        spark->remaining_ticks = 0xD;
                        owner_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                        spark->velocity_x = (s32) (((rand() & 0x7FFF) << 5) + 0xFFF80000);
                        spark->velocity_y = (s32) (((rand() & 0x7FFF) << 5) + 0xFFF80000);
                        spark->velocity_z = (s32) (((rand() & 0x3FFF) << 5) + 0xFFF80000);
                        debris = particle->position;
                        random_offset = rand() & 0xF;
                        coordinate = (u16)owner_position->x.w.i;
                        coordinate -= 8;
                        coordinate += random_offset;
                        debris->x.w.i = (s16) coordinate;
                        random_offset = rand() & 1;
                        coordinate = (u16)owner_position->y.w.i;
                        coordinate -= 1;
                        coordinate += random_offset;
                        debris->y.w.i = (s16) coordinate;
                        debris->z.w.i = (owner_position->z.w.i - 0x20);
                        sprite = particle->sprite;
                        sprite->scale_y = 0x1000;
                        sprite->scale_x = 0x1000;
                        sprite->color.c.b = 0x80;
                        sprite->color.c.g = 0x80;
                        sprite->color.c.r = 0x80;
                        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
                    }
                    effect_index += 1;
                } while (effect_index < 2);
                unit_scale = 0x1000;
                effect_index = 0;
                neutral_color = 0x80;
                double_scale = 0x2000;
                do {
                    particle = allocate_flagged_object_node(0x212);
                    if (particle != NULL) {
                        s32 random_offset = 0xB;
                        s32 coordinate;

                        spark = NODE_BODY(particle);
                        spark->remaining_ticks = random_offset;
                        owner_position = NODE_HEADER(effect->target)->position;
                        particle->update_callback = spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags = (u16) (sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
                        debris = particle->position;
                        random_offset = rand() & 0xF;
                        coordinate = (u16)owner_position->x.w.i;
                        coordinate -= 8;
                        coordinate += random_offset;
                        debris->x.w.i = (s16) coordinate;
                        random_offset = rand() & 1;
                        coordinate = (u16)owner_position->y.w.i;
                        coordinate -= 1;
                        coordinate += random_offset;
                        debris->y.w.i = (s16) coordinate;
                        debris->z.w.i = owner_position->z.w.i;
                        sprite = particle->sprite;
                        sprite->color.c.b = neutral_color;
                        sprite->color.c.g = neutral_color;
                        sprite->color.c.r = neutral_color;
                        sprite->depth_bias = 7;
                        if (effect_index == 0) {
                            sprite->scale_x = unit_scale;
                            sprite->scale_y = double_scale;
                            debris->z.w.i -= 0x14;
                        } else {
                            sprite->scale_x = double_scale;
                            sprite->scale_y = unit_scale;
                        }
                        select_record_entry_and_value(sprite, spark_sprite_entries, 0);
                    }
                    effect_index += 1;
                } while (effect_index < 2);
                effect_type = effect->chain_index;
                if (effect_type == 4) {
                    apply_attack_power_and_element_effects(effect->target, 0x10, effect->spell_variant, 1,
                        (s32) (s16) (effect->direction << 9), effect->caster, 2);
                    if (effect->chain_index == effect_type) {
                        owner = effect->target;
                        effect->state = 1;
                        owner_sprite = NODE_HEADER(owner)->sprite;
                        owner->flags1C = (owner->flags1C | 0x10000000);
                        owner_sprite->color.c.b = 0x30;
                        owner_sprite->color.c.g = 0x30;
                        owner_sprite->color.c.r = 0x30;
                        effect->timer = 0;
                    } else {
                        NODE_HEADER(effect)->flags =
                            (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
                        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                        return;
                    }
                } else {
                    NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                    return;
                }
            } else {
                effect->state = 1;
            }
        }

        if ((check_adjacent_tile_height_clearance(((u16) position->x.w.i), ((u16) position->y.w.i),
            (s16) ((u16) position->z.w.i), effect->target) << 0x10) == 0) {
            position->x.v = (s32) (position->x.v
                + effect->velocity_x);
            position->y.v = (s32) (position->y.v
                + effect->velocity_y);
            position->z.v = (s32) (position->z.v
                + effect->velocity_z);
        } else {
            NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }
    }
    state = effect->state;
    if (state == 1) {
        fade_ticks = effect->timer + 1;
        effect->timer = fade_ticks;
        if ((s16) fade_ticks >= 0x15) {
            if ((effect->chain_index == 4) && (effect->has_target == state)) {
                owner_flags = effect->target;
                owner_flags->flags1C = (owner_flags->flags1C & 0xEFFFFFFF);
                owner_sprite = NODE_HEADER(effect->target)->sprite;
                owner_sprite->color.c.b = 0x80;
                owner_sprite->color.c.g = 0x80;
                owner_sprite->color.c.r = 0x80;
            }
            NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | NODE_REMOVE);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
