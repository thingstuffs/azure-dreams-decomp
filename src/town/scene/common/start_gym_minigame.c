#include "town/scene/gym_scene_data.h"
#include "script_symbols.h"
#include "town/scene/start_gym_minigame.h"
#include "town/player/state.h"

void start_gym_minigame(void) {
    town_scene_root->services->start_gym_func();
    gym_current_scene_value = &gym_initial_scene_value;
    clear_script_flag_bit(F_sbs08_pad04);
}
