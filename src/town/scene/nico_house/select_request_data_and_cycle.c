#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/nico_house_scene_data.h"
#include "town/scene/position_entries.h"

/* Selects a request result and conditionally advances a three-state cursor. */
u8 *select_request_data_and_cycle(SceneObjectSet *set, s32 unused, s32 person_id) {
    u8 *result;
    s32 cursor;

    result = get_nico_house_script_for_high_anchor(person_id);
    if (result != NULL) {
        return result;
    }
    result = update_entry_flags_and_get_response(nico_house_cycled_response_entries, scene_event_required_flags, set,
                                                 person_id);
    cursor = read_script_flag_range(F_sbs34_pad16, 2);
    if (get_script_flag_mask(F_sbs34_pad23) == 0) {
        cursor++;
        if (cursor == 3) {
            cursor = 0;
        }
        write_script_flag_range(F_sbs34_pad16, cursor, 2);
    }
    if ((person_id == TOWN_PERSON_NICO) &&
        (resolve_entry_flag(nico_house_cycled_response_entries, set, TOWN_PERSON_NICO) != 0)) {
        result = nico_house_cycled_flag_response;
    }
    return result;
}
