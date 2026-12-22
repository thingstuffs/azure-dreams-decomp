#include "common.h"
#include "shared/entity.h"
#include "shared/object_flags.h"

#include "engine/effect.h"
/* Fade through seven table entries, then advance the owner and mark completion. */
void update_fade_in_out_effect(CdCueEffectBody *body, ObjectPosition *unused_position, SpriteFrameState *visual)
{
    u8 *flags_page;
    u16 next_tick = body->timer + 1;
    s32 phase = body->state;
    u16 saved_phase = body->state;
    u32 flags;
    u8 brightness;
    s16 entry_index;
    body->timer = next_tick;
    switch (phase) {
    case 0:
        if (body->completion != 0) {
            body->completion = 0;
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
        if (((s16) next_tick) >= 0x3F) {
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
        entry_index = ++body->index;
        if (entry_index != 7) {
            entry_index = entry_index % 7;
            body->index = entry_index;
            visual->source = fade_effect_visual_table[entry_index];
            body->state = 0;
            body->timer = 0;
            return;
        }
        body->owner->child2 = 0;
        body->owner->finished++;
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        flags = ((u32)object_flag_block.flags);
        flags |= OBJECT_REMOVE_PENDING;
        /* BYTES: Naming the shared flags changes the store sequence. */
        flags_page = (u8 *) 0x80080000;
        *((u32 *) (flags_page + 0x14A0)) = flags;
        break;

    default:
        visual->color.c.b = 0;
        visual->color.c.g = 0;
        visual->color.c.r = 0;
        body->owner->child2 = 0;
        body->owner->finished++;
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        flags = ((u32)object_flag_block.flags);
        flags |= OBJECT_REMOVE_PENDING;
        /* BYTES: Naming the shared flags changes the store sequence. */
        flags_page = (u8 *) 0x80080000;
        *((u32 *) (flags_page + 0x14A0)) = flags;
        break;
    }
}
