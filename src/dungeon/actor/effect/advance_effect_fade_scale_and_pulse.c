#include "dungeon/actor/effect.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"

/* Advance the effect fades, animate its scale and phase, and pulse the linked output brightness. */
void advance_effect_fade_scale_and_pulse(OffsetSpritePulseBody *effect, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    u16 tick;
    u16 brightness;
    u16 duration;
    s16 scale;
    SpriteFrameState *linked_output;
    GameWork *dungeon = &g_game_work;

    if (effect->phase == 0) {
        effect->ticks_left--;
        if ((s16)effect->ticks_left <= 0) {
            duration = 0x38;
            effect->ticks_left = duration;
            effect->phase++;
        }
    } else if (effect->phase == 1) {
        if (dungeon->frame_counter & 1) {
            brightness = (u16)((s16)((u16)effect->brightness) >> 1);
        } else {
            if (effect->brightness < 0xc0) {
                effect->brightness += 8;
            }
            brightness = (u8)effect->brightness;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        effect->ticks_left--;
        if ((s16)effect->ticks_left <= 0) {
            duration = 0x1c;
            effect->ticks_left = duration;
            effect->phase++;
        }
    } else {
        if (dungeon->frame_counter & 1) {
            sprite->color.word = 0;
        } else {
            if (effect->brightness > 0) {
                effect->brightness -= 8;
            }
            brightness = (u8)effect->brightness;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        }
        effect->ticks_left--;
        if ((s16)effect->ticks_left <= 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }

    tick = ++effect->frame;
    if (effect->phase != 0) {
        scale = (rsin((s32)(tick << 0x10) >> 7) >> 4) + 0x1000;
        sprite->scale_x = scale;
        sprite->scale_y = scale;
        sprite->angle_z += 0x555;
        linked_output = NODE_HEADER(effect->source_body)->sprite;
        linked_output->color.c.r = ((effect->frame % 4) << 4) + 0x40;
        linked_output->color.c.g = ((effect->frame % 4) << 4) + 0x40;
        linked_output->color.c.b = ((effect->frame % 4) << 4) + 0x40;
    }
}
