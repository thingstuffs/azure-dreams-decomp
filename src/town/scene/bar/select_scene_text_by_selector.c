#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"




/* Selects a text string, delegating selector 52 to the shared lookup. */
char *select_bar_text_by_person_with_pad06(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return bar_pad06_message;
    case TOWN_PERSON_OKAMI:
        return bar_selector_18_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    case TOWN_PERSON_VIVIAN:
        return event_string_fallback;
    default:
        return scene_string_fallback;
    }
}
