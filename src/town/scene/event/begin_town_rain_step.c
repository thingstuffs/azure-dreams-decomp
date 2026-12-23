#include "script_symbols.h"
#include "modules/town_ovl_3fe0d0_p00.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Installs scene state and a cell handler, invokes town callback 0x3B0/0x100, and updates F_gy_mon_sw. */
void begin_town_rain_step(void) {
    TownServiceTable *services;

    town_scene_root->position->default_script = &birth_rain_step_default_script;
    services = town_scene_root->services;
    birth_step_data_slot._0 = &birth_rain_step_data;
    services->callback_2EC(0x3B0, 0x100);
    clear_script_flag_bit(F_gy_mon_sw);
    town_scene_root->event_data[town_scene_root->entry_index].next_step = set_active_position_state_record;
}
