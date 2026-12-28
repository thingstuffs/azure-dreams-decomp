#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"




/* Returns the dialogue for a speaker: Vivian's follows status flags and the hunters get their milestone response. */
char *select_scene_text_or_flag_response(struct SceneObjectSet *set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_VIVIAN:
        return select_bar_text_by_person_and_flag_casino(set, entry_index, person_id);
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
