#include "town/data.h"
#include "town/scene.h"
/* Apply global delta record f. */
#include "town/scene/apply_global_delta_record_f_g01234.h"

/* Passes the shared data at home_scene_delta_pair to apply_signed_stat_deltas. */
void apply_global_delta_record_f(void) {
    apply_signed_stat_deltas(&home_scene_delta_pair);
}

/* Pass D_80017BA8 to func_80019D60. */
void apply_global_delta_record_g(void) {
    func_80019D60(&scene_delta_g_input);
}

/* Passes home_scene_delta_pair to apply_half_step_position_deltas by address. */
void apply_global_delta_record_h(void) {
    apply_half_step_position_deltas(&home_scene_delta_pair);
}

/* Passes home_scene_delta_pair to apply_position_offset_pair. */
void apply_global_delta_record_i(void) {
    apply_position_offset_pair(&home_scene_delta_pair);
}
