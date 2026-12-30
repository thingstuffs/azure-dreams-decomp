#include "shared/town_person_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"
#include "town/player/state.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/nico_house_scene_data.h"

#include "town/data.h"
#include "town/scene/position_entries.h"

/* Looks up what a person says. Nico also sets the script flag of the current object set and may give the repeat response;
 * Nico's dad gives a script of his own the first time. */
u8 *select_response_with_nico_and_dad_overrides(SceneObjectSet *set, s32 unused_arg, s32 person_id) {
    void *entry_data;
    ScenePositionEntry *entry_table;

    entry_table = nico_house_selector_override_entries;
    entry_data = update_entry_flags_and_get_response(entry_table, scene_event_required_flags, set, person_id);
    if (person_id == TOWN_PERSON_NICO) {
        set_current_entry_script_flag();
        if (resolve_entry_flag(entry_table, set, TOWN_PERSON_NICO) != 0) {
            return nico_house_sero_repeat_response;
        }
        return entry_data;
    }
    if (person_id == TOWN_PERSON_NICOS_DAD) {
        if (get_script_flag_mask(F_sbs34_pad18) == 0) {
            set_script_flag_bit(F_sbs34_pad18);
            return nico_house_pad18_first_script;
        }
    }
    return entry_data;
}
