#ifndef INCLUDE_TOWN_SCENE_DATA_ACCESS_H
#define INCLUDE_TOWN_SCENE_DATA_ACCESS_H

#include "common.h"

s32 *get_scene_entry_data_a(void);
s32 *get_scene_entry_data_b(void);
s32 *get_scene_entry_data_c(void);
s32 *get_scene_entry_data_d(void);
s32 *get_scene_entry_data_e(void);
s32 scene_condition_false_a(void);
u8 *get_scene_entry_bytes(void);
void initialize_scene_entry_data_a(void);
void initialize_scene_entry_data_b(void);
void initialize_scene_entry_data_c(void);
void request_scene_rescan_a(void);
void request_scene_rescan_b(void);
void request_scene_rescan_c(void);
void request_scene_rescan_d(void);
void request_scene_rescan_e(void);
void set_scene_handler_value_a(s32 handler_value);
void set_scene_handler_value_b(s32 handler_value);
void set_scene_handler_value_c(s32 handler_value);
void set_scene_handler_value_d(s32 handler_value);
void set_scene_handler_value_e(s32 handler_value);
void set_scene_handler_value_f(s32 handler_value);

extern s32 scene_mode_one_fallback_target[];
extern s32 scene_mode_one_entry_offsets[];
extern s32 scene_mode_two_entry_offsets[];
extern s32 scene_mode_three_entry_offsets[];
extern u8 D_80016524[];
extern u8 D_80016578[];
extern u8 D_800165CC[];
extern u8 D_80016620[];
extern u8 D_800176D4[];
extern void *D_8001778C;
extern s32 D_80017950;
extern s32 *D_800183E8;
extern s32 D_800183EC;
extern s32 D_800183F0;
extern u8 *D_80018BF0;
extern s32 *D_8001917C;
extern s32 *D_80019270;
extern u8 D_80019678;
extern s32 D_8001968C;
extern s32 D_8001B324;
extern s32 D_8001B328;
extern s32 D_8001C328;
extern s32 D_8001C7C4;
extern s32 scene_handler_e_value;
extern s32 scene_rescan_d_requested;
extern u8 monster_hut_entry_default_table[];
extern void *monster_hut_entry_table_pointer;
#endif
