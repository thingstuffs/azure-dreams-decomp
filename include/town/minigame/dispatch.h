#ifndef TOWN_MINIGAME_DISPATCH_H
#define TOWN_MINIGAME_DISPATCH_H
#include "modules/control_cd.h"
extern u8 minigame_module_read_descriptor[];
extern u8 race_track_module_read_descriptor[];
extern u8 casino_module_read_descriptor[];
extern s32 scripted_map_change_inputs[];
extern s16 resident_flag_sync_pairs[];
s32 func_80020300(s32, s32, s32, s32);

/* The scene dispatchers start these games without a result. */
void start_gym_func(void);
void start_keima_func(void);

/* The script service table passes four words to each entry. */
void baken_uriba(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 start_mogura_func(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 start_tako_func(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 scr_func_sn_ball(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 event_pool_clean_in(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 change_map_of(s32 map_index, s32 unused_1, s32 unused_2, s32 unused_3);

#endif
