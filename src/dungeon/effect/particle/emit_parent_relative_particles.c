#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 D_8010B4EC;

typedef struct S_7FFE89B0_6 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFE89B0_6;   /* emitter source in emit_parent_relative_particles */

/* Emit particles at the parent-relative position and retire the emitter when its lifetime expires. */
void emit_parent_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position, s32 spawn_context) {
    s32 spawn_index;
    u16 age;
    u16 lifetime;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_state;
    EmitterParticleNode *particle;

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
                particle->header.update_callback = &D_8010B4EC;
                particle_state = particle->header.position;
                particle_state->velocity_x.v = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->velocity_y.v = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->velocity_z.v = (s32) (((func_700750E0() & 0x7FFF) - 0x4000) << 7);
                particle_state->z.w.i = (u16) (particle_state->z.w.i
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
