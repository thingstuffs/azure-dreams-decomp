#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/component_values_data.h"

/* Apply three value tables to consecutive destinations and return their base. */
TownSpawnEntry *build_three_value_block(void) {
    TownSpawnEntry **base_ptr = home_triple_slot_spawn_pointer;

    copy_callback_value_to_destination(base_ptr[0], home_leading_component_values);
    copy_callback_value_to_destination(base_ptr[0] + 1, scene_first_component_values);
    copy_callback_value_to_destination(base_ptr[0] + 2, scene_second_component_values);
    return base_ptr[0];
}
