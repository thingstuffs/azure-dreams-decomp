#ifndef TOWN_SCENE_EVENT_H
#define TOWN_SCENE_EVENT_H

#include "common.h"

struct SceneObjectSet;

/* The event scripts use these handlers for their side effects. They pass four words; a handler lists those that it reads. */
void advance_town_event_counter(void);
void clear_hal_flags_and_update_sbs36(void);
void mark_sbs01_pad12_once(void);
void set_script_flag_engei_build(void);
void set_script_flag_fkoya_isaku_scene00_ok(void);
void set_patty_kuinige_and_change_map(void);
void set_script_flag_tw_rain_del(void);
void start_sbs11_pad37_countdown_and_change_map(void);
void set_script_flag_cherrl_love(void);
void set_script_flag_sbs07_pad25(void);
void set_script_flag_sbs07_pad27(void);
void set_script_flag_sbs14_pad21(void);
void set_script_flag_tt_pad80(void);
void set_script_flag_tt_pad81(void);
void set_script_flag_tt_pad89(void);
void set_vivian_love_and_pad32(void);
void set_sbs01_pad11_flag(void);
void set_sbs01_pad11_flag_again(void);

s32 get_script_flag_tt_pad81(void);
s32 get_script_flag_sbs14_pad22(void);
s32 get_script_flag_sbs20_pad07(void);
void reserve_town_stream_11(void);

/* Select the home event argument pair by selector, using the selected entry for selector 2. */
struct TownEventArgumentPair16 *select_event_data_table(s32 unused, s32 selector);

/* Each scene selects one initializer between the dependency and object list updates. */
void init_town_map_sets_building_and_doors(void);
void init_sbs42_scene_and_tako_score_floor(void);
void clear_bar_top_flag_and_set_buffer(void);
void init_okami_give_cape_state(void);
void restore_pending_town_event(void);
void init_nico_house_sets_and_default_script(void);
void update_sbs48_pad15_flag(void);
void install_table_and_test_entries(void);
void init_restaurant_entries_and_default_script(void);
void init_vivian_outing_sets_and_script(void);
void update_cherrl_door_and_nurse_flags(void);
void process_history_and_bind_pointers(void);
void process_history_and_copy_entry_value(void);
void install_sbs27_object_sets(void);
void install_theater_sets_and_entry_script(void);
void select_scene_data_table_by_entry_index(void);
void toggle_active_scene_event(void);
void bind_shop_object_set_and_clear_pad07(void);

s32 check_event_value_in_list(s32 target_value);
s32 forward_context_request_to_handler(struct SceneObjectSet *set, s32 entry_index);
s32 forward_square_pad48_choice_flag(struct SceneObjectSet *set, s32 entry_index);
u8 *select_response_setting_nico_and_ghosh(struct SceneObjectSet *set, s32 unused, s32 person_id);
u8 *select_sero_end_response(struct SceneObjectSet *set, s32 unused, s32 person_id);
void set_ending_event_state(void);

u8 *clear_home_ending_and_get_event_response(s32 unused_selected_entry);
void set_script_flag_sbs14_pad22(void);
u8 *get_event_data_pointer(struct SceneObjectSet *unused_set, s32 unused_choice, s32 unused_slot);

void forward_stored_pair(void);
void clear_script_flag_sbs14_pad02(void);

s32 get_goods_history_variant(void);

/* The two callbacks of invoke_event_state_callback. Each returns the script of its answer. */
u8 *advance_event_state_and_get_resource(void);
u8 *reset_selection_mode_and_get_response(void);

/* Choice predicates of SceneChoice.predicate, installed by scene data and called by find_first_eligible_entry. */
s32 store_prepared_buffer_if_mode_three(struct SceneObjectSet *set, s32 index);
s32 store_selected_buffer_if_mode_five(struct SceneObjectSet *set, s32 index);
s32 store_value_pair_if_mode_four(struct SceneObjectSet *set, s32 index);
s32 store_value_pair_if_mode_six(struct SceneObjectSet *set, s32 index);
/* Choice text selector of SceneChoice.select_response, called by save_context_and_dispatch_entry_type. */
u8 *select_bar_text_by_person_and_set_pad14(struct SceneObjectSet *unused_set, s32 unused_1, s32 person_id);
/* Map-exit callback (MapChangeCallback) that change_map stores and calls. */
struct MapRuntimeState;
struct CdReadCommand;
void advance_dispatch_state_on_request(struct MapRuntimeState *unused_transition,
                                       struct CdReadCommand *unused_map_data);

/* The scene choice table calls the predicate before the selected entry action. */
s32 check_open_end_script_flag(struct SceneObjectSet *unused_0, s32 unused_1);
s32 check_open_sekkyo_end_flag(struct SceneObjectSet *unused_0, s32 unused_1);
u8 *invoke_event_state_callback(struct SceneObjectSet *unused_0, s32 unused_1, s32 unused_2);
u8 *select_indexed_event_value(struct SceneObjectSet *unused_0, s32 unused_1, s32 person_id);

void clear_sbs10_pad22_and_pad30(struct MapRuntimeState *unused_0, struct CdReadCommand *unused_1);

void hold_town_music(void);
void func_8001E578(s32 id);
void func_8001E5F0(s32 id);

#endif
