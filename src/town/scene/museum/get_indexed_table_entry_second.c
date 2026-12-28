#include "script_symbols.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/player/state.h"
#include "town.h"
#include "town/scene/component_values_data.h"
#include "town/scene/hal_house_entries.h"
#include "town/player.h"


/* Selects middle_spawn_offsets and sets F_sbs36_pad08 if building 7 is pending on a lot, and F_sbs36_pad07 if
 * it stands on one. */
void install_table_and_test_entries(void) {
    scene_active_component_values = middle_spawn_offsets;
    if (has_pending_building(7) != 0) {
        set_script_flag_bit(F_sbs36_pad08);
    }
    if (is_building_in_slot_first_byte(7) != 0) {
        set_script_flag_bit(F_sbs36_pad07);
    }
}
