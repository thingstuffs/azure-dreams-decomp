/* Initialize player effect handlers from prior state. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800A7DDC. */
#include "town/player/effect_handlers_g00576.h"
#include "town/player/record.h"
#include "town/player.h"
#include "town/player/effect.h"

/* Set the record handlers, initialize its data, clear the global state, and finish setup. */
void initialize_effect_record_handlers(TownPlayerRecord *record_data, ObjectPosition *unused, SpriteFrameState *destination) {
    NODE_HEADER(record_data)->update_callback = update_effect_record_and_dispatch;
    store_entry_and_set_frame((s32) &bicycle_ride_direction_frames, record_data, destination);
    record_data->action_callback = &update_town_movement_and_actions;
    overlay_height_in_range = 0;
    unlink_node_if_registered(record_data);
}

/* Update the target using two values from the preceding state block. */
void update_target_from_previous_state(void) {
    TownPlayerRecord *target = &scene_object_payload_alias;
    ObjectNodeHeader *node = NODE_HEADER(target);


    initialize_effect_record_handlers(target, node->position, node->sprite);
}
