#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/item_callbacks_api.h"

typedef struct EffectState EffectState;

struct EffectState {
    s16 type;
    u16 count;
    s8 pad_04[0x0c];
    u16 phase;
    s16 max;
    s16 current;
    s16 angle;
    s16 mode;
    ObjectPosition *work; /* the emitter source position (create_timed_paired_particle_emitter -> tick_paired_particle_emitter) */
};

/* Updates effect brightness, paired color values, and motion through three stages. */
void animate_orbiting_effect_particle(EffectState *state, ObjectPosition *work, SpriteFrameState *color) {
    s16 stage;

    stage = state->type;
    switch (stage) {
    case 0:
    {
        u8 old_brightness;
        s32 brightness;
        s32 old_pair_value;
        u16 pair_value;

        old_brightness = color->color.c.b;
        brightness = old_brightness + (((state->mode != 0 ? 0xf0 : 0x40) - old_brightness) / ((s16 *)state)[1]);
        old_pair_value = color->scale_y;
        color->color.c.b = brightness;
        color->color.c.g = brightness;
        color->color.c.r = brightness;
        pair_value = old_pair_value + (((state->mode != 0 ? 0x100 : 0x400) - old_pair_value) / ((s16 *)state)[1]);
        color->scale_y = pair_value;
        color->scale_x = pair_value;
        work->velocity_z.v -= 0x200;
    }
        if (((state->count = state->count - 1) << 16) <= 0) {
            state->count = 8;
            state->type++;
        }
        break;

    case 1:
    {
        u8 brightness;

        work->velocity_z.v += 0x1800;
        if (state->mode != 0) {
            if (rand() & 3) {
                brightness = 0x10;
            } else {
                brightness = 0xf0;
            }
            color->color.c.b = brightness;
            color->color.c.g = brightness;
            color->color.c.r = brightness;
        }
    }
        if (((state->count = state->count - 1) << 16) <= 0) {
            state->count = 0x20;
            state->type++;
        }
        break;

    case 2:
    {
        u8 brightness;
        s16 ticks_left;

        work->velocity_z.v += 0x2000;
        if (state->mode != 0) {
            if ((rand() & 3) == 0) {
                ticks_left = state->count;
                brightness = ((ticks_left << 4) - ticks_left) >> 1;
            } else {
                brightness = 0x10;
            }
            color->color.c.b = brightness;
            color->color.c.g = brightness;
            color->color.c.r = brightness;
        }
    }
        if (((state->count = state->count - 1) << 16) <= 0) {
            NODE_HEADER(state)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
        break;
    }

    if (state->current < state->max) {
        s16 amplitude;

        amplitude = state->current + 2;
        state->current = amplitude;
        if (state->max < amplitude) {
            state->current = state->max;
        }
    }

    {
        u16 next_phase;
        u16 next_angle;

        next_phase = state->phase + 1;
        state->phase = next_phase;
        next_angle = state->angle + (rsin((next_phase << 16) >> 8) >> 6);
        state->angle = next_angle;
        work->x.w.i = state->work->x.w.i + ((rcos((s16)next_angle) * state->current) >> 12);
    }

    {
        s32 height_product;

        height_product = rsin((s16)state->angle) * state->current;
        work->y.w.i = state->work->y.w.i + (height_product >> 12);
        work->z.v += work->velocity_z.v;
    }
}
