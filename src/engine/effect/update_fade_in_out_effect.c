#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"

#include "engine/effect.h"
#include "slus/data.h"
#include "slus/jtbl_80052144.h"

/* Trigger the next fade of a node that still runs update_fade_in_out_effect. */
void trigger_fade_in_out_effect(ObjectNodeHeader *object) {
    if (object->update_callback == update_fade_in_out_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->trigger = 1;
    }
}

/* Fade through seven table entries, then advance the owner and mark completion. */
void update_fade_in_out_effect(CdCueEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *visual)
{
    s16 next_tick = body->timer + 1;
    s32 phase = body->state;
    u16 saved_phase = body->state;
    u8 brightness;
    s16 entry_index;
    body->timer = next_tick;
    switch (phase) {
    case 0:
        if (body->trigger != 0) {
            body->trigger = 0;
            body->timer = 0; body->state++;
        }
        break;

    case 1:
        brightness = visual->color.c.b + 4;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        if (body->timer < 0x20) {
            break;
        }
        body->timer = 0; body->state++;
        break;

    case 2:
        if (next_tick >= 0x3F) {
            body->state = saved_phase + 1;
            body->timer = 0;
        }
        break;

    case 3:
        brightness = visual->color.c.b - 4;
        visual->color.c.r = visual->color.c.g = visual->color.c.b = brightness;
        if (body->timer < 0x20) {
            break;
        }
        entry_index = ++body->visual_index;
        if (entry_index != 7) {
            entry_index = entry_index % 7;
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
        D_800814A0_abs |= OBJECT_REMOVE_PENDING;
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
        D_800814A0_abs |= OBJECT_REMOVE_PENDING;
        break;
    }
}
