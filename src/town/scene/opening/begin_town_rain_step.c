#include "script_symbols.h"
#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Birth event step: installs the birth rain script and data, calls town_rain_in, clears F_gy_mon_sw and sets the next
 * step. */
void begin_town_rain_step(void) {
    TownServiceTable *services;

    town_scene_root->position->default_script = &birth_rain_step_default_script;
    services = town_scene_root->services;
    birth_step_data_slot = &birth_rain_step_data;
    services->town_rain_in(0x3B0, 0x100);
    clear_script_flag_bit(F_gy_mon_sw);
    town_scene_root->event_data[town_scene_root->entry_index].next_step = install_birth_step_and_default_script;
}
