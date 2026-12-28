#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/dialogue/close_dialogue_data.h"


/* Returns the text for the person: Okami's also sets F_sbs32_pad09, and hunters 52 to 54 get
 * get_bar_milestone_reward's result. */
char *select_message_text_marking_pad09(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return dialogue_close_default_script;
    case TOWN_PERSON_OKAMI:
        set_script_flag_bit(F_sbs32_pad09);
        return bar_pad09_message;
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
