#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"

/* Emit scattered particles and mark the entity for removal when its timer expires. */
void emit_scattered_particles_until_expired(TimedParticleEmitter *self, ObjectPosition *origin, s32 spawn_arg) {
    s32 particle_index;
    u16 tick_count;
    ObjectNodeHeader *header;
    EmitterParticleNode *particle;
    ObjectPosition *motion;

    header = self->anchor;
    origin->x.w.i = header->position->x.w.i + self->offset_x;
    origin->y.w.i = header->position->y.w.i + self->offset_y;
    origin->z.w.i = header->position->z.w.i + self->offset_z;
    tick_count = self->age + 1;
    self->age = tick_count;
    if ((s16)tick_count < 20) {
        particle_index = 0;
        do {
            particle = func_7003CF18(0x212);
            particle_index++;
            if (particle != 0) {
                s32 random_x;
                s32 base_x;
                s32 random_y;
                s32 base_y;

                func_7010D810(particle, self, origin, spawn_arg);
                particle->body.remaining_ticks = 32;
                particle->body.initial_ticks = 32;
                particle->header.update_callback = func_8010D440;
                motion = particle->header.position;
                random_x = func_700750E0();
                base_x = (u16)motion->x.w.i - 31;
                motion->x.w.i = base_x + (random_x & 0x3F);
                random_y = func_700750E0();
                base_y = (u16)motion->y.w.i - 31;
                motion->y.w.i = base_y + (random_y & 0x3F);
                motion->z.w.i -= func_700750E0() & 0x1F;
                motion->velocity_z.v = -((func_700750E0() & 0xFFFF) + 0x10000) * 2;
            }
        } while (particle_index < 4);
    }
    tick_count = self->lifetime - 1;
    self->lifetime = tick_count;
    if ((tick_count << 16) <= 0) {
        u16 *global_count = emitted_effect_counter;
        u16 remaining_count;

        u16 *flag_word = &NODE_HEADER(self)->flags;

        *flag_word |= 0x8000;
        remaining_count = *global_count - 1;
        particle_object_flags |= 0x8000;
        *global_count = remaining_count;
    }
}
