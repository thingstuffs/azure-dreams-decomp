#ifndef TOWN_SCENE_EVENT_HOME_RESPONSES_H
#define TOWN_SCENE_EVENT_HOME_RESPONSES_H

#include "common.h"

struct SceneObjectSet;
void *select_home_response_first_or_repeat(struct SceneObjectSet *object_set, s32 entry_index, s32 person_id);
void *select_home_event_response_by_person(struct SceneObjectSet *set, s32 entry_index, s32 person_id);

extern u8 *town_first_response_values[];
extern void *home_first_event_response_pointers[];
extern void *home_repeat_event_response_pointers[];

extern u8 home_default_dialogue_response[];
extern u8 home_mam_pan_give_response[];
extern u8 home_goods_first_response[];
extern u8 home_multi_entry_response[];
extern u8 home_temple_first_response[];
extern u8 home_huusya_first_response[];
extern u8 home_huusya_repeat_response[];
extern u8 home_pool_first_response[];
extern u8 home_pool_repeat_response[];
extern u8 home_dispatched_event_response[];

extern s32 home_selected_event_in_ending;

extern u8 home_selected_event_response[];

#endif
