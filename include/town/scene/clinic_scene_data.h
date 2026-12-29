#ifndef TOWN_SCENE_CLINIC_SCENE_DATA_H
#define TOWN_SCENE_CLINIC_SCENE_DATA_H

#include "common.h"
#include "town/scene/position_entry.h"
#include "town/scene/object.h"

extern ScenePositionEntry hospital_default_entries[];
extern ScenePositionEntry hospital_event_override_entries[];
extern ScenePositionEntry hospital_built_entries[];
extern s16 hospital_required_entry_flags[];
extern SceneObjectSet clinic_object_sets[];
extern SceneObjectSet *clinic_active_sets;

#endif
