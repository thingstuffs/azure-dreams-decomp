#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"

void D_8010C994(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Spawns randomized particles while the emitter is young and marks it inactive when its timer expires. */
void spawn_young_emitter_particles(TimedParticleEmitter *emitter, ObjectPosition *origin, s32 init_param_2) {
    s32 spawn_count;
    u16 *flag_word;
    ObjectPosition *position;
    EmitterHeightSource *emitter_data;
    EmitterParticleNode *particle;

    emitter->age++;
    if ((s16) emitter->age < 0x28) {
        spawn_count = 0;
        while (spawn_count < 2) {
            particle = func_7003CF18(0x212);
            spawn_count += 1;
            if (particle != NULL) {
                func_7010CD00(particle, emitter, origin, init_param_2);
                position = particle->header.position;
                particle->body.remaining_ticks = 8;
                particle->body.initial_ticks = 8;
                particle->header.update_callback = D_8010C994;
                position->x.w.i += (func_700750E0() & 0x3F) - 0x1F;
                position->y.w.i += (func_700750E0() & 0x3F) - 0x1F;
                emitter_data = emitter->source;
                particle->body.origin_z = position->z.w.i;
                position->z.w.i -= emitter_height_offsets[emitter_data->height_index] + 0x20 - (func_700750E0() & 0xF);
                particle->header.sprite->color.word = 0;
            }
        }
    }
    emitter->lifetime--;
    if ((s16)emitter->lifetime <= 0) {
        flag_word = &NODE_HEADER(emitter)->flags;
        *flag_word |= 0x8000;
        particle_object_flags |= 0x8000;
        emitted_effect_counter[0]--;
    }
}
