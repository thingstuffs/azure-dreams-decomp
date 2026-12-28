#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "shared/object_node.h"

/* Ramp the effect color using owner flags and active state, then propagate the owner high bit. */
void update_settings_effect_color(ColorEffect *effect)
{
    u16 flag_masks[2];
    SettingsScreenBody *owner;
    s32 brighten;
    u32 state_bits;
    u16 selected_flags;

    owner = effect->owner;
    flag_masks[0] = 2;
    flag_masks[1] = 1;
    brighten = 0;
    selected_flags = owner->flags;
    selected_flags &= flag_masks[effect->selector];

    if (selected_flags != 0) {
        state_bits = effect->choice_index;
        switch (state_bits) {
        case 0:
            brighten = 0;
            break;
        default:
            brighten = 1;
            break;
        }
    } else if (effect->choice_index == 0) {
        brighten = 1;
    }
    if (brighten != 0) {
        effect->color += 0x101010;
        if (effect->color > COLOR_NEUTRAL) {
            effect->color = COLOR_NEUTRAL;
        }
    } else {
        effect->color -= 0x101010;
        if (effect->color <= 0x30302F) {
            effect->color = 0x303030;
        }
    }

    state_bits = (s16)owner->flags;
    if ((state_bits & 0x8000) != 0) {
        NODE_MARK_REMOVE(effect);
    }
}
