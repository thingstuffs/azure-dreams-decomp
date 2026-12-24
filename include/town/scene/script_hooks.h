#ifndef INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H
#define INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H

#include "common.h"

void noop_scene_script_call(void);
void noop_scene_script_call_b(void);

/* The native and service dispatchers pass four script words. */
void *save_context_and_dispatch_entry_type(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
s32 f_LandBuildingNo(s32 entry_index, s32 unused_1, s32 unused_2, s32 unused_3);
s32 sb01_over_push(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Scene commands used for their effects. The scripts pass four words. */
void append_global_town_item(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_cherrl_love_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void enter_dispatch_mode_one_with_pad_flags(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void enter_mode_4_when_state_2(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void run_scene_callbacks_with_x_offset(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void run_scene_operation_514(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_current_entry_value(s32 value, s32 unused_1, s32 unused_2, s32 unused_3);
void set_library_exit_target(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs14_pad13(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void change_map_after_flag_test(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void enter_scene(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void init_object_set_runtime_pointers(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_selected_row_from_object_lookup(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_sbs32_pad12_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs07_pad24(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs32_pad11(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_speech_balloon_preset_b(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void tick_cycling_threshold_counter(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void toggle_player_mizugi_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

/* Return words consumed by script variable v15. */
s32 is_scene_event_flag_set(void);
s32 invoke_status_handler_with_code_780(void);
s32 has_fur_love_flag(void);
s32 store_scene_price_total(void);
s32 compute_scene_cost_total(void);
struct ObjectNodeHeader *register_command_records(void);
struct ObjectNodeHeader *prepare_and_register_entry_buffer(void);
void *bind_scene_pointer(void);
void *mcard_func_set(void);
s32 scr_func_koya_tamago_pal_ld(void);

extern u8 uncle_house_object_set_data[];
extern void *uncle_house_active_sets;

#endif
