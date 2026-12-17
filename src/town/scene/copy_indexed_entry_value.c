#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/choice_data.h"


/* The selected callback belongs to the second entry of this spawn list. */
TownSpawnEntry *copy_indexed_entry_value(s32 index) {
    TownSpawnEntry *destination = scene_copied_choice_value;

    destination[1].callback_id = town_indexed_values[index].value;
    return destination;
}
