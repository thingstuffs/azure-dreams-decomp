#ifndef TOWN_SCENE_COMPONENT_VALUES_DATA_H
#define TOWN_SCENE_COMPONENT_VALUES_DATA_H

#include "common.h"
#include "town/scene/home_value_records.h"

/* Offsets of the first, the second and the last spawn entry of the home, by the player's home rank
 * (copy_spawn_offsets_of_home_rank). */
extern TownSpawnOffset *home_leading_component_values[3];
extern TownSpawnOffset *middle_spawn_offsets[3];
extern TownSpawnOffset *home_trailing_component_values[3];

#endif
