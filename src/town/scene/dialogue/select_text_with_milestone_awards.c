#include "slus/data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/player/state.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"
#include "town/scene/dialogue.h"

/*
 * Selects dialogue for IDs 18/19 and milestone awards for IDs 52 through 54; ID 12 chooses between
 * D_8001D6B5 and D_8001D7A5 using F_sbs32_pad32, with scene_string_fallback for other IDs.
 */
char *select_text_with_milestone_awards(struct TownObjectSet *unused_set, s32 entry_index, s32 text_id)
{
    switch (text_id - 12) {
    case 7:
        return scene_choice_text;
    case 6:
        return bar_choice_eighteen_message;
    case 0:
        if (get_script_flag_mask(F_sbs32_pad32) != 0) {
            return D_8001D6B5;
        }
        return D_8001D7A5;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(text_id);
    default:
        return scene_string_fallback;
    }
}
