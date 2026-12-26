#include "shared/town_person_ids.h"
#include "town/scene/record_queries.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"


/* Looks up an entry or selects a fallback, with a special case for entry 0x1C. */
void *lookup_entry_fallback_special_case(SceneObjectSet *lookup_key, s32 unused, s32 person_id) {
    void *entry;

    entry = get_special_data_for_low_value_id(person_id);
    if (entry != 0) {
        return entry;
    }
    set_script_flag_bit(F_sb34_00);
    entry = apply_entry_position(nico_house_special_fallback_response_entries, scene_event_lookup_context, lookup_key, person_id);
    if ((person_id == TOWN_PERSON_NICOS_DAD) && (resolve_entry_flag(nico_house_special_fallback_response_entries, lookup_key, TOWN_PERSON_NICOS_DAD) != 0)) {
        entry = &nico_house_entry_28_override_response;
    }
    return entry;
}
