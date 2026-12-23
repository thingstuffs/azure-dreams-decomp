#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"


/* Emit particles at the parent-relative position and retire the emitter when its lifetime expires. */
void emit_parent_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 spawn_index;
    u16 age;
    u16 lifetime;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_state;
    EmitterParticleNode *particle;

    parent = emitter->anchor;
    position->x.w.i = parent->position->x.w.i
        + emitter->offset_x;
    position->y.w.i = parent->position->y.w.i
        + emitter->offset_y;
    position->z.w.i = parent->position->z.w.i
        + emitter->offset_z;
    emitter->age++;
    if (emitter->age < 0x14) {
        spawn_index = 0;
        while (spawn_index < 4) {
            particle = func_7003CF18(0x212);
            spawn_index += 1;
            if (particle != NULL) {
                func_7010B864(particle, emitter, position, sprite);
                particle->body.remaining_ticks = 0xA;
                particle->body.initial_ticks = 0xA;
                particle->header.update_callback = D_8010B4EC;
                particle_state = particle->header.position;
                particle_state->velocity_x.v = ((func_700750E0() & 0x7FFF) - 0x4000) << 7;
                particle_state->velocity_y.v = ((func_700750E0() & 0x7FFF) - 0x4000) << 7;
                particle_state->velocity_z.v = ((func_700750E0() & 0x7FFF) - 0x4000) << 7;
                particle_state->z.w.i = (particle_state->z.w.i
                    - (emitter_height_offsets[emitter->source->height_index] >> 1));
            }
        }
    }
    emitter->lifetime--;
    if (emitter->lifetime <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 next_active_count;

        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= 0x8000;
        next_active_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = next_active_count;
    }
}
