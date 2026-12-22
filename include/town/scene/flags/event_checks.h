#ifndef INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H
#define INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H

#include "common.h"
struct TownObjectSet;

s32 update_and_test_pending_entry_flags(struct TownObjectSet *kind, s32 value);

s32 check_flag_test_record(struct TownObjectSet *record);
s32 check_record_flag_if_global_clear(struct TownObjectSet *record);

extern u8 library_pad16_first_response[];
extern s8 cherrl_house_scene02_default_script;
extern s8 hospital_first_nurse_event_default_script[];
#endif
