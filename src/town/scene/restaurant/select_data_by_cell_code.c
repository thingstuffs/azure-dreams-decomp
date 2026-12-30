#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"

/*
 * Returns the restaurant reply to the person for dispatch code 0 or 2, else 0; code 0 also sets Ft_paty_new for
 * Patty.
 */
u8 *select_data_by_cell_code(s32 input_a, s32 input_b, s32 person_id) {
    s32 cell_code = scene_cell_dispatch_code;

    if (cell_code == 0) {
        return select_mode_response_marking_patty_new(input_a, input_b, person_id);
    }
    if (cell_code == 2) {
        return select_mode_response_by_kind(input_a, input_b, person_id);
    }
    return NULL;
}
