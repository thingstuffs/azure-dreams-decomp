#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"
#include "town.h"
#include "town/scene.h"
#include "shared/town_building_ids.h"

/* Looks up the choice's response, replaced by a special one once a bowling alley is finished on any lot. */
u8 *select_data_with_table_override(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *result;

    result = update_entry_flags_and_get_response(&sbs17_choice_position_entries[1], sbs17_choice_position_flags, set,
                                                 person_id);
    if (is_building_in_slot_first_byte(TOWN_BUILDING_BOWLING_ALLEY) != 0) {
        result = sbs17_choice_first_value_12_override_response;
    }
    return result;
}
