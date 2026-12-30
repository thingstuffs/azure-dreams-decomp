#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"

#include "engine/effect.h"
#include "slus/data.h"
#include "engine/effect/cd_cue_effect_triggers.h"

enum {
    CUE_FADE_WAIT = 0,
    CUE_FADE_BRIGHTEN = 1,
    CUE_FADE_HOLD = 2,
    CUE_FADE_DIM = 3
};

/* Trigger the next fade of a node that still runs update_fade_in_out_effect. */
void trigger_fade_in_out_effect(ObjectNodeHeader *object) {
    if (object->update_callback == update_fade_in_out_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->trigger = CUE_SIGNAL_SET;
    }
}

/* Fade one table picture in and out per trigger; after the seventh, count itself finished on its owner and mark
 * itself for removal. */
void update_fade_in_out_effect(CdCueEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *visual)
{
    s16 next_tick = body->timer + 1;
    s32 phase = body->state;
    u16 saved_phase = body->state;
    u8 brightness;
    s16 entry_index;
    body->timer = next_tick;
    switch (phase) {
    case CUE_FADE_WAIT:
        if (body->trigger != CUE_SIGNAL_CLEAR) {
            body->trigger = CUE_SIGNAL_CLEAR;
            body->timer = 0; body->state++;
        }
        break;

    case CUE_FADE_BRIGHTEN:
        brightness = visual->color.c.b + 4;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        if (body->timer < 0x20) {
            break;
        }
        body->timer = 0; body->state++;
        break;

    case CUE_FADE_HOLD:
        if (next_tick >= 0x3F) {
            body->state = saved_phase + 1;
            body->timer = 0;
        }
        break;

    case CUE_FADE_DIM:
        brightness = visual->color.c.b - 4;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        if (body->timer < 0x20) {
            break;
        }
        entry_index = ++body->visual_index;
        if (entry_index != CUE_FADE_VISUAL_COUNT) {
            entry_index %= CUE_FADE_VISUAL_COUNT;
            body->visual_index = entry_index;
            visual->source = fade_effect_visual_table[entry_index];
            body->state = 0;
            body->timer = 0;
            return;
        }
        body->owner->fade_in_out_node = 0;
        body->owner->finished++;
        {
            u16 *flags = &NODE_HEADER(body)->flags;
            *flags |= NODE_REMOVE;
        }
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        break;

    default:
        visual->color.c.b = 0;
        visual->color.c.g = 0;
        visual->color.c.r = 0;
        body->owner->fade_in_out_node = 0;
        body->owner->finished++;
        {
            u16 *flags = &NODE_HEADER(body)->flags;
            *flags |= NODE_REMOVE;
        }
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
