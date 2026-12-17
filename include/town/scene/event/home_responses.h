#ifndef TOWN_SCENE_EVENT_HOME_RESPONSES_H
#define TOWN_SCENE_EVENT_HOME_RESPONSES_H

#include "common.h"

void *resolve_event_response_key(s32 unused_a, s32 unused_choice_index, s32 key);
void *dispatch_event_request(s32 request, s32 choice_index, s32 mode);

extern s32 town_first_response_values[];
extern void *home_first_event_response_pointers[];
extern void *home_repeat_event_response_pointers[];

extern s8 home_default_dialogue_response[];
extern s8 home_mam_pan_give_response[];
extern s8 home_goods_first_response[];
extern s8 D_80016D77[];
extern s8 home_temple_first_response[];
extern s8 home_huusya_first_response[];
extern s8 home_huusya_repeat_response[];
extern s8 home_pool_first_response[];
extern s8 home_pool_repeat_response[];
#endif
