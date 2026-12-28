#include "shared/town_person_ids.h"
#include "shared/item_ids.h"
#include "slus/data.h"
#include "town/scene/event/bar_messages.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "shared/record_ptrs.h"
#include "town/scene/resource.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town/scene/hooks.h"
#include "town/scene.h"



/* Selects a person's reply in the bar. Okami, when no reply of the cape event is left, gives the Blue Cape if
 * F_sbs32_pad23 is set and the player has none. */
char *select_scene_event_text(struct SceneObjectSet *set, s32 index, s32 person_id)
{

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
    {
        char *text;
        /* BYTES: without the loop that runs once, set and person_id are copied to other registers at the entry. */
        do {
            text = get_bar_message_if_sbs32_pad06(set, index);
        } while (0);
        scene_event_results[0] = text;
        if (text != 0) {
            return text;
        }
        return bar_address_input_fallback_message;
    }
    case TOWN_PERSON_OKAMI:
    {
        char *text = select_response_and_set_sbs32_flags();
        scene_event_results[0] = text;
        if (text != 0) {
            return text;
        }
        set_script_flag_bit(F_sbs32_pad25);
        if (get_script_flag_mask(F_sbs32_pad23) != 0 && has_carried_item(ITEM_KIND_TOWN_ITEM, ITEM_BLUE_CAPE) == 0) {
            town_scene_root->services->set_item_w0(ITEM_BLUE_CAPE, ITEM_KIND_TOWN_ITEM, 0, 0);
        }
        return bar_pair_fallback_message;
    }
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
