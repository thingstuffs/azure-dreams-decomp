#include "town/scene/record_queries.h"
#include "town/scene/condition_responses.h"
#include "town/scene/map_event_position_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"
#include "town/scene/flags.h"

// Returns the lookup result or an alternate pointer selected by the current state.
u8 *select_response_by_object_active_flag(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *lookupResult;

    lookupResult = update_entry_flags_and_get_response(town_map_object_active_response_entries,
                                                       scene_dispatch_required_flags, set, person_id);
    if (get_total_progress_state() != 0) {
        if (get_script_flag_mask(Ftt_pad34) == 0) {
            return town_object_active_pad34_clear_response;
        }
        return town_object_active_pad34_set_response;
    }
    return lookupResult;
}
