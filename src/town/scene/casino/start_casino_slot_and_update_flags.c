#include "script_symbols.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/player/state.h"
#include "town.h"

#include "town/data.h"
#include "town/scene.h"

/* Select the casino slot objects and start the slot display. If sbs32 pad24 is set, make sbs43 pad12 reflect the
 * theater. Set pad11 only for pad24 with either no theater or pad13 clear, and clear it otherwise. */
#include "modules/town_ovl_5ff1d0.h"
#include "shared/town_building_ids.h"

void start_casino_slot_and_update_flags(void) {
    casino_slot_active_sets = casino_slot_object_sets;
    town_scene_root->services->scr_func_sn_casino_slot(0);

    if (get_script_flag_mask(F_sbs32_pad24) != 0) {
        if (is_building_in_slot_first_byte(TOWN_BUILDING_THEATER) != 0) {
            set_script_flag_bit(F_sbs43_pad12);
            if (get_script_flag_mask(F_sbs43_pad13) == 0) {
                set_script_flag_bit(F_sbs43_pad11);
                return;
            }
        } else {
            clear_script_flag_bit(F_sbs43_pad12);
            set_script_flag_bit(F_sbs43_pad11);
            return;
        }
    }
    clear_script_flag_bit(F_sbs43_pad11);
}
