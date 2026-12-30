#include "shared/town_person_ids.h"
#include "town/scene/entry_flag_queries.h"
#include "town/scene/flags/variant_responses.h"
#include "town/scene/flag_override_entries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/position_entries.h"

/* Looks up an entry and applies conditional overrides for variants 45 through 47. */
u8 *select_response_with_flag_overrides(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *default_result;

    default_result = update_entry_flags_and_get_response(grandpa_house_flag_override_response_entries,
                                                         grandpa_house_required_entry_flags, set, person_id);

    if (person_id == TOWN_PERSON_AUNT &&
        resolve_entry_flag(grandpa_house_flag_override_response_entries, set, TOWN_PERSON_AUNT)) {
        clear_script_flag_bit(F_sbs35_pad03);
        return grandpa_variant_45_pad03_clear_response;
    }
    if (person_id == TOWN_PERSON_UNCLE &&
        resolve_entry_flag(grandpa_house_flag_override_response_entries, set, TOWN_PERSON_UNCLE)) {
        return grandpa_variant_46_flag_response;
    }
    if (person_id == TOWN_PERSON_GRANDPA &&
        resolve_entry_flag(grandpa_house_flag_override_response_entries, set, TOWN_PERSON_GRANDPA)) {
        return grandpa_variant_47_flag_response;
    }
    return default_result;
}
