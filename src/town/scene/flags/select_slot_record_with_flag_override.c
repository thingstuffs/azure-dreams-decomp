#include "town/scene/entry_flag_queries.h"
#include "town/scene/hal_house_entries.h"
#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/dialogue/close_dialogue_data.h"



/* Look up the slot's record, substituting fixed records when it is claimed or the 7-flag is set. */
void *select_slot_record_with_flag_override(TownObjectSet *slot, s32 unused, s32 context)
{
    void *result;

    result = apply_entry_position(&hal_house_slot_override_response_entries, hal_house_entry_required_flags, slot, context);
    if (query_referenced_flag_for_table_entry(&hal_house_slot_override_response_entries, slot, context) != 0) {
        if (get_script_flag_mask(F_sbs36_pad19) != 0) {
            result = hal_house_slot_pad19_override_response;
        } else {
            result = hal_house_slot_override_response;
        }
    } else {
        clear_script_flag_bit(F_sbs36_pad19);
    }
    if (record_value_table_contains(7) != 0) {
        result = hal_house_record_7_override_response;
    }
    return result;
}
