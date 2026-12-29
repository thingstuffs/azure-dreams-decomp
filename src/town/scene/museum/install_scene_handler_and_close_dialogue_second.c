#include "town/player/state.h"
#include "town/scene/hal_house_entries.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/motion.h"
#include "town/scene/flags.h"
#include "town/scene/dialogue.h"
#include "town/scene.h"
#include "town/scene/dialogue/close_dialogue_data.h"



/* Selects a result for the context, applying an override when both checks pass. */
void *select_response_if_entry_flag_set(SceneObjectSet *set, s32 unused, s32 person_id)
{
    void *result;

    result = update_entry_flags_and_get_response(hal_house_entry_flag_response_entries, hal_house_entry_required_flags, set, person_id);
    if (query_referenced_flag_for_table_entry(hal_house_entry_flag_response_entries, set, person_id) != 0) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            result = hal_house_entry_flag_set_response;
        }
    }
    return result;
}
