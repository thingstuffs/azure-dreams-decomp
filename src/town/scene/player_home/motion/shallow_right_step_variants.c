#include "town/scene.h"
#include "town/scene/position_delta_data.h"
#include "town/scene/player_home/motion/shallow_right_step_offsets.h"

/* Four ways to move the position record of the scene by the third step of the home. */
void apply_global_delta_record_f(void) {
    set_position_to_player_plus_deltas(&home_step_deltas[2]);
}

/* The short step, through the second copy of the same routine. */
void apply_global_delta_record_g(void) {
    get_player_xy_plus_deltas_second_copy(&home_short_step_deltas[2]);
}

/* Half the step. */
void apply_global_delta_record_h(void) {
    apply_half_step_position_deltas(&home_step_deltas[2]);
}

/* The step along x, half the step less 0x40 along y. */
void apply_global_delta_record_i(void) {
    apply_position_offset_pair(&home_step_deltas[2]);
}
