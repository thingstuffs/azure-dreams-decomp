#include "dungeon/effect/particle.h"
#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 D_8010CEE0;

typedef struct S_7FFEB1CC_3 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFEB1CC_3;   /* emitter source in spawn_alternating_tick_effects */

/* Spawn effects on alternating early ticks and expire the source when its lifetime ends. */
void spawn_alternating_tick_effects(TimedParticleEmitter *effect, s32 init_param_1, s32 init_param_2) {
    s16 age;
    u16 remaining_life;
    EmitterParticleNode *spawned_effect;
    SpriteFrameState *part;
    ObjectPosition *position;

    age = effect->age + 1;
    effect->age = age;
    if ((age < 0x17) && (age & 1)) {
        spawned_effect = func_7003CF18(0x212);
        if (spawned_effect != NULL) {
            func_7010D230(spawned_effect, effect, init_param_1, init_param_2);
            spawned_effect->unk_3E = 0x1E;
            spawned_effect->unk_40 = 0x1E;
            spawned_effect->header.update_callback = &D_8010CEE0;

            position = spawned_effect->header.position;
            position->z.w.i =
                position->z.w.i -
                (emitter_height_offsets[(u8)((S_7FFEB1CC_3 *)(effect->source))->unk_13] >> 1);

            part = spawned_effect->header.sprite;
            spawned_effect->command = alternating_tick_effect_sprite_command;
            part->source = &spawned_effect->command;
            part->tpage_abr = 0x40;
            part->scale_y = 0x32C8;
            part->scale_x = 0x32C8;
            part->depth_bias = 0x64;
            part->color.word = 0;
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
