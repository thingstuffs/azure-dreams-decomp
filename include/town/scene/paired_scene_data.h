#ifndef TOWN_SCENE_PAIRED_SCENE_DATA_H
#define TOWN_SCENE_PAIRED_SCENE_DATA_H

#include "common.h"
#include "town/scene/object.h"

/* Scenes 2 and 3 hold a copy each of four object-set tables. */
extern TownObjectSet paired_scene_first_object_sets[];
extern TownObjectSet sbs02_second_object_sets[];
extern TownObjectSet sbs03_second_object_sets[];
extern TownObjectSet paired_scene_third_object_sets[];
extern TownObjectSet sbs02_fourth_object_sets[];
extern TownObjectSet sbs03_fourth_object_sets[];
extern TownObjectSet *paired_scene_active_object_sets;

TownObjectSet *get_data_pointer_16400(void);
TownObjectSet *get_data_pointer_16_a_0_c(void);
extern u8 paired_scene_shared_choice_response[];
extern u8 paired_scene_kind_four_response[];
extern u8 paired_scene_kind_five_response[];
extern u8 paired_scene_fixed_script[];
extern u8 paired_scene_second_fixed_script[];

#endif
