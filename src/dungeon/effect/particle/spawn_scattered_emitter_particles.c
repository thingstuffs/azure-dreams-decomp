#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

void D_8010BA44(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Update the emitter position, spawn scattered particles, and retire it when its lifetime expires. */
void spawn_scattered_emitter_particles(TimedParticleEmitter *emitter, ObjectPosition *position, s32 spawn_context) {
    u16 age;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_coords;
    EmitterParticleNode *particle;
    SpriteFrameState *particle_render;

    parent = emitter->anchor;
    position->x.w.i = (parent->position->x.w.i
        + emitter->offset_x);
    position->y.w.i = (parent->position->y.w.i
        + emitter->offset_y);
    position->z.w.i = (parent->position->z.w.i
        + emitter->offset_z);
    emitter->age++;
    if ((s16)emitter->age < 0x14) {
        particle = func_7003CF18(0x212);
        if (particle != 0) {
            func_7010BD54(particle, emitter, position, spawn_context);
            particle_coords = particle->header.position;
            particle->body.remaining_ticks = 0x14;
            particle->body.initial_ticks = 0x14;
            particle->header.update_callback = D_8010BA44;
            particle_coords->x.v = (s32)((((func_700750E0() & 0x7FFF) - 0x4000) << 7)
                + particle_coords->x.v);
            particle_coords->y.v = (s32)((((func_700750E0() & 0x7FFF) - 0x4000) << 7)
                + particle_coords->y.v);
            particle_render = particle->header.sprite;
            particle->body.command = scattered_emitter_sprite_command;
            particle_render->source = &particle->body.command;
            particle_render->scale_x = 0x400;
        }
    }
    emitter->lifetime--;
    if ((s16)emitter->lifetime <= 0) {
        u16 *global_count = emitted_effect_counter;
        u16 next_global_count;

        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= 0x8000;
        next_global_count = *global_count - 1;
        particle_object_flags |= 0x8000;
        *global_count = next_global_count;
    }
}
