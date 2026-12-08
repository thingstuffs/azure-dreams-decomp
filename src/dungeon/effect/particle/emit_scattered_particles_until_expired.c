#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"

typedef struct Position {
    u16 unk0;
    u16 x;
    u16 unk4;
    u16 y;
    u16 unk8;
    u16 z;
    u8 pad_C[8];
    s32 velocity;
} Position;

typedef struct Header {
    u8 pad_0[8];
    Position *position;
} Header;

typedef struct Entity {
    u8 pad_0[0x16];
    u16 counter;
    u8 pad_18[6];
    u16 timer;
    u8 pad_20[4];
    Header *header;
    u8 pad_28[0x14];
    u16 x;
    u16 y;
    u16 z;
} Entity;

typedef struct Particle {
    u8 pad_0[8];
    Position *position;
    u8 pad_C[4];
    void (*callback)(void);
    u8 pad_14[0x2A];
    s16 size_x;
    s16 size_y;
} Particle;


/* Emit scattered particles and mark the entity for removal when its timer expires. */
void emit_scattered_particles_until_expired(Entity *self, Position *origin, s32 spawn_arg) {
    s32 particle_index;
    u16 tick_count;
    Header *header;
    union {
        Particle *particle;
        Position *position;
    } spawned;

    header = self->header;
    origin->x = header->position->x + self->x;
    origin->y = header->position->y + self->y;
    origin->z = header->position->z + self->z;
    tick_count = self->counter + 1;
    self->counter = tick_count;
    if ((s16)tick_count < 20) {
        particle_index = 0;
        do {
            spawned.particle = func_7003CF18(0x212);
            particle_index++;
            if (spawned.particle != 0) {
                func_7010D810(spawned.particle, self, origin, spawn_arg);
                spawned.particle->size_x = 32;
                spawned.particle->size_y = 32;
                spawned.particle->callback = func_8010D440;
                spawned.position = spawned.particle->position;
                {
                    s32 random_x = func_700750E0();
                    s32 base_x = spawned.position->x - 31;
                    spawned.position->x = base_x + (random_x & 0x3F);
                }
                {
                    s32 random_y = func_700750E0();
                    s32 base_y = spawned.position->y - 31;
                    spawned.position->y = base_y + (random_y & 0x3F);
                }
                spawned.position->z -= func_700750E0() & 0x1F;
                spawned.position->velocity = -((func_700750E0() & 0xFFFF) + 0x10000) * 2;
            }
        } while (particle_index < 4);
    }
    tick_count = self->timer - 1;
    self->timer = tick_count;
    if ((tick_count << 16) <= 0) {
        u16 *global_count = emitted_effect_counter;
        u16 remaining_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        *((u16 *)self - 1) |= 0x8000;
        remaining_count = *global_count - 1;
        particle_object_flags |= 0x8000;
        *global_count = remaining_count;
    }
}
