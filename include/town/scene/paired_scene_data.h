#ifndef TOWN_SCENE_PAIRED_SCENE_DATA_H
#define TOWN_SCENE_PAIRED_SCENE_DATA_H

#include "common.h"
#include "town/scene/object.h"

/* Scenes 2 and 3 hold a copy each of four object-set tables. */
extern SceneObjectSet paired_scene_first_object_sets[];
extern SceneObjectSet paired_scene_second_object_sets[];
extern SceneObjectSet paired_scene_third_object_sets[];
extern SceneObjectSet paired_scene_fourth_object_sets[];
extern SceneObjectSet *paired_scene_active_object_sets;

extern u8 paired_scene_shared_choice_response[];
extern u8 paired_scene_kind_four_response[];
extern u8 paired_scene_kind_five_response[];
extern u8 paired_scene_fixed_script[];
extern u8 paired_scene_second_fixed_script[];

#endif
