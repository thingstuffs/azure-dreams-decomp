#include "common.h"
#include "shared/object_flags.h"
#include "frontend/settings.h"
#include "shared/object_node.h"

#define LABEL_SELECTOR_COUNT 2
#define LABEL_CHOICE_DIM 0x303030

/* Brighten a choice label while its choice matches the owner's option bit, else dim it; remove it when owner flag
 * 0x8000 is set. */
void update_settings_effect_color(ColorEffect *effect) {
    u16 flag_masks[LABEL_SELECTOR_COUNT];
    SettingsScreenBody *owner;
    s32 brighten;
    u32 choice_index;
    u32 owner_flags;
    u16 selected_flags;

    owner = effect->owner;
    flag_masks[0] = SETTINGS_ALLOW_PARTY_ATTACK;
    flag_masks[1] = SETTINGS_SECONDARY_CHOICE;
    brighten = 0;
    selected_flags = owner->flags;
    selected_flags &= flag_masks[effect->flag_mask_index];

    if (selected_flags != 0) {
        choice_index = effect->choice_index;
        switch (choice_index) {
        case LABEL_WHEN_CLEAR:
            brighten = 0;
            break;
        default:
            brighten = 1;
            break;
        }
    } else if (effect->choice_index == LABEL_WHEN_CLEAR) {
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
            effect->color = LABEL_CHOICE_DIM;
        }
    }

    owner_flags = (s16)owner->flags;
    if ((owner_flags & SETTINGS_CLOSE_CHILDREN) != 0) {
        NODE_MARK_REMOVE(effect);
    }
}
