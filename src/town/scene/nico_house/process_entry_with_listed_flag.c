#include "script_symbols.h"
#include "common.h"
#include "town.h"
#include "town/scene/object.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "shared/town_building_ids.h"

/* Clears F_sbs34_pad15, conditionally sets the object's entry_flag and passes the object to apply_choice_flag_if_entry_flagged. */
s32 apply_flagged_choice_marking_current_or_pending_fountain(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(F_sbs34_pad15);
    if ((has_pending_building(TOWN_BUILDING_FOUNTAIN) != 0) || (is_building_in_slot_first_byte(TOWN_BUILDING_FOUNTAIN) != 0)) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
