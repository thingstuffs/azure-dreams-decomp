#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"

/* Returns the person's special data if any; else sets F_sb34_00 and looks up a fallback response, with an override
 * for Nico's dad. */
u8 *select_nico_house_response_with_dad_override(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *entry;

    entry = get_nico_house_response_for_high_anchor(person_id);
    if (entry != NULL) {
        return entry;
    }
    set_script_flag_bit(F_sb34_00);
    entry = update_entry_flags_and_get_response(nico_house_special_fallback_response_entries,
                                                scene_event_required_flags, set, person_id);
    if ((person_id == TOWN_PERSON_NICOS_DAD) &&
        (resolve_entry_flag(nico_house_special_fallback_response_entries, set, TOWN_PERSON_NICOS_DAD) != 0)) {
        entry = &nico_house_entry_28_override_response;
    }
    return entry;
}
