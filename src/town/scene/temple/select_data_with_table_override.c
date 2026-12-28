#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"
#include "town.h"
#include "town/scene.h"


/* Looks up the choice's response, replaced by a special one once a bowling alley is finished on any lot. */
void *select_data_with_table_override(SceneObjectSet *selection_value, s32 unused, s32 selection_mode) {
    void *result;

    result = update_entry_flags_and_get_response(&sbs17_choice_position_entries[1], sbs17_choice_position_flags, selection_value, selection_mode);
    if (is_building_in_slot_first_byte(12) != 0) {
        result = sbs17_choice_first_value_12_override_response;
    }
    return result;
}
