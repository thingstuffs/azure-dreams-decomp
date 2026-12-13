#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"

extern s32 D_8010C994;

typedef struct S_7FFEA9D4_3 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFEA9D4_3;

/* Spawns randomized particles while the emitter is young and marks it inactive when its timer expires. */
void spawn_young_emitter_particles(TimedParticleEmitter *emitter, s32 init_param_1, s32 init_param_2) {
    s32 z_offset;
    s32 spawn_count;
    s32 rand_value;
    s32 pos_z;
    s32 pos_x;
    s32 pos_y;
    u16 age_or_flags;
    u16 ticks_left;
    u16 active_count;
    u16 *header;
    ObjectPosition *position;
    S_7FFEA9D4_3 *emitter_data;
    EmitterParticleNode *particle;

    age_or_flags = emitter->age + 1;
    emitter->age = age_or_flags;
    if ((s16) age_or_flags < 0x28) {
        spawn_count = 0;
        do {
            particle = func_7003CF18(0x212);
            spawn_count += 1;
            if (particle != NULL) {
                func_7010CD00(particle, emitter, init_param_1, init_param_2);
                position = particle->header.position;
                particle->unk_3E = 8;
                particle->unk_40 = 8;
                particle->header.update_callback = &D_8010C994;
                rand_value = func_700750E0();
                pos_x = (u16)position->x.w.i;
                pos_x -= 0x1F;
                pos_x += rand_value & 0x3F;
                position->x.w.i = pos_x;
                rand_value = func_700750E0();
                pos_y = (u16)position->y.w.i;
                pos_y -= 0x1F;
                pos_y += rand_value & 0x3F;
                position->y.w.i = pos_y;
                emitter_data = emitter->source;
                particle->origin_z = position->z.w.i;
                rand_value = func_700750E0();
                z_offset = emitter_height_offsets[emitter_data->unk_13];
                pos_z = (u16)position->z.w.i;
                z_offset += 0x20;
                z_offset -= rand_value & 0xF;
                pos_z -= z_offset;
                position->z.w.i = pos_z;
                particle->header.sprite->color.word = 0;
            }
        } while (spawn_count < 2);
    }
    ticks_left = emitter->lifetime - 1;
    emitter->lifetime = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        header = (u16 *)emitter - 1;
        z_offset = (s32)emitted_effect_counter;
        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        *header |= 0x8000;
        active_count = *(u16 *)z_offset - 1;
        particle_object_flags |= 0x8000;
        *(u16 *)z_offset = active_count;
    }
}
