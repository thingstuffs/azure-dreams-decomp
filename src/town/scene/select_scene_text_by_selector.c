#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"




/* Selects a text string, delegating selector 52 to the shared lookup. */
char *select_scene_text_by_selector(struct TownObjectSet *unused_set, s32 entry_index, s32 selector_id)
{
    switch (selector_id) {
    case 19:
        return bar_pad06_message;
    case 18:
        return bar_selector_18_message;
    case 52:
    case 53:
    case 54:
        return award_next_unearned_milestone(selector_id);
    case 12:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
