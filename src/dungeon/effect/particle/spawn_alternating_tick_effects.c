#include "dungeon/effect/particle.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

typedef s32 M2C_UNK;

#ifndef NULL
#define NULL 0
#endif

typedef struct {
    s32 words[3];
} __attribute__((packed)) Packed12;

extern M2C_UNK D_8010CEE0;
extern Packed12 alternating_tick_effect_sprite_command;


typedef struct S_7FFEB1CC_1 {
    u8 pad_00[0xA];
    u16 unk_0A;
} S_7FFEB1CC_1;   /* primitive in spawn_alternating_tick_effects */

typedef struct S_7FFEB1CC_2 {
    u8 pad_00[0x6];
    s16 unk_06;
    void * unk_08;
    s32 unk_0C;
    s16 unk_10;
    u8 pad_12[0xA];
    s16 unk_1C;
    s16 unk_1E;
} S_7FFEB1CC_2;   /* part in spawn_alternating_tick_effects */

typedef struct S_7FFEB1CC_3 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFEB1CC_3;   /* emitter source in spawn_alternating_tick_effects */

/* Spawn effects on alternating early ticks and expire the source when its lifetime ends. */
void spawn_alternating_tick_effects(TimedParticleEmitter *effect, s32 init_param_1, s32 init_param_2) {
    s16 age;
    u16 remaining_life;
    void *spawned_effect;
    S_7FFEB1CC_2 *part;
    S_7FFEB1CC_1 *primitive;

    age = effect->age + 1;
    effect->age = age;
    if ((age < 0x17) && (age & 1)) {
        spawned_effect = func_7003CF18(0x212);
        if (spawned_effect != NULL) {
            func_7010D230(spawned_effect, effect, init_param_1, init_param_2);
            (*(s16 *)((u8 *)spawned_effect + 0x3E)) = 0x1E;
            (*(s16 *)((u8 *)spawned_effect + 0x40)) = 0x1E;
            (*(s32 * *)((u8 *)spawned_effect + 0x10)) = &D_8010CEE0;

            primitive = (*(void * *)((u8 *)spawned_effect + 8));
            primitive->unk_0A =
                primitive->unk_0A -
                (emitter_height_offsets[(u8)((S_7FFEB1CC_3 *)(effect->source))->unk_13] >> 1);

            part = (*(void * *)((u8 *)spawned_effect + 0xC));
            (*(Packed12 *)((u8 *)spawned_effect + 0x62)) = alternating_tick_effect_sprite_command;
            part->unk_08 = (u8 *)spawned_effect + 0x62;
            part->unk_10 = 0x40;
            part->unk_1E = 0x32C8;
            part->unk_1C = 0x32C8;
            part->unk_06 = 0x64;
            part->unk_0C = 0;
        }
    }

    remaining_life = effect->lifetime - 1;
    effect->lifetime = remaining_life;
    if ((remaining_life << 0x10) <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 remaining_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)effect + -2)) |= 0x8000;
        remaining_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = remaining_count;
    }
}
