#include "slus.h"
#include "shared/object_node.h"
#include "dungeon/effect/particle.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "shared/object_links.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "engine/node.h"
#include "dungeon/actor.h"
#include "dungeon/data.h"



typedef struct S_81814EDC_1 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    M2C_UNK * unk_10;
    u8 pad_14[0xE];
    s16 unk_22;
} S_81814EDC_1;

   /* source in update_spark_emitter_effect */

typedef struct S_81814EDC_4 {
    u8 pad_00[0x2];
    s16 unk_02;
    u8 pad_04[0x2];
    s16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} S_81814EDC_4;

typedef struct S_81814EDC_5 {
    u8 pad_00[0x2];
    s16 unk_02;
    u8 pad_04[0x2];
    s16 unk_06;
    u8 pad_08[0x2];
    s16 unk_0A;
    u8 pad_0C[0x4C];
    s32 unk_58;
    s32 unk_5C;
    s32 unk_60;
} S_81814EDC_5;

typedef struct S_81814EDC_7_pre {
    void * unk_00;
    u8 pad_04[0x14];
} S_81814EDC_7_pre;   /* the 0x18 bytes before source_owner in update_spark_emitter_effect, addressed as source_owner[-1] */





typedef struct S_81814EDC_12_pre {
    void * unk_00;
    void * unk_04;
    u8 pad_08[0x10];
} S_81814EDC_12_pre;   /* the 0x18 bytes before ((S_81814EDC_0 *)arg0)->unk_30 in update_spark_emitter_effect, addressed as ((S_81814EDC_0 *)arg0)->unk_30[-1] */

M2C_UNK func_800245BC();
void apply_attack_power_and_element_effects();
extern M2C_UNK spark_particle_update_address;

