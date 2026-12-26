#include "common.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/position_entries.h"
#include "town.h"
#include "town/scene.h"


/* Select a result and override it when condition 12 is active. */
void *select_data_with_table_override(SceneObjectSet *selection_value, s32 unused, s32 selection_mode) {
    void *result;

    result = apply_entry_position(&sbs17_choice_position_entries[1], sbs17_choice_position_flags, selection_value, selection_mode);
    if (town_pair_table_has_first(12) != 0) {
        result = sbs17_choice_first_value_12_override_response;
    }
    return result;
}
