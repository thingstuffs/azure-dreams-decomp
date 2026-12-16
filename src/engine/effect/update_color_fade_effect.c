#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/effect.h"
#include "slus/data.h"

/* Fade the color in, hold it, then fade it out and mark the effect complete. */
void update_color_fade_effect(CdCueEffectBody *effect, ObjectPosition *unused_1, SpriteFrameState *color, void *unused_3)
{
    u16 timer = effect->timer;
    u16 advance_state;
    int next_timer;
    int state = effect->state;
    u16 state_bits = effect->state;
    u8 intensity;
    u16 next_state;
    u8 intensity_2;

    next_timer = timer + 1;
    effect->timer = next_timer;
    switch (state) {
    case 0:
        if (effect->completion == 0) {
            return;
        }
        effect->completion = 0;
        advance_state = effect->state;
        effect->timer = 0;
        effect->state = advance_state + 1;
        return;
    case 1:
        intensity = color->color.c.b + 2;
        color->color.c.b = intensity;
        color->color.c.g = intensity;
        color->color.c.r = intensity;
        if (effect->timer < 0x40) {
            return;
        }
        advance_state = effect->state;
        effect->timer = 0;
        effect->state = advance_state + 1;
        return;
    case 2:
        if ((s16)next_timer < 0x100) {
            return;
        }
        next_state = state_bits + 1;
        effect->state = next_state;
        effect->timer = 0;
        return;
    case 3:
        intensity_2 = color->color.c.b - 2;
        color->color.c.b = intensity_2;
        color->color.c.g = intensity_2;
        color->color.c.r = intensity_2;
        if (effect->timer < 0x40) {
            return;
        }
        break;
    default:
        color->color.c.b = 0;
        color->color.c.g = 0;
        color->color.c.r = 0;
        break;
    }
    effect->owner->child3 = 0;
    effect->owner->finished += 1;
    {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
    }
    D_800814A0_abs |= 0x8000;
}
