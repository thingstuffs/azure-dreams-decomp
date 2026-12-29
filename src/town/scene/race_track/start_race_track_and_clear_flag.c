#include "town/data.h"
#include "town/scene.h"
#include "town/player.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"


/* Calls start_keima_func, which starts the keima game, selects the race track's object sets and clears script flag
 * 0x591. */
void start_race_track_and_clear_flag(void)
{
    town_scene_root->services->start_keima_func();
    race_track_active_sets = race_track_object_set_data;
    clear_script_flag_bit(0x591);
}
