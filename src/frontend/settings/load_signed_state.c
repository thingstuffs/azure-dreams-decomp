#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "frontend/settings.h"

/* Read the signed effect state. */
static __inline__ s16 load_signed_state(ColorEffect *effect)
{
    s16 value;

    value = effect->state;
    return value;
}

/* Cycles a timed color fade and marks the effect for removal when its owner is flagged. */
void update_settings_color_cycle(ColorEffect *effect)
{
    s16 state;
    s32 initial_state;
    s16 timer;
    u16 old_timer;
    SettingsScreenBody *owner;

    old_timer = effect->timer;
    owner = effect->owner;
    state = load_signed_state(effect);
    initial_state = effect->state;
    timer = old_timer - 1;
    effect->timer = timer;

    switch (state) {
    case LABEL_HOLD_NEUTRAL:
        if (timer <= 0) {
            effect->color = COLOR_BRIGHT_GRAY;
            effect->flags |= 1;
            effect->state++;
        }
        break;
    case LABEL_DIM:
        effect->color -= 0x101010;
        if (effect->color == 0) {
            effect->timer = 60;
            effect->state++;
        }
        break;
    case LABEL_HOLD_BLACK:
        if (timer <= 0) {
            effect->state = initial_state + 1;
        }
        break;
    case LABEL_BRIGHTEN:
        effect->color += 0x101010;
        if (effect->color == COLOR_BRIGHT_GRAY) {
            effect->color = COLOR_NEUTRAL;
            effect->timer = 90;
            effect->state = LABEL_HOLD_NEUTRAL;
            effect->flags &= 0xFFFE;
        }
        break;
    }

    if (((s16)owner->flags & SETTINGS_CLOSE_CHILDREN) != 0) {
        NODE_MARK_REMOVE(effect);
    }
}
