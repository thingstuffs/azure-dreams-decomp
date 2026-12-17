#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "town/scene/component_values_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/data.h"

/* Process the stored value and its offset by 0x14, then return the stored value. */
TownSpawnEntry *prepare_stored_value_pair(void) {
    TownSpawnEntry **stored_value = home_pair_slot_spawn_pointer;

    copy_callback_value_to_destination(stored_value[0], home_leading_component_values);
    copy_callback_value_to_destination(stored_value[0] + 1, scene_second_component_values);
    return stored_value[0];
}
