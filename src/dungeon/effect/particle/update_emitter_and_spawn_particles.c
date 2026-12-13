#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 D_8010AA44;

/* Update the emitter position, spawn particles, and mark it for removal when its lifetime expires. */
void update_emitter_and_spawn_particles(TimedParticleEmitter *emitter, ObjectPosition *position, s32 init_arg) {
    s32 product;
    s32 coordinate;
    s32 spawn_count;
    u16 age;
    u16 life_left;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_pos;
    EmitterParticleNode *particle;

    parent = emitter->anchor;
    position->x.w.i = (u16) (parent->position->x.w.i
        + emitter->offset_x);
    position->y.w.i = (u16) (parent->position->y.w.i
        + emitter->offset_y);
    position->z.w.i = (u16) (parent->position->z.w.i
        + emitter->offset_z);
    age = emitter->age + 1;
    emitter->age = age;
    if ((s16) age < 0x14) {
        spawn_count = 0;
        do {
            particle = func_7003CF18(0x212);
            spawn_count += 1;
            if (particle != NULL) {
                func_7010AE28(particle, emitter, position, init_arg);
                product = 0x28;
                particle->unk_3E = product;
                particle->unk_40 = product;
                product = (func_700750E0() & 0x1F) << 7;
                particle->angle = product;
                product = 0x32;
                particle->radius = product;
                particle_pos = particle->header.position;
                particle->origin_x = (u16) position->x.w.i;
                particle->origin_y = (u16) position->y.w.i;
                particle->header.update_callback = &D_8010AA44;
                product = particle->radius * func_7006DD28(particle->angle);
                coordinate = particle->origin_x;
                coordinate += product >> 0xC;
                particle_pos->x.w.i = coordinate;
                product = particle->radius * func_7006DC5C(particle->angle);
                coordinate = particle->origin_y;
                coordinate += product >> 0xC;
                particle_pos->y.w.i = coordinate;
                product = func_700750E0() & 0x3F;
                particle_pos->z.w.i = (s16)(position->z.w.i - product);
            }
        } while (spawn_count < 4);
    }
    life_left = emitter->lifetime - 1;
    emitter->lifetime = life_left;
    if ((life_left << 0x10) <= 0) {
        u16 *counter = emitted_effect_counter;
        u16 next_counter;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)emitter + -2)) |= 0x8000;
        next_counter = *counter - 1;
        particle_object_flags |= 0x8000;
        *counter = next_counter;
    }
}
