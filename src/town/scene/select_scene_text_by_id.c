#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"


/* Selects a data pointer by ID, using default data for unhandled IDs. */
void *select_scene_text_by_id(struct TownObjectSet *unused_set, s32 entry_index, s32 data_id)
{
    switch (data_id - 12) {
    case 7:
        return scene_choice_text;
    case 6:
        return bar_choice_eighteen_message;
    case 0:
        return event_string_fallback;
    case 40:
    case 41:
    case 42:
        return award_next_unearned_milestone(data_id);
    default:
        return scene_string_fallback;
    }
}
