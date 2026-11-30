#ifndef INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H
#define INCLUDE_TOWN_SCENE_FLAGS_EVENT_CHECKS_H

#include "common.h"
struct TownObjectSet;

s32 update_and_test_pending_entry_flags(struct TownObjectSet *kind, s32 value);

s32 check_flag_test_record(void *record);
s32 check_record_flag_if_global_clear(void *record);

extern s16 D_80017938;
extern s16 D_80017944;
extern s16 D_80017968;
extern s32 *D_80017A98;
extern s32 D_80017D64;
extern u8 D_80019950[];
extern s8 D_8001ABF9;
extern s8 D_8001BD48[];
#endif
