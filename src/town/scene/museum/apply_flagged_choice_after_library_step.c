#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene/flags.h"
#include "town.h"
#include "town/scene.h"
#include "shared/town_building_ids.h"

/* If a lot has a finished library, calls set_current_entry_script_flag first; then returns
 * apply_choice_flag_if_entry_flagged's result for the choice. */
s32 apply_flagged_choice_after_library_step(SceneObjectSet *set, s32 entry_index) {
    if (is_building_in_slot_first_byte(TOWN_BUILDING_LIBRARY) != 0) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
