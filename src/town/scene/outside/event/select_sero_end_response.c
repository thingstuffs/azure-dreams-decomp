#include "town/scene/event_lookup_data.h"
#include "town/scene/event/map_sero_responses.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/event.h"
#include "town/scene/object.h"
#include "town/scene/flags.h"
#include "shared/town_person_ids.h"

/* Returns the script for Chero or for the cat, 0 for anyone else. Chero has two: the first while the entry flag of the given
 * set is clear, when F_sero_end and the entry flag of the current set are set, and the other once it is set. */
u8 *select_sero_end_response(struct SceneObjectSet *set, s32 unused, s32 person_id) {
    if (person_id == TOWN_PERSON_CHERO) {
        if (get_script_flag_mask(set->entry_flag) != 0) {
            return town_map_sero_end_repeat_response;
        }
        set_current_entry_script_flag();
        set_script_flag_bit(F_sero_end);
        return town_map_sero_end_first_response;
    }
    if (person_id == TOWN_PERSON_CAT) {
        return town_map_sero_code_68_response;
    }
    return NULL;
}
