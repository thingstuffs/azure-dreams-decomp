#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

extern s32 D_8010BA44;

/* Update the emitter position, spawn scattered particles, and retire it when its lifetime expires. */
void spawn_scattered_emitter_particles(TimedParticleEmitter *emitter, ObjectPosition *position, s32 spawn_context) {
    u16 age;
    u16 life_left;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_coords;
    EmitterParticleNode *particle;
    SpriteFrameState *particle_render;

    parent = emitter->anchor;
    position->x.w.i = (s16)(parent->position->x.w.i
        + emitter->offset_x);
    position->y.w.i = (s16)(parent->position->y.w.i
        + emitter->offset_y);
    position->z.w.i = (s16)(parent->position->z.w.i
        + emitter->offset_z);
    age = emitter->age + 1;
    emitter->age = age;
    if ((s16)age < 0x14) {
        particle = func_7003CF18(0x212);
        if (particle != 0) {
            func_7010BD54(particle, emitter, position, spawn_context);
            particle_coords = particle->header.position;
            particle->unk_3E = 0x14;
            particle->unk_40 = 0x14;
            particle->header.update_callback = &D_8010BA44;
            particle_coords->x.v = (s32)((((func_700750E0() & 0x7FFF) - 0x4000) << 7)
                + particle_coords->x.v);
            particle_coords->y.v = (s32)((((func_700750E0() & 0x7FFF) - 0x4000) << 7)
                + particle_coords->y.v);
            particle_render = particle->header.sprite;
            particle->command = scattered_emitter_sprite_command;
            particle_render->source = &particle->command;
            particle_render->scale_x = 0x400;
        }
    }
    life_left = emitter->lifetime - 1;
    emitter->lifetime = life_left;
    if ((life_left << 0x10) <= 0) {
        u16 *global_count = emitted_effect_counter;
        u16 next_global_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)emitter + -2)) |= 0x8000;
        next_global_count = *global_count - 1;
        particle_object_flags |= 0x8000;
        *global_count = next_global_count;
    }
}
