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

/* Looks up entry data and applies entry-specific overrides. */
void *lookup_entry_and_apply_override(SceneObjectSet *lookup_key, s32 unused, s32 person_id)
{
    void *entry_data;

    entry_data = apply_entry_position(&casino_override_response_entries, casino_override_required_entry_flags, lookup_key, person_id);

    if (person_id == TOWN_PERSON_KIKKA && resolve_entry_flag(&casino_override_response_entries, lookup_key, TOWN_PERSON_KIKKA)) {
        return casino_selection_50_override_response;
    }
    if (person_id == TOWN_PERSON_ROMI && resolve_entry_flag(&casino_override_response_entries, lookup_key, TOWN_PERSON_ROMI)) {
        return casino_selection_33_override_response;
    }
    if (person_id == TOWN_PERSON_VIVIAN) {
        if (!resolve_entry_flag(&casino_override_response_entries, lookup_key, TOWN_PERSON_VIVIAN)) {
            clear_script_flag_bit(F_sbs43_pad14);
        }
        if (get_script_flag_mask(F_sbs43_pad14)) {
            return casino_selection_12_pad14_response;
        }
    }
    return entry_data;
}
