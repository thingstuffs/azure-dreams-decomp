#include "common.h"
#include "town/scene/indexed_values_data.h"
#include "town/scene/choice_data.h"


/* The selected callback belongs to the second entry of this spawn list. */
TownSpawnEntry *set_choice_callback_id_by_index(s32 index) {
    TownSpawnEntry *destination = scene_choice_spawn_entries;

    destination[1].callback.word = town_indexed_values[index].callback_id;
    return destination;
}
