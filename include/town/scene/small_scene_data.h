#ifndef TOWN_SCENE_SMALL_SCENE_DATA_H
#define TOWN_SCENE_SMALL_SCENE_DATA_H

#include "common.h"
#include "town/scene/object.h"

/* The object-set tables of the small scenes 11, 14, 22 and 24, and the slot through which each image reads its table. */
extern TownObjectSet small_scene_11_object_sets[];
extern TownObjectSet *small_scene_11_active_object_sets;
extern TownObjectSet small_scene_14_object_sets[];
extern TownObjectSet *small_scene_14_active_object_sets;
extern TownObjectSet small_scene_22_object_sets[];
extern TownObjectSet *small_scene_22_active_object_sets;
extern TownObjectSet small_scene_24_object_sets[];
extern TownObjectSet *small_scene_24_active_object_sets;

#endif
