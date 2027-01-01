#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Update the emitter position, spawn scattered particles, and retire it when its lifetime expires. */
void spawn_scattered_emitter_particles(TimedParticleEmitter *emitter, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    ObjectNodeHeader *parent;
    ObjectPosition *particle_coords;
    EmitterParticleNode *particle;
    SpriteFrameState *particle_render;

    parent = emitter->anchor;
    position->x.w.i = parent->position->x.w.i + emitter->offset_x;
    position->y.w.i = parent->position->y.w.i + emitter->offset_y;
    position->z.w.i = parent->position->z.w.i + emitter->offset_z;
    if (++emitter->age < 20) {
        particle = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (particle != NULL) {
            func_7010BD54(particle, emitter, position, sprite);
            particle_coords = particle->header.position;
            particle->body.remaining_ticks = 20;
            particle->body.initial_ticks = 20;
            particle->header.update_callback = update_stretching_fading_particle;
            particle_coords->x.v += (((effects_rand() & 0x7FFF) - 0x4000) << 7);
            particle_coords->y.v += (((effects_rand() & 0x7FFF) - 0x4000) << 7);
            particle_render = particle->header.sprite;
            particle->body.command = scattered_emitter_sprite_command;
            particle_render->source = &particle->body.command;
            particle_render->scale_x = ONE / 4;
        }
    }
    if (--emitter->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
