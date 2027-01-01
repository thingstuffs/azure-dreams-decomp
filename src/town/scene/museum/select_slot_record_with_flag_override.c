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
#include "shared/town_building_ids.h"

/* If the selected dependency's target flag is set, choose the reply by F_sbs36_pad19. Otherwise clear
 * F_sbs36_pad19. A pending library overrides the reply in either case. */
u8 *select_slot_record_with_flag_override(SceneObjectSet *set, s32 unused, s32 selection) {
    u8 *result;

    result = update_entry_flags_and_get_response(hal_house_slot_override_response_entries,
                                                 hal_house_entry_required_flags, set, selection);
    if (query_referenced_flag_for_table_entry(hal_house_slot_override_response_entries, set, selection) != 0) {
        if (get_script_flag_mask(F_sbs36_pad19) != 0) {
            result = hal_house_slot_pad19_override_response;
        } else {
            result = hal_house_slot_override_response;
        }
    } else {
        clear_script_flag_bit(F_sbs36_pad19);
    }
    if (has_pending_building(TOWN_BUILDING_LIBRARY) != 0) {
        result = hal_house_record_7_override_response;
    }
    return result;
}
