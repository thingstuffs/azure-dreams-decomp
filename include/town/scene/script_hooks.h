#ifndef INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H
#define INCLUDE_TOWN_SCENE_SCRIPT_HOOKS_H

#include "common.h"
#include "town/scene/object.h"

void noop_scene_script_call(void);
void noop_scene_script_call_b(void);

/* The native and service dispatchers pass four script words. */
u8 *save_context_and_dispatch_entry_type(void);
s32 f_LandBuildingNo(s32 entry_index);
s32 sb01_over_push(void);

/* Scene commands used for their effects. The scripts pass four words; a command lists those that it reads. */
void append_global_town_item(void);
void set_script_flag_cherrl_love_b(void);
void set_mode_one_pad14_and_entry_state_three(void);
void enter_mode_4_when_state_2(void);
void set_scene_xy_beside_nico_by_player_angle(void);
void set_sbs07_pad29_and_counter_two(void);
void set_pending_pool_script(u8 *place);
void set_library_exit_target(void);
void set_script_flag_sbs14_pad13(void);
void change_map_to_pool(void);
void set_sbs11_flags_and_change_map(void);
void init_object_set_runtime_pointers(void);
void set_selected_dish_from_shop_row(void);
void store_selected_dish_in_script_var(void);
void set_script_flag_sbs32_pad12(void);
void set_script_flag_sbs07_pad24(void);
void set_script_flag_sbs32_pad11(void);
void set_speech_balloon_preset_b(void);
void tick_cycling_threshold_counter(void);
void toggle_mizugi_flags_and_change_map(void);

/* Return words consumed by script variable v15. */
s32 is_scene_event_flag_set(void);
s32 get_sbs22_pad04_flag(void);
s32 has_fur_love_flag(void);
s32 store_scene_price_total(void);
s32 compute_scene_shop_price_total(void);
struct ObjectNodeHeader *open_meal_menu_shop(void);
struct ObjectNodeHeader *prepare_carried_items_and_open_shop(void);
SceneObjectSet *install_house_object_sets(void);
struct ObjectNodeHeader *mcard_func_set(void);
s32 scr_func_koya_tamago_pal_ld(void);

extern SceneObjectSet uncle_house_object_set_data[];
extern SceneObjectSet *uncle_house_active_sets;

#endif
