#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"

/* Emit scattered particles during the first 19 ticks and mark the entity expired when its timer ends. */
void emit_early_scattered_particles(TimedParticleEmitter *self, ObjectPosition *origin, s32 spawn_param) {
    s32 spawn_count;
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
        spawn_count = 0;
        do {
            particle = func_7003CF18(0x212);
            spawn_count++;
            if (particle != 0) {
                func_7010B30C(particle, self, origin, spawn_param);
                particle->unk_3E = 10;
                particle->unk_40 = 10;
                particle->header.update_callback = D_8010B008;
                motion = particle->header.position;
                {
                    s32 random_x = func_700750E0();
                    s32 base_x = (u16)motion->x.w.i - 31;
                    motion->x.w.i = base_x + (random_x & 0x3F);
                }
                {
                    s32 random_y = func_700750E0();
                    s32 base_y = (u16)motion->y.w.i - 31;
                    motion->y.w.i = base_y + (random_y & 0x3F);
                }
                motion->velocity_z.v = -((func_700750E0() & 0xFFFF) + 0x80000) * 2;
            }
        } while (spawn_count < 4);
    }
    tick_count = self->lifetime - 1;
    self->lifetime = tick_count;
    if ((tick_count << 16) <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 remaining_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        *((u16 *)self - 1) |= 0x8000;
        remaining_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = remaining_count;
    }
}
