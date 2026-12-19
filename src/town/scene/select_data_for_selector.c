#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"

extern char D_800227FB[];
#include "town/data.h"


/* Returns the data pointer selected by the given selector. */
void *select_data_for_selector(struct TownObjectSet *entry, s32 entry_index, s32 selector)
{
    switch (selector - 6) {
    case 0:
    case 6:
        return event_string_fallback;
    case 13:
        return scene_choice_text;
    case 12:
        return D_800227FB;
    case 46:
    case 47:
    case 48:
        return award_next_unearned_milestone(selector);
    default:
        return scene_string_fallback;
    }
}
