#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

void D_8010C994(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawns randomized particles while the emitter is young and marks it inactive when its timer expires. */
void spawn_young_emitter_particles(TimedParticleEmitter *emitter, ObjectPosition *origin, SpriteFrameState *sprite) {
    s32 spawn_index;
    ObjectPosition *position;
    ActorRecord *source_actor;
    EmitterParticleNode *particle;

    if (++emitter->age < 40) {
        for (spawn_index = 0; spawn_index < 2; spawn_index++) {
            particle = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {
                func_7010CD00(particle, emitter, origin, sprite);
                position = particle->header.position;
                particle->body.remaining_ticks = 8;
                particle->body.initial_ticks = 8;
                particle->header.update_callback = D_8010C994;
                position->x.w.i += (func_700750E0() & 0x3F) - 0x1F;
                position->y.w.i += (func_700750E0() & 0x3F) - 0x1F;
                source_actor = emitter->source;
                particle->body.origin_z = position->z.w.i;
                position->z.w.i -=
                    emitter_height_offsets[source_actor->creature.species] + 0x20 - (func_700750E0() & 0xF);
                particle->header.sprite->color.word = 0;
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
