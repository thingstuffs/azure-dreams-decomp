#ifndef TOWN_MINIGAME_DISPATCH_H
#define TOWN_MINIGAME_DISPATCH_H
#include "engine/cd/cd_command_queue.h"
extern u8 minigame_module_read_descriptor[];
extern u8 race_track_module_read_descriptor[];
extern u8 casino_module_read_descriptor[];
extern struct InputRecord *scripted_map_change_inputs[];
extern s16 resident_flag_sync_pairs[];
s32 func_80020300(s32, s32, s32, s32);

/* The scene dispatchers start these games without a result. */
void start_gym_func(void);
void start_keima_func(void);

/* The script service table passes four words; an entry lists those that it reads. */
void baken_uriba(void);
s32 start_mogura_func(void);
s32 start_tako_func(void);
s32 scr_func_sn_ball(void);
s32 event_pool_clean_in(void);
s32 change_map_of(s32 map_index);

#endif
