#ifndef TOWN_SCENE_NICO_HOUSE_SCENE_DATA_H
#define TOWN_SCENE_NICO_HOUSE_SCENE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"
#include "town/scene/object.h"

extern SceneObjectSet nico_house_object_sets[];
extern SceneObjectSet *nico_house_active_sets;
extern u8 nico_house_default_script[];
extern u8 nico_house_choice_eleven_low_value_script[];
extern u8 nico_house_choice_twenty_eight_low_value_script[];
extern u8 nico_house_pad18_first_script[];
extern u8 nico_house_cycled_flag_response[];
extern ScenePositionEntry nico_house_cycled_response_entries[];
extern ScenePositionEntry nico_house_low_id_response_entries[];

#endif
