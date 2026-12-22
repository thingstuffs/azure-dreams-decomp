#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"




/* Selects a text string, delegating selector 52 to the shared lookup. */
char *select_scene_text_by_selector(struct TownObjectSet *entry, s32 entry_index, s32 selector_id)
{
    s32 saved_selector;
    u32 case_index;

    case_index = selector_id - 12;
    saved_selector = selector_id;
    switch (case_index) {
    case 7:
        return bar_pad06_message;
    case 6:
        return bar_selector_18_message;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(selector_id);
    case 0:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
