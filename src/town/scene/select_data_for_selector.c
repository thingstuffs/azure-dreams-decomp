#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"


/* Returns the data pointer selected by the given selector. */
void *select_data_for_selector(struct TownObjectSet *unused_set, s32 entry_index, s32 selector)
{
    switch (selector) {
    case 6:
    case 12:
        return event_string_fallback;
    case 19:
        return scene_choice_text;
    case 18:
        return bar_choice_eighteen_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(selector);
    default:
        return scene_string_fallback;
    }
}
