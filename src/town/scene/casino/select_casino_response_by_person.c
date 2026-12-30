#include "shared/town_person_ids.h"
#include "town/scene/position_entries.h"
#include "town/scene/casino_override_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/data.h"

/* Returns the casino response for the speaker, with flag-gated overrides for Kikka, Romi and Vivian; for Vivian,
 * clears F_sbs43_pad14 while the entry's flag is not set. */
u8 *select_casino_response_by_person(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *entry_data;

    entry_data = update_entry_flags_and_get_response(casino_override_response_entries,
                                                     casino_override_required_entry_flags, set, person_id);

    if (person_id == TOWN_PERSON_KIKKA &&
        resolve_entry_flag(casino_override_response_entries, set, TOWN_PERSON_KIKKA)) {
        return casino_selection_50_override_response;
    }
    if (person_id == TOWN_PERSON_ROMI && resolve_entry_flag(casino_override_response_entries, set, TOWN_PERSON_ROMI)) {
        return casino_selection_33_override_response;
    }
    if (person_id == TOWN_PERSON_VIVIAN) {
        if (!resolve_entry_flag(casino_override_response_entries, set, TOWN_PERSON_VIVIAN)) {
            clear_script_flag_bit(F_sbs43_pad14);
        }
        if (get_script_flag_mask(F_sbs43_pad14)) {
            return casino_selection_12_pad14_response;
        }
    }
    return entry_data;
}
