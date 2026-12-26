#include "shared/town_person_ids.h"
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
char *select_text_with_milestone_awards(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return scene_choice_text;
    case TOWN_PERSON_OKAMI:
        return bar_choice_eighteen_message;
    case TOWN_PERSON_VIVIAN:
        if (get_script_flag_mask(F_sbs32_pad32) != 0) {
            return bar_theater_unnoticed_message;
        }
        return bar_theater_dream_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return award_next_unearned_milestone(person_id);
    default:
        return scene_string_fallback;
    }
}
