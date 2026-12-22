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
void *select_response_if_entry_flag_set(TownObjectSet *context, s32 unused, s32 mode)
{
    void *result;

    result = apply_entry_position(&hal_house_entry_flag_response_entries, hal_house_entry_required_flags, context, mode);
    if (query_referenced_flag_for_table_entry(&hal_house_entry_flag_response_entries, context, mode) != 0) {
        if (get_script_flag_mask(context->entry_flag) != 0) {
            result = hal_house_entry_flag_set_response;
        }
    }
    return result;
}
