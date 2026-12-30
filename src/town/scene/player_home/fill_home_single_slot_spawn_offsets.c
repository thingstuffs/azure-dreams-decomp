#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "town/scene/component_values_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"

#include "town/data.h"

TownSpawnEntry *fill_home_single_slot_spawn_offsets(void) {
    TownSpawnEntry **spawn_pointer = &home_single_slot_spawn_pointer;

    copy_spawn_offsets_of_home_rank(*spawn_pointer, home_leading_component_values);
    return *spawn_pointer;
}
