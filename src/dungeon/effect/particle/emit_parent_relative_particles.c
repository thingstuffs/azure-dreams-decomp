#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/shade.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Emit particles at the parent-relative position and retire the emitter when its lifetime expires. */
void emit_parent_relative_particles(TimedParticleEmitter *emitter, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 spawn_index;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_state;
    EmitterParticleNode *particle;

    parent = emitter->anchor;
    position->x.w.i = parent->position->x.w.i + emitter->offset_x;
    position->y.w.i = parent->position->y.w.i + emitter->offset_y;
    position->z.w.i = parent->position->z.w.i + emitter->offset_z;
    if (++emitter->age < 20) {
        for (spawn_index = 0; spawn_index < 4; spawn_index++) {
            particle = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {
                func_7010B864(particle, emitter, position, sprite);
                particle->body.remaining_ticks = 10;
                particle->body.initial_ticks = 10;
                particle->header.update_callback = update_damped_fading_particle;
                particle_state = particle->header.position;
                particle_state->velocity_x.v = ((effects_rand() & 0x7FFF) - 0x4000) << 7;
                particle_state->velocity_y.v = ((effects_rand() & 0x7FFF) - 0x4000) << 7;
                particle_state->velocity_z.v = ((effects_rand() & 0x7FFF) - 0x4000) << 7;
                particle_state->z.w.i -= emitter_height_offsets[emitter->source->creature.species] >> 1;
            }
        }
    }
    if (--emitter->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(emitter)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
