#include "script_symbols.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town.h"
#include "town/scene/hal_house_entries.h"
#include "town/player.h"
#include "shared/town_building_ids.h"

/* Install the museum object sets. Set F_sbs36_pad08 for a pending library and F_sbs36_pad07 for a finished one. */
void install_museum_sets_and_mark_library_flags(void) {
    museum_active_sets = museum_object_sets;
    if (has_pending_building(TOWN_BUILDING_LIBRARY) != 0) {
        set_script_flag_bit(F_sbs36_pad08);
    }
    if (is_building_in_slot_first_byte(TOWN_BUILDING_LIBRARY) != 0) {
        set_script_flag_bit(F_sbs36_pad07);
    }
}
