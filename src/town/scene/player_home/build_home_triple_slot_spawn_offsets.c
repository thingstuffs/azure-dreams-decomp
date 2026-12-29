#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene/component_values_data.h"

/* Fills three home spawn entries with the offsets for the player's home rank and returns the first. */
TownSpawnEntry *build_home_triple_slot_spawn_offsets(void) {
    TownSpawnEntry **base_ptr = home_triple_slot_spawn_pointer;

    copy_spawn_offsets_of_home_rank(base_ptr[0], home_leading_component_values);
    copy_spawn_offsets_of_home_rank(base_ptr[0] + 1, middle_spawn_offsets);
    copy_spawn_offsets_of_home_rank(base_ptr[0] + 2, home_trailing_component_values);
    return base_ptr[0];
}
