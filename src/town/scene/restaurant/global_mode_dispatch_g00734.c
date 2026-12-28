/* Run the operation selected by the global mode. */
#include "shared/town_person_ids.h"
#include "town/scene/global_mode_dispatch_g00734.h"
#include "town/scene.h"

/* Returns Patty's restaurant response for the current mode (another one when the scene anchor is high), and 0 for
 * anyone else. */
u8 *select_mode_response_and_mark_entry(s32 unused_context, s32 unused_arg, s32 person_id) {
    u8 *result = 0;

    if (person_id == TOWN_PERSON_PATTY) {
        result = select_fallback_when_below_threshold(restaurant_marked_mode_response_pointers[scene_dispatch_mode_index]);
    }
    func_80018570();
    return result;
}

/* Runs the handler for scene_cell_dispatch_code 0, 1 or 3; returns 0 for any other code. */
void *dispatch_by_scene_cell_code(s32 handler_input_a, s32 handler_input_b, s32 handler_input_c, s32 handler_input_d) {
    if (scene_cell_dispatch_code == 0) {
        return select_mode_response_or_none(handler_input_a, handler_input_b, handler_input_c, handler_input_d);
    }
    if (scene_cell_dispatch_code == 1) {
        return process_event_ids_and_succeed();
    }
    if (scene_cell_dispatch_code == 3) {
        return select_mode_response_and_mark_entry(handler_input_a, handler_input_b, handler_input_c);
    }
    return 0;
}
