#include "slus/data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"

/* Selects text by ID, setting event 0x948 for selector 12. */
char *select_message_text_setting_pad30(struct TownObjectSet *unused_set, s32 entry_index, s32 selector_id)
{
    switch (selector_id) {
    case 19:
        return scene_choice_text;
    case 18:
        return bar_choice_eighteen_message;
    case 12:
        if (get_script_flag_mask(F_sbs32_pad30) == 0) {
            set_script_flag_bit(F_sbs32_pad30);
        }
        return bar_pair_pending_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(selector_id);
    default:
        return scene_string_fallback;
    }
}
