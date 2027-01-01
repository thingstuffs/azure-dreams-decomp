#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"

/* Try four scattered, rising particles per tick for the first 19 ticks, then wait for the emitter's lifetime to
 * expire. */
void emit_scattered_particles_then_wait_to_expire(TimedParticleEmitter *self, ObjectPosition *position,
                                                  SpriteFrameState *sprite) {
    s32 particle_index;
    ObjectNodeHeader *header;
    EmitterParticleNode *particle;
    ObjectPosition *motion;

    header = self->anchor;
    position->x.w.i = header->position->x.w.i + self->offset_x;
    position->y.w.i = header->position->y.w.i + self->offset_y;
    position->z.w.i = header->position->z.w.i + self->offset_z;
    if (++self->age < 20) {
        for (particle_index = 0; particle_index < 4; particle_index++) {
            particle = func_7003CF18(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {
                func_7010D810(particle, self, position, sprite);
                particle->body.remaining_ticks = 32;
                particle->body.initial_ticks = 32;
                particle->header.update_callback = update_jittering_fading_particle;
                motion = particle->header.position;
                motion->x.w.i += (effects_rand() & 0x3F) - 31;
                motion->y.w.i += (effects_rand() & 0x3F) - 31;
                motion->z.w.i -= effects_rand() & 0x1F;
                motion->velocity_z.v = -((effects_rand() & 0xFFFF) + 0x10000) * 2;
            }
        }
    }
    if (--self->lifetime <= 0) {
        u16 *flag_word = &NODE_HEADER(self)->flags;

        *flag_word |= NODE_REMOVE;
        particle_object_flags |= OBJECT_REMOVE_PENDING;
        active_particle_emitter_count[0]--;
    }
}
