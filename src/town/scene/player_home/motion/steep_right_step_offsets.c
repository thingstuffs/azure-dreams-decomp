#include "town/scene.h"
#include "town/scene/position_delta_data.h"
#include "town/scene/player_home/motion/steep_right_step_offsets.h"

/* Four ways to move the position record of the scene by the first step of the home. */
void apply_global_pointer_deltas_a(void) {
    set_position_to_player_plus_deltas(&home_step_deltas[0]);
}

/* The short step, through the second copy of the same routine. */
void apply_global_delta_record_a(void) {
    get_player_xy_plus_deltas_second_copy(&home_short_step_deltas[0]);
}

/* Half the step. */
void apply_global_pointer_deltas_b(void) {
    apply_half_step_position_deltas(&home_step_deltas[0]);
}

/* The step along x, half the step less 0x40 along y. */
void apply_global_pointer_deltas_c(void) {
    apply_position_offset_pair(&home_step_deltas[0]);
}
