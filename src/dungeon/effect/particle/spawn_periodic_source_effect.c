#include "common.h"
#include "dungeon/effect/emission_data.h"
#include "m2c_compat.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/head_bank_imports.h"
#include "dungeon/data.h"
#include "sdk/memory.h"

#ifndef NULL
#define NULL 0
#endif

extern s32 D_8010C460;

typedef struct S_7FFEA1CC_4 {
    u8 pad_00[0x13];
    u8 unk_13;
} S_7FFEA1CC_4;   /* emitter source in spawn_periodic_source_effect */

/* Periodically spawns an effect and retires the source when its countdown expires. */
void spawn_periodic_source_effect(TimedParticleEmitter *source, ObjectPosition *origin, s32 spawn_arg2) {
    s16 elapsed_ticks;
    u16 remaining_ticks;
    ObjectPosition *effect_position;
    EmitterParticleNode *effect;
    SpriteFrameState *render_state;

    elapsed_ticks = source->age + 1;
    source->age = (u16) elapsed_ticks;
    if ((elapsed_ticks < 0x17) && (elapsed_ticks & 1)) {
        effect = func_7003CF18(0x212);
        if (effect != NULL) {
            func_7010C7A8(effect, source, origin, spawn_arg2);
            effect->body.remaining_ticks = 0x1E;
            effect->body.initial_ticks = 0x1E;
            effect->header.update_callback = &D_8010C460;
            effect_position = effect->header.position;
            effect_position->z.w.i = (u16) (effect_position->z.w.i
                - (emitter_height_offsets[((S_7FFEA1CC_4 *)(source->source))->unk_13] >> 1));
            render_state = effect->header.sprite;
            memcpy(&effect->body.command, &periodic_source_effect_sprite_command, 0xC);
            render_state->source = &effect->body.command;
            render_state->scale_y = 0x32C8;
            render_state->scale_x = 0x32C8;
            render_state->depth_bias = 0x64;
            render_state->color.word = 0;
        }
    }
    remaining_ticks = source->lifetime - 1;
    source->lifetime = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        u16 *active_count = emitted_effect_counter;
        u16 next_count;

        u16 *flag_word = &NODE_HEADER(source)->flags;

        *flag_word |= 0x8000;
        next_count = *active_count - 1;
        particle_object_flags |= 0x8000;
        *active_count = next_count;
    }
}
