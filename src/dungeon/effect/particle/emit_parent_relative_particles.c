#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

typedef s32 M2C_UNK;

#ifndef NULL
#define NULL 0
#endif




typedef struct S_7FFE89B0_3 {
    u8 pad_00[0x8];
    void * unk_08;
    u8 pad_0C[0x4];
    M2C_UNK * unk_10;
    u8 pad_14[0x2A];
    s16 unk_3E;
    s16 unk_40;
} S_7FFE89B0_3;

typedef struct S_7FFE89B0_4 {
    u8 pad_00[0xA];
    u16 unk_0A;
    s32 unk_0C;
    s32 unk_10;
    s32 unk_14;
} S_7FFE89B0_4;



typedef struct S_7FFE89B0_6 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFE89B0_6;   /* emitter source in emit_parent_relative_particles */

extern M2C_UNK D_8010B4EC;

/* Emit particles at the parent-relative position and retire the emitter when its lifetime expires. */
void emit_parent_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position, M2C_UNK spawn_context) {
    s32 spawn_index;
    u16 age;
    u16 lifetime;
    ColorEffectSource *parent;
    S_7FFE89B0_4 *particle_state;
    S_7FFE89B0_3 *particle;

    parent = emitter->anchor;
    position->x.w.i = (s16) ((u16)parent->position->x.w.i
        + emitter->offset_x);
    position->y.w.i = (s16) ((u16)parent->position->y.w.i
        + emitter->offset_y);
    position->z.w.i = (s16) ((u16)parent->position->z.w.i
        + emitter->offset_z);
    age = emitter->age + 1;
    emitter->age = age;
    if ((s16) age < 0x14) {
        spawn_index = 0;
        do {
            particle = func_7003CF18(0x212);
            spawn_index += 1;
            if (particle != NULL) {
                func_7010B864(particle, emitter, position, spawn_context);
                particle->unk_3E = 0xA;
                particle->unk_40 = 0xA;
                particle->unk_10 = &D_8010B4EC;
                particle_state = particle->unk_08;
                particle_state->unk_0C = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->unk_10 = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->unk_14 = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->unk_0A = (u16) (particle_state->unk_0A
                    - (emitter_height_offsets[((S_7FFE89B0_6 *)(emitter->source))->unk_13] >> 1));
            }
        } while (spawn_index < 4);
    }
    lifetime = emitter->lifetime - 1;
    emitter->lifetime = lifetime;
    if ((lifetime << 0x10) <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 next_active_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)emitter + -2)) |= 0x8000;
        next_active_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = next_active_count;
    }
}
