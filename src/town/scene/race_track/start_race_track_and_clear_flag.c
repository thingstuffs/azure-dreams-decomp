#include "script_symbols.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/player.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"
#include "town/player/state.h"

/* Call the race track service, then install the object sets and clear F_sbs10_pad25. */
void start_race_track_and_clear_flag(void) {
    town_scene_root->services->start_keima_func();
    race_track_active_sets = race_track_object_set_data;
    clear_script_flag_bit(F_sbs10_pad25);
}
