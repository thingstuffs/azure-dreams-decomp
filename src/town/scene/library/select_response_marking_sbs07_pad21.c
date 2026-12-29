#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/player/script_flags.h"
#include "town/scene/state_data.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/library_scene_data.h"


/* Return the first-time library response, setting F_sbs07_pad21, until that flag is set or while the entry's flags
 * are clear; else the shared one. */
const u8 *select_response_marking_sbs07_pad21(SceneObjectSet *set, s32 unused, s32 person_id)
{
    ScenePositionEntry *response_entries = library_request_flag_response_entries;

    update_script_flags_by_key(response_entries, set, person_id);
    if (((get_script_flag_mask(scene_request_flag_id) == 0) &&
         (resolve_entry_flag(response_entries, set, person_id) == 0)) ||
        (get_script_flag_mask(F_sbs07_pad21) == 0)) {
        set_script_flag_bit(F_sbs07_pad21);
        return sbs07_pad21_first_time_response;
    }
    return library_shared_response;
}
