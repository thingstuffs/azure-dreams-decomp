/* Initialize player effect handlers from prior state. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A7DDC. */
#include "town/player/effect_handlers_g00576.h"
#include "town/player.h"
#include "town/player/effect.h"

/* Set the record handlers, initialize its data, clear the global state, and finish setup. */
void initialize_effect_record_handlers(TownPlayerRecord *record_data, s32 unused, s32 destination) {
    NODE_HEADER(record_data)->update_callback = update_effect_record_and_dispatch;
    store_entry_and_set_frame((s32) &bicycle_ride_direction_frames, record_data, (void *) destination);
    record_data->action_callback = &update_town_movement_and_actions;
    overlay_height_in_range = 0;
    unlink_node_if_registered(record_data);
}

/* Update the target using two values from the preceding state block. */
void update_target_from_previous_state(void) {
    s32 *target = &scene_object_payload_alias;
    s32 *source_state = target - 8;


    initialize_effect_record_handlers((TownPlayerRecord *)target, source_state[2], source_state[3]);
}
