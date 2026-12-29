#include "shared/town_person_ids.h"
#include "town/data.h"
#include "slus/data.h"
#include "slus/event_string_fallback_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/milestone_rewards.h"
#include "shared/record_ptrs.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "shared/town_root.h"


/* Choose bar dialogue by speaker and pad14. With pad14 clear, Okami sets pad13, pad14 and pad35 and clears pad34.
 * With pad14 and pad35 set, Vivian clears pad35, sets pad34 and chooses a line by Y. */
u8 *select_bar_text_by_person_and_set_pad14(struct SceneObjectSet *unused_set, s32 unused_1, s32 person_id)
{

    switch (person_id) {
    case TOWN_PERSON_BARTEN:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            return bar_pad14_clear_message;
        }
        return bar_pad14_set_selector_19_message;
    case TOWN_PERSON_OKAMI:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            set_script_flag_bit(F_sbs32_pad13);
            set_script_flag_bit(F_sbs32_pad14);
            set_script_flag_bit(F_sbs32_pad35);
            clear_script_flag_bit(F_sbs32_pad34);
            return bar_pad14_clear_selector_18_message;
        }
        return bar_pad14_set_selector_18_message;
    case TOWN_PERSON_VIVIAN:
        if (get_script_flag_mask(F_sbs32_pad14) == 0) {
            if (get_script_flag_mask(F_sbs32_pad11) != 0) {
                return bar_selector_12_pad11_message;
            }
            if (get_script_flag_mask(F_sbs32_pad12) != 0) {
                return bar_selector_12_pad12_message;
            }
            return event_string_fallback;
        }
        if (get_script_flag_mask(F_sbs32_pad35) != 0) {

            clear_script_flag_bit(F_sbs32_pad35);
            set_script_flag_bit(F_sbs32_pad34);
            town_scene_root->services->anyone_now_pos_get(TOWN_PERSON_PLAYER);
            if (town_scene_root->position->variables[TOWN_VAR_Y] < 0x460) {
                return bar_pad35_low_y_message;
            }
            return bar_pad35_high_y_message;
        }
        return bar_pad14_set_selector_12_message;
    case TOWN_PERSON_HUNTER_52:
    case TOWN_PERSON_HUNTER_53:
    case TOWN_PERSON_HUNTER_54:
        return get_bar_milestone_reward(person_id);
    default:
        return scene_string_fallback;
    }
}
