#include "dungeon/actor/effect.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"

/* OffsetSpritePulseBody.phase controls the delayed spinning pulse. */
enum OffsetPulsePhase {
    OFFSET_PULSE_WAIT = 0, /* Count down the initial delay before changing either sprite */
    OFFSET_PULSE_BRIGHTEN = 1, /* Increase brightness on alternate frames and pulse the source */
    OFFSET_PULSE_FADE_OUT = 2, /* Alternate black with decreasing brightness until the sprite is removed */
};

/* Advance the effect fades, animate its scale and phase, and pulse the linked output brightness. */
void advance_effect_fade_scale_and_pulse(OffsetSpritePulseBody *effect, ObjectPosition *unused_position,
                                        SpriteFrameState *sprite) {
    u16 tick;
    u16 brightness;
    u16 duration;
    s16 scale;
    SpriteFrameState *linked_output;
    GameWork *game_work = &g_game_work;

    if (effect->phase == OFFSET_PULSE_WAIT) {
        effect->ticks_left--;
        if (effect->ticks_left <= 0) {
            duration = 0x38;
            effect->ticks_left = duration;
            effect->phase++;
        }
    } else if (effect->phase == OFFSET_PULSE_BRIGHTEN) {
        if (game_work->frame_counter & 1) {
            brightness = effect->brightness >> 1;
        } else {
            if (effect->brightness < 0xc0) {
                effect->brightness += 8;
            }
            brightness = (u8)effect->brightness;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        effect->ticks_left--;
        if (effect->ticks_left <= 0) {
            duration = 0x1c;
            effect->ticks_left = duration;
            effect->phase++;
        }
    } else {
        if (game_work->frame_counter & 1) {
            sprite->color.word = 0;
        } else {
            if (effect->brightness > 0) {
                effect->brightness -= 8;
            }
            brightness = (u8)effect->brightness;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        }
        effect->ticks_left--;
        if (effect->ticks_left <= 0) {
            NODE_MARK_REMOVE(effect);
        }
    }

    tick = ++effect->frame;
    if (effect->phase != OFFSET_PULSE_WAIT) {
        scale = (rsin((tick << 0x10) >> 7) >> 4) + ONE;
        sprite->scale_x = scale;
        sprite->scale_y = scale;
        sprite->angle_z += 0x555;
        linked_output = NODE_HEADER(effect->source_body)->sprite;
        linked_output->color.c.r = ((effect->frame % 4) << 4) + 0x40;
        linked_output->color.c.g = ((effect->frame % 4) << 4) + 0x40;
        linked_output->color.c.b = ((effect->frame % 4) << 4) + 0x40;
    }
}
