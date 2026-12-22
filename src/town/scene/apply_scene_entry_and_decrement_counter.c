#include "town/scene/library_scene_data.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/data.h"

/* Runs the operation and invokes the fallback when both checks return zero. */
void *apply_scene_entry_and_decrement_counter(TownObjectSet *set, s32 unused, s32 aux_input) {
    void *result;

    result = apply_entry_position(library_counter_response_entries, &library_lookup_context, set, aux_input);
    if ((get_script_flag_mask(scene_request_flag_id) == 0) && (resolve_entry_flag(library_counter_response_entries, set, aux_input) == 0)) {
        decrement_entry_counter_if_flag();
    }
    return result;
}
