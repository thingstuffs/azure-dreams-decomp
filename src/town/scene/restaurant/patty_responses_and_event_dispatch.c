#include "shared/town_person_ids.h"
#include "town/scene/flags.h"
#include "town/scene/restaurant/dispatch_by_scene_cell_code.h"
#include "town/scene.h"

/* Returns Patty's restaurant response for the current mode (another one when the scene anchor is high), and 0 for
 * anyone else. */
u8 *select_mode_response_and_mark_entry(s32 unused_context, s32 unused_arg, s32 person_id) {
    u8 *result = NULL;

    if (person_id == TOWN_PERSON_PATTY) {
        result =
            select_fallback_when_below_threshold(restaurant_marked_mode_response_pointers[scene_dispatch_mode_index]);
    }
    set_current_entry_script_flag();
    return result;
}

/* Runs the handler for scene_cell_dispatch_code 0, 1 or 3; returns 0 for any other code. */
u8 *dispatch_by_scene_cell_code(s32 handler_input_a, s32 handler_input_b, s32 person_id, s32 handler_input_d) {
    if (scene_cell_dispatch_code == 0) {
        return select_mode_response_or_none(handler_input_a, handler_input_b, person_id, handler_input_d);
    }
    if (scene_cell_dispatch_code == 1) {
        return clear_cherrl_first_flags_b();
    }
    if (scene_cell_dispatch_code == 3) {
        return select_mode_response_and_mark_entry(handler_input_a, handler_input_b, person_id);
    }
    return NULL;
}
