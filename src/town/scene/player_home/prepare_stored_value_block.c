#include "town/scene/home_value_records.h"
#include "town/scene/home_spawn_data.h"
#include "town/scene/component_values_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/motion.h"

#include "town/data.h"

TownSpawnEntry *prepare_stored_value_block(void)
{
    TownSpawnEntry **stored_value = &home_single_slot_spawn_pointer;

    copy_callback_value_to_destination(*stored_value, home_leading_component_values);
    return *stored_value;
}
