#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/scene/event.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/motion.h"

#include "town/scene/flags.h"

#include "town/data.h"

/* Picks the reply in Nico's house; talking to Nico can also step a four-state counter at F_sbs34_pad16 and override
 * the reply. */
u8 *select_response_cycling_sbs34_state(SceneObjectSet *set, s32 unused, s32 person_id) {
    ScenePositionEntry *event_table;
    void *result;
    s32 state_index;

    if (person_id == TOWN_PERSON_PLAYER) {
        return nico_house_player_response;
    }

    result = get_nico_house_response_for_high_anchor(person_id);
    if (result != NULL) {
        return result;
    }

    event_table = nico_house_gated_cycle_response_entries;
    result = update_entry_flags_and_get_response(event_table, scene_event_required_flags, set, person_id);
    state_index = read_script_flag_range(F_sbs34_pad16, 2);

    if (person_id != TOWN_PERSON_NICO) {
        return result;
    }

    set_script_flag_bit(F_sbs34_pad24);
    if (query_referenced_flag_for_table_entry(event_table, set, TOWN_PERSON_NICO) == 0) {
        if (get_script_flag_mask(F_sbs34_pad23) == 0) {
            state_index++;
            if (state_index == 4) {
                state_index = 0;
            }
            write_script_flag_range(F_sbs34_pad16, state_index, 2);
        }
    }

    if (resolve_entry_flag(nico_house_gated_cycle_response_entries, set, person_id) == 0) {
        return result;
    }
    return nico_house_gated_cycle_override_response;
}
