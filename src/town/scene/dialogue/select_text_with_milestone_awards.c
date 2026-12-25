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
 * bar_theater_unnoticed_message and bar_theater_dream_message using F_sbs32_pad32, with scene_string_fallback for other IDs.
 */
char *select_text_with_milestone_awards(struct TownObjectSet *unused_set, s32 entry_index, s32 text_id)
{
    switch (text_id) {
    case 19:
        return scene_choice_text;
    case 18:
        return bar_choice_eighteen_message;
    case 12:
        if (get_script_flag_mask(F_sbs32_pad32) != 0) {
            return bar_theater_unnoticed_message;
        }
        return bar_theater_dream_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(text_id);
    default:
        return scene_string_fallback;
    }
}
