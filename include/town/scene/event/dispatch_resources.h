#ifndef TOWN_SCENE_EVENT_DISPATCH_RESOURCES_H
#define TOWN_SCENE_EVENT_DISPATCH_RESOURCES_H

#include "common.h"
#include "town/scene/object.h"

extern s32 scene_dispatch_step_resource;
extern s32 bar_top_reset_response;
extern SceneObjectSet scene_pending_event_reset_data[];
extern s32 sbs48_pad15_next_data;
extern s32 vivian_outing_entry_data;
extern u8 vivian_outing_default_script[];
extern SceneObjectSet scene_toggle_event_data[];
extern SceneObjectSet *scene_toggle_active_object_sets;
extern s32 scene_flagged_resource_words[];

#endif
