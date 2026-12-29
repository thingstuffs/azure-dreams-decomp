#include "town/scene.h"
#include "town/scene/position_delta_data.h"
#include "town/scene/apply_global_delta_record_j_g01235.h"

/* Four ways to move the position record of the scene by the fourth step of the home. */
void apply_global_delta_record_j(void) {
    get_player_xy_plus_deltas(&home_step_deltas[3]);
}

/* The short step, through the second copy of the same routine. */
void apply_global_delta_record_k(void) {
    apply_signed_stat_deltas_80019D60(&home_short_step_deltas[3]);
}

/* Half the step. */
void apply_global_delta_record_l(void) {
    apply_half_step_position_deltas(&home_step_deltas[3]);
}

/* The step along x, half the step less 0x40 along y. */
void apply_global_delta_record_m(void) {
    apply_position_offset_pair(&home_step_deltas[3]);
}
