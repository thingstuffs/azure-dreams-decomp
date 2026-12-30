#include "town/scene/library_scene_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene.h"

#include "town/data.h"

/* Returns the library response for the speaker, may count the entry down if its flags are clear, and sets
 * Ft_s07_mia_bikou_start. */
u8 *select_response_starting_mia_bikou(SceneObjectSet *set, s32 unused, s32 selection) {
    void *result;

    result = update_entry_flags_and_get_response(library_mia_bikou_position_entries, library_required_entry_flags, set,
                                                 selection);
    if ((get_script_flag_mask(scene_request_flag_id) == 0) &&
        (resolve_entry_flag(library_mia_bikou_position_entries, set, selection) == 0)) {
        decrement_entry_counter_if_flag();
    }
    set_script_flag_bit(Ft_s07_mia_bikou_start);
    return result;
}
