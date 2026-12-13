#ifndef TOWN_MINIGAME_DISPATCH_H
#define TOWN_MINIGAME_DISPATCH_H
#include "modules/control_cd.h"
extern u8 minigame_module_read_descriptor[];
extern u8 race_track_module_read_descriptor[];
extern u8 casino_module_read_descriptor[];
extern s32 scripted_map_change_inputs[];
extern s16 resident_flag_sync_pairs[];
s32 func_80020300(s32, s32, s32, s32);

#endif
