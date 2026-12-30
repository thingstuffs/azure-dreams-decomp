#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "engine/effect.h"
#include "slus/data.h"
#include "engine/effect/cd_cue_effect_triggers.h"

/* Signal the color fade to start if the node still runs update_color_fade_effect. */
void trigger_color_fade_effect(ObjectNodeHeader *object)
{
    if (object->update_callback == update_color_fade_effect) {
        CdCueEffectBody *effect = NODE_BODY(object);

        effect->trigger = CUE_SIGNAL_SET;
    }
}

/* Fade the color in, hold it, then fade it out and mark the effect complete. */
void update_color_fade_effect(CdCueEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    u16 timer = effect->timer;
    int next_timer;
    int state = effect->state;
    u16 state_bits = effect->state;
    u8 intensity;
    next_timer = timer + 1;
    effect->timer = next_timer;
    switch (state) {
    case 0:
        if (effect->trigger == CUE_SIGNAL_CLEAR) {
            return;
        }
        effect->trigger = CUE_SIGNAL_CLEAR;
        effect->timer = 0; effect->state++;
        return;
    case 1:
        intensity = sprite->color.c.b + 2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
        if (effect->timer < 0x40) {
            return;
        }
        effect->timer = 0; effect->state++;
        return;
    case 2:
        if ((s16)next_timer < 0x100) {
            return;
        }
        effect->state = state_bits + 1;
        effect->timer = 0;
        return;
    case 3:
        intensity = sprite->color.c.b - 2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
        if (effect->timer < 0x40) {
            return;
        }
        break;
    default:
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
        break;
    }
    effect->owner->child3 = 0;
    effect->owner->finished += 1;
    {
        u16 *flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
    }
    object_removal_flags |= OBJECT_REMOVE_PENDING;
}
