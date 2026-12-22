#include "slus/data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"




/* Returns the data pointer for the given selector and lookup ID. */
char *select_scene_text_or_flag_response(struct TownObjectSet *set, s32 entry_index, s32 data_selector)
{
    switch (data_selector - 12) {
    case 0:
        return select_response_selector_status_flags(set, entry_index, data_selector);
    case 7:
        return scene_choice_text;
    case 6:
        return bar_choice_eighteen_message;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(data_selector);
    default:
        return scene_string_fallback;
    }
}
