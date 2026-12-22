#include "town/scene.h"
/* Apply global delta record b. */
#include "town/scene/apply_global_delta_record_b_g01233.h"

/* Pass the global data at town_scene_delta_words_a to apply_signed_stat_deltas. */
void apply_global_delta_record_b(void) {
    apply_signed_stat_deltas(&town_scene_delta_words_a);
}

/* Pass scene_delta_b_input to func_80019D60. */
void apply_global_delta_record_c(void) {
    func_80019D60(&scene_delta_b_input);
}

/* Passes town_scene_delta_words_a to apply_half_step_position_deltas. */
void apply_global_delta_record_d(void) {
    apply_half_step_position_deltas(&town_scene_delta_words_a);
}

/* Passes town_scene_delta_words_a to apply_position_offset_pair. */
void apply_global_delta_record_e(void) {
    apply_position_offset_pair(&town_scene_delta_words_a);
}
