#include "shared/town_person_ids.h"
#include "slus/data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"

/* Returns the bar text for the person; Vivian's call also sets F_sbs32_pad30, and hunters get
 * get_bar_milestone_reward. */
char *select_message_text_setting_pad30(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return scene_choice_text;
    case TOWN_PERSON_OKAMI:
        return bar_okami_message;
    case TOWN_PERSON_VIVIAN:
        if (get_script_flag_mask(F_sbs32_pad30) == 0) {
            set_script_flag_bit(F_sbs32_pad30);
        }
        return bar_pair_pending_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    default:
        return scene_string_fallback;
    }
}
