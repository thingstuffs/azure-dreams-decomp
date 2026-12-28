#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "town/scene/component_values_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Set the offsets of the two paired home spawn entries for the current case and return the first. */
TownSpawnEntry *fill_home_pair_slot_spawn_offsets(void) {
    TownSpawnEntry **stored_value = home_pair_slot_spawn_pointer;

    copy_spawn_offsets_by_callback_index(stored_value[0], home_leading_component_values);
    copy_spawn_offsets_by_callback_index(stored_value[0] + 1, home_trailing_component_values);
    return stored_value[0];
}
