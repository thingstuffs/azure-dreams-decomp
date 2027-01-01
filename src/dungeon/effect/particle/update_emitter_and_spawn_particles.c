#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Update the emitter position, spawn particles, and mark it for removal when its lifetime expires. */
void update_emitter_and_spawn_particles(TimedParticleEmitter *emitter, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 spawn_count;
    ObjectNodeHeader *parent;
    ObjectPosition *particle_pos;
    EmitterParticleNode *particle;

    parent = emitter->anchor;
    position->x.w.i = parent->position->x.w.i + emitter->offset_x;
    position->y.w.i = parent->position->y.w.i + emitter->offset_y;
    position->z.w.i = parent->position->z.w.i + emitter->offset_z;
    if (++emitter->age < 20) {
        for (spawn_count = 0; spawn_count < 4; spawn_count++) {
            particle = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {
                func_7010AE28(particle, emitter, position, sprite);
                particle->body.remaining_ticks = 40;
                particle->body.initial_ticks = 40;
                particle->body.angle = (effects_rand() & 0x1F) << 7;
                particle->body.radius = 50;
                particle_pos = particle->header.position;
                particle->body.origin_x = position->x.w.i;
                particle->body.origin_y = position->y.w.i;
                particle->header.update_callback = advance_centered_fading_effect;
                particle_pos->x.w.i =
                    particle->body.origin_x + (particle->body.radius * effects_rcos(particle->body.angle) >> 12);
                particle_pos->y.w.i =
                    particle->body.origin_y + (particle->body.radius * effects_rsin(particle->body.angle) >> 12);
                particle_pos->z.w.i = position->z.w.i - (effects_rand() & 0x3F);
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
