#include "town/scene/library_scene_data.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/data.h"

/* Returns the library response for the speaker and, when neither the request flag nor the entry's flag is set, calls
 * decrement_entry_counter_if_flag. */
u8 *apply_scene_entry_and_decrement_counter(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *result;

    result = update_entry_flags_and_get_response(library_counter_response_entries, library_required_entry_flags, set,
                                                 person_id);
    if ((get_script_flag_mask(scene_request_flag_id) == 0) &&
        (resolve_entry_flag(library_counter_response_entries, set, person_id) == 0)) {
        decrement_entry_counter_if_flag();
    }
    return result;
}
