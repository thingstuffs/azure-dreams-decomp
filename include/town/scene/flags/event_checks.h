#ifndef INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H
#define INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H

#include "common.h"
struct FlagPairObjectSet;
struct SceneObjectSet;

s32 update_and_test_pending_entry_flags(struct SceneObjectSet *set, s32 entry_index);

s32 check_flag_test_record(struct FlagPairObjectSet *set);
s32 check_record_flag_if_global_clear(struct FlagPairObjectSet *set);

extern u8 library_pad16_first_response[];
extern u8 cherrl_house_scene02_default_script[];
extern u8 hospital_first_nurse_event_default_script[];
#endif
