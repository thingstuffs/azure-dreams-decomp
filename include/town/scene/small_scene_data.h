#ifndef TOWN_SCENE_SMALL_SCENE_DATA_H
#define TOWN_SCENE_SMALL_SCENE_DATA_H

#include "common.h"
#include "town/scene/object.h"

/* The object sets of a small scene (7, 11, 22 and 24, each in an image of its own) and the slot through which the image reads them; scene 14 has them in the file of its data. */
extern FlagPairObjectSet small_scene_14_object_sets[];
extern FlagPairObjectSet *small_scene_14_active_object_sets;
extern FlagPairObjectSet small_scene_object_sets[];
extern FlagPairObjectSet *small_scene_active_object_sets;

#endif
