#include "shared/town_person_ids.h"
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
char *select_message_text_marking_pad08(s32 unused_0, s32 unused_1, s32 person_id)
{

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        set_script_flag_bit(F_sbs32_pad08);
        return bar_pad08_message;
    case TOWN_PERSON_OKAMI:
        return bar_pad08_selector_18_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return award_next_unearned_milestone(person_id);
    case TOWN_PERSON_VIVIAN:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
