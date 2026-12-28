#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"


/* Returns the bar's response for a speaker; the three hunters get get_bar_milestone_reward. */
void *select_bar_text_by_person_with_ghosh_fallback(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_GHOSH:
    case TOWN_PERSON_VIVIAN:
        return event_string_fallback;
    case TOWN_PERSON_BARTEN:
        return scene_choice_text;
    case TOWN_PERSON_OKAMI:
        return bar_okami_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    default:
        return scene_string_fallback;
    }
}
