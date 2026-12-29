#include "shared/town_person_ids.h"
#include "town/scene/entry_flag_queries.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town.h"
#include "town/scene/event/bar_messages.h"

#include "town/data.h"
#include "shared/town_building_ids.h"

/* Selects a person's reply in the bar. Vivian's depend on the casino and the theater and can set F_casino_build;
 * three hunters award a milestone. */
char *select_bar_text_by_person_and_flag_casino(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        return scene_choice_text;
    case TOWN_PERSON_OKAMI:
        return bar_status_flags_selector_18_message;
    case TOWN_PERSON_VIVIAN:
        if (is_building_in_slot_first_byte(TOWN_BUILDING_CASINO) != 0) {
            set_script_flag_bit(F_sbs32_pad16);
        }
        if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) != 0) {
            set_script_flag_bit(F_sbs32_pad17);
        }
        if (get_script_flag_mask(F_sbs32_pad16) == 0) {
            if (get_script_flag_mask(F_sbs32_pad17) == 0) {
                s32 flag_94a_set;

                if (get_script_flag_mask(F_sbs32_pad30) == 0) {
                    set_script_flag_bit(F_sbs32_pad30);
                    return bar_pair_pending_message;
                }
                flag_94a_set = get_script_flag_mask(F_sbs32_pad32);
                if (flag_94a_set == 0) {
                    set_script_flag_bit(F_sbs32_pad32);
                    set_script_flag_bit(F_casino_build);
                    return bar_casino_build_response_text;
                }
                set_script_flag_bit(F_sbs32_pad30);
                return bar_pair_pending_message;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) != 0) {
            if (get_script_flag_mask(F_sbs32_pad17) == 0) {
                set_script_flag_bit(F_sbs32_pad32);
                set_script_flag_bit(F_casino_build);
                return bar_casino_build_response_text;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) == 0) {
            if (get_script_flag_mask(F_sbs32_pad17) != 0) {
                set_script_flag_bit(F_sbs32_pad30);
                return bar_pair_pending_message;
            }
        }
        if (get_script_flag_mask(F_sbs32_pad16) != 0) {
            if (get_script_flag_mask(F_sbs32_pad17) != 0) {
                set_script_flag_bit(F_sbs32_pad32);
                set_script_flag_bit(F_casino_build);
                return bar_casino_build_response_text;
            }
        }
        return event_string_fallback;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    default:
        return scene_string_fallback;
    }
}
