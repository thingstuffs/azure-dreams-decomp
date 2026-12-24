#include "town/data.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/dialogue.h"
#include "town/player/state.h"


/*
 * Returns selector-specific dialogue for IDs 12, 18, and 19, processes F_sbs32_pad08 for ID 19,
 * and delegates IDs 52 through 54 to milestone awards. Uses scene_string_fallback for other IDs.
 */
char *select_message_text_marking_pad08(s32 unused_0, s32 unused_1, s32 selector)
{

    switch (selector) {
    case 19:
        set_script_flag_bit(F_sbs32_pad08);
        return bar_pad08_message;
    case 18:
        return bar_pad08_selector_18_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(selector);
    case 12:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