/* Spawns particles, moves the effect, and restores its owner after the fade. */
void update_spark_emitter_effect(DirectionalParticleChainBody *effect, ObjectPosition *position) {
    s16 state;
    s16 effect_type;
    s32 spark_speed;
    s32 burst_speed;
    s32 spark_kind;
    s32 burst_kind;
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
    S_81814EDC_5 *debris;
    ObjectPosition *owner_position;
    ObjectNodeHeader *particle;

    if (effect->state == 0) {
        if (!(effect->chain_index & 1)) {
            spark_kind = rand() & 7;
            spark_speed = (rand() & 0xFF) | 0x80;
            func_800245BC(((void *)effect) - 0x20, spark_kind, 0xF0, spark_speed, 0, 0,
                (s32) (s16) (-0x20 - (rand() & 0x1F)));
        }
        particle = allocate_flagged_object_node(0x212);
        if (particle != NULL) {
            ((S_81814EDC_1 *)particle)->unk_22 = 9;
            particle->update_callback = &spark_particle_update_address;
            register_node(particle, project_sprite_chain);
            sprite = particle->sprite;
            sprite->flags = (u16) (sprite->flags | 0xC);
            debris = particle->position;
            {
                s32 random_offset = rand() & 0x1F;
                s32 coordinate;
                coordinate = ((u16) position->x.w.i);

                coordinate -= 0x10;
                coordinate += random_offset;
                debris->unk_02 = (s16) coordinate;
            }
            {
                s32 random_offset = rand() & 0x1F;
                s32 coordinate;
                coordinate = ((u16) position->y.w.i);

                coordinate -= 0x10;
                coordinate += random_offset;
                debris->unk_06 = (s16) coordinate;
            }
            {
                s32 random_offset = rand() & 7;
                s32 coordinate;
                coordinate = ((u16) position->z.w.i);

                coordinate -= 4;
                coordinate += random_offset;
                debris->unk_0A = (s16) coordinate;
            }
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
            effect_index = 0;
            if (effect->has_target != 0) {
loop_effects:
                effect_index += 1;
                burst_kind = rand() & 7;
                burst_speed = (rand() & 0xFF) | 0x80;
                func_800245BC(((void *)effect) - 0x20, burst_kind, 0xF0, burst_speed, 0, 0,
                    (s32) (s16) (-0x20 - (rand() & 0x1F)));
                if (effect_index < 4) {
                    goto loop_effects;
                }
                effect_index = 0;
                do {
                    particle = allocate_flagged_object_node(0x212);
                    debris = NODE_BODY(particle);
                    if (particle != NULL) {
                        s32 random_offset = 0xB;
                        s32 coordinate;

                        debris->unk_02 = 0xD;
                        owner_position = ((S_81814EDC_12_pre *)(effect->unk_30.p))[-1].unk_00;
                        particle->update_callback = &spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags = (u16) (sprite->flags | 0xC);
                        debris->unk_58 = (s32) (((rand() & 0x7FFF) << 5) + 0xFFF80000);
                        debris->unk_5C = (s32) (((rand() & 0x7FFF) << 5) + 0xFFF80000);
                        debris->unk_60 = (s32) (((rand() & 0x3FFF) << 5) + 0xFFF80000);
                        debris = particle->position;
                        random_offset = rand() & 0xF;
                        coordinate = (u16)owner_position->x.w.i;
                        coordinate -= 8;
                        coordinate += random_offset;
                        debris->unk_02 = (s16) coordinate;
                        random_offset = rand() & 1;
                        coordinate = (u16)owner_position->y.w.i;
                        coordinate -= 1;
                        coordinate += random_offset;
                        debris->unk_06 = (s16) coordinate;
                        debris->unk_0A = (owner_position->z.w.i - 0x20);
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

                        ((S_81814EDC_1 *)particle)->unk_22 = random_offset;
                        owner_position = ((S_81814EDC_7_pre *)(effect->unk_30.p))[-1].unk_00;
                        particle->update_callback = &spark_particle_update_address;
                        register_node(particle, project_sprite_chain);
                        sprite = particle->sprite;
                        sprite->flags = (u16) (sprite->flags | 0xC);
                        debris = particle->position;
                        random_offset = rand() & 0xF;
                        coordinate = (u16)owner_position->x.w.i;
                        coordinate -= 8;
                        coordinate += random_offset;
                        debris->unk_02 = (s16) coordinate;
                        random_offset = rand() & 1;
                        coordinate = (u16)owner_position->y.w.i;
                        coordinate -= 1;
                        coordinate += random_offset;
                        debris->unk_06 = (s16) coordinate;
                        debris->unk_0A = owner_position->z.w.i;
                        sprite = particle->sprite;
                        sprite->color.c.b = neutral_color;
                        sprite->color.c.g = neutral_color;
                        sprite->color.c.r = neutral_color;
                        sprite->depth_bias = 7;
                        if (effect_index == 0) {
                            sprite->scale_x = unit_scale;
                            sprite->scale_y = double_scale;
                            ((S_81814EDC_4 *)debris)->unk_0A -= 0x14;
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
                    apply_attack_power_and_element_effects(effect->unk_30.p, 0x10, effect->spell_variant, 1,
                        (s32) (s16) (effect->direction << 9), effect->unk_2C.s, 2);
                    if (effect->chain_index == effect_type) {
                        owner = effect->unk_30.p;
                        effect->state = 1;
                        owner_sprite = ((SpriteLinkPrefixView *)owner)[-1].sprite;
                        owner->flags1C = (owner->flags1C | 0x10000000);
                        owner_sprite->color.c.b = 0x30;
                        owner_sprite->color.c.g = 0x30;
                        owner_sprite->color.c.r = 0x30;
                        effect->timer = 0;
                    } else {
                        NODE_HEADER(effect)->flags =
                            (u16) (NODE_HEADER(effect)->flags | 0x8000);
                        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                        return;
                    }
                } else {
                    NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
                    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                    return;
                }
            } else {
                effect->state = 1;
            }
        }
        {

            if ((check_adjacent_tile_height_clearance(((u16) position->x.w.i), ((u16) position->y.w.i),
                (s16) ((u16) position->z.w.i), effect->unk_30.p) << 0x10) == 0) {
                {
                    s32 velocity = effect->velocity_x;
                    position->x.v = (s32) (position->x.v
                        + velocity);
                }
                position->y.v = (s32) (position->y.v
                    + effect->velocity_y);
                position->z.v = (s32) (position->z.v
                    + effect->velocity_z);
            } else {
                NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                return;
            }
        }
    }
    state = effect->state;
    if (state == 1) {
        fade_ticks = effect->timer + 1;
        effect->timer = fade_ticks;
        if ((s16) fade_ticks >= 0x15) {
            if ((effect->chain_index == 4) && (effect->has_target == state)) {
                owner_flags = effect->unk_30.p;
                owner_flags->flags1C = (owner_flags->flags1C & 0xEFFFFFFF);
                owner_sprite = ((S_81814EDC_12_pre *)(effect->unk_30.p))[-1].unk_04;
                owner_sprite->color.c.b = 0x80;
                owner_sprite->color.c.g = 0x80;
                owner_sprite->color.c.r = 0x80;
            }
            NODE_HEADER(effect)->flags = (u16) (NODE_HEADER(effect)->flags | 0x8000);
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
