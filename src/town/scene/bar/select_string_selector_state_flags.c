#include "shared/town_person_ids.h"
#include "town/data.h"
#include "town/scene/entry_flag_queries.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/flags.h"
#include "town/player/state.h"


/*
 * Selects ID-12 dialogue from F_sbs32_pad11/F_sbs32_pad12 after processing F_sbs32_pad25; handles
 * IDs 18/19 directly and 52 through 54 as milestone awards, with a default fallback.
 */
char *select_string_selector_state_flags(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return bar_state_flags_selector_19_message;
    case TOWN_PERSON_OKAMI:
        return bar_state_flags_selector_18_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return award_next_unearned_milestone(person_id);
    case TOWN_PERSON_VIVIAN:
        set_script_flag_bit(F_sbs32_pad25);
        if (get_script_flag_mask(F_sbs32_pad11) != 0) {
            return bar_selector_12_pad11_message;
        }
        if (get_script_flag_mask(F_sbs32_pad12) != 0) {
            return bar_selector_12_pad12_message;
        }
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
