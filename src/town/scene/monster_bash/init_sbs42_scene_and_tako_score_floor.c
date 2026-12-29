#include "town/player/state.h"
#include "town/scene/sbs42_scene_data.h"
#include "script_symbols.h"
#include "shared/town_root.h"
#include "shared/town_state.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "town/data.h"



/* Installs the object sets of scene 42, raises the best tako game score to at least 40 and resets the scene's event
 * counter and flags. */
void init_sbs42_scene_and_tako_score_floor(void)
{
    s32 best_score;
    GameState *town = town_scene_root->town_state;

    best_score = town->tako_best_score;
    sbs42_active_object_sets = sbs42_object_sets;
    if (best_score < 40) {
        town->tako_best_score = 40;
    }
    clear_script_flag_bit(F_sbs42_pad11);
    clear_script_flag_bit(F_sbs42_pad12);
    town_event_counter = 0;
    clear_script_flag_bit(F_sbs42_pad14);
}
