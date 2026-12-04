#include "dungeon/actor/effect.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"

/* Advance the effect fades, animate its scale and phase, and pulse the linked output brightness. */
void advance_effect_fade_scale_and_pulse(OffsetSpritePulseBody *effect, ObjectPosition *unused,
                                        SpriteFrameState *output) {
    u16 tick;
    u16 brightness;
    u16 state;
    u16 duration;
    s16 scale;
    SpriteFrameState *linked_output;
    GameWork *dungeon = &g_game_work;

    if (effect->phase == 0) {
        tick = effect->ticks_left - 1;
        effect->ticks_left = tick;
        if ((tick << 0x10) <= 0) {
            duration = 0x38;
            effect->ticks_left = duration;
            state = effect->phase;
            effect->phase = state + 1;
        }
    } else if (effect->phase == 1) {
        if (dungeon->frame_counter & 1) {
            brightness = (u16)((s32)((u16)effect->brightness << 0x10) >> 0x11);
        } else {
            if (effect->brightness < 0xc0) {
                effect->brightness = effect->brightness + 8;
            }
            brightness = (u8)effect->brightness;
        }
        output->color.c.b = (u8)brightness;
        output->color.c.g = (u8)brightness;
        output->color.c.r = (u8)brightness;
        tick = effect->ticks_left - 1;
        effect->ticks_left = tick;
        if ((tick << 0x10) <= 0) {
            duration = 0x1c;
            effect->ticks_left = duration;
            state = effect->phase;
            effect->phase = state + 1;
        }
    } else {
        if (dungeon->frame_counter & 1) {
            output->color.word = 0;
        } else {
            if (effect->brightness > 0) {
                effect->brightness = effect->brightness - 8;
            }
            brightness = (u8)effect->brightness;
            output->color.c.b = (u8)brightness;
            output->color.c.g = (u8)brightness;
            output->color.c.r = (u8)brightness;
        }
        tick = effect->ticks_left - 1;
        effect->ticks_left = tick;
        if ((tick << 0x10) <= 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        }
    }

    tick = effect->frame + 1;
    effect->frame = tick;
    if (effect->phase != 0) {
        scale = (rsin((s32)(tick << 0x10) >> 7) >> 4) + 0x1000;
        output->scale_x = scale;
        output->scale_y = scale;
        output->angle_z = output->angle_z + 0x555;
        linked_output = NODE_HEADER(effect->source_body)->sprite;
        linked_output->color.c.r = (u8)(((effect->frame % 4) << 4) + 0x40);
        linked_output->color.c.g = (u8)(((effect->frame % 4) << 4) + 0x40);
        linked_output->color.c.b = (u8)(((effect->frame % 4) << 4) + 0x40);
    }
}
