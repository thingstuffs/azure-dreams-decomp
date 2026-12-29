#ifndef INCLUDE_TOWN_SCENE_DATA_ACCESS_H
#define INCLUDE_TOWN_SCENE_DATA_ACCESS_H

#include "town/scene/object.h"
#include "common.h"

s32 *get_home_return_entry_data_a(void);
s32 *get_scene_entry_data_b(void);
s32 *get_scene_entry_data_c(void);
u8 *get_scene_entry_data_d(void);
s32 *get_scene_entry_data_e(void);
s32 scene_condition_false_a(void);
u8 *get_home_return_entry_bytes(void);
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
extern u8 home_return_entry_bytes;
extern u8 home_return_entry_bytes_b[];
extern s32 home_return_entry_data_a;
extern u8 theater_scene_entry_default_script[];
extern u8 theater_scene_entry_alternate_default_script[];
extern s32 scene_handler_e_value;
extern s32 scene_rescan_d_requested;
extern SceneObjectSet monster_hut_default_object_sets[];
extern SceneObjectSet *monster_hut_active_sets;
#endif
