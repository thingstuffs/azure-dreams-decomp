#include "town/scene.h"
#include "town/scene/position_delta_data.h"
/* Apply global pointer deltas a. */
#include "town/scene/apply_global_pointer_deltas_a_g01232.h"

/* Passes the scene position delta pair to apply_signed_stat_deltas. */
void apply_global_pointer_deltas_a(void) {
    apply_signed_stat_deltas(&scene_position_delta_pair);
}

/* Pass scene_delta_a_input to func_80019D60. */
void apply_global_delta_record_a(void) {
    func_80019D60(&scene_delta_a_input);
}

/* Passes the scene position delta pair to apply_half_step_position_deltas. */
void apply_global_pointer_deltas_b(void) {
    apply_half_step_position_deltas(&scene_position_delta_pair);
}

/* Passes the scene position delta pair to apply_position_offset_pair. */
void apply_global_pointer_deltas_c(void) {
    apply_position_offset_pair(&scene_position_delta_pair);
}
