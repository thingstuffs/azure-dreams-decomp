#include "common.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/emission_data.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/globals.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 D_8010BF40;

typedef struct S_7FFE99BC_3 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFE99BC_3;   /* emitter source in spawn_odd_tick_emitter_effects */

/* Spawn effects on early odd ticks and retire the emitter when its timer expires. */
void spawn_odd_tick_emitter_effects(TimedParticleEmitter *emitter, s32 spawn_param_1, s32 spawn_param_2) {
    s16 tick;
    u16 ticks_left;
    ObjectPosition *effect_state;
    EmitterParticleNode *effect;
    SpriteFrameState *effect_config;

    tick = emitter->age + 1;
    emitter->age = (u16)tick;
    if ((tick < 0x17) && (tick & 1)) {
        effect = func_7003CF18(0x212);
        if (effect != NULL) {
            func_7010C274(effect, emitter, spawn_param_1, spawn_param_2);
            effect->unk_3E = 0x1E;
            effect->unk_40 = 0x1E;
            effect->header.update_callback = &D_8010BF40;
            effect_state = effect->header.position;
            effect_state->z.w.i =
                (u16)(effect_state->z.w.i -
                (emitter_height_offsets[(u8)((S_7FFE99BC_3 *)(emitter->source))->unk_13] >> 1));
            effect_config = effect->header.sprite;
            effect->command = odd_tick_emitter_sprite_command;
            effect_config->source = &effect->command;
            effect_config->scale_y = 0x3E8;
            effect_config->scale_x = 0x3E8;
            effect_config->depth_bias = 0x64;
        }
    }
    ticks_left = emitter->lifetime - 1;
    emitter->lifetime = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 next_count;

        /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
        (*(u16 *)((u8 *)emitter + -2)) |= 0x8000;
        next_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = next_count;
    }
}
