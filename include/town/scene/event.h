#ifndef TOWN_SCENE_EVENT_H
#define TOWN_SCENE_EVENT_H

#include "common.h"

struct TownObjectSet;

/* The event scripts pass four words and use these handlers for their side effects. */
void advance_town_event_counter(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void clear_hal_flags_and_update_sbs36(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void mark_sbs01_pad12_once(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_theater_build_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_fkoya_isaku_scene00_ok_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_patty_kuinige_and_call_services(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_rain_delete_flag(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_sbs11_pad37_and_entry_state(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_cheriru_love(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs07_pad25(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs07_pad27(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_sbs14_pad21(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_tt_pad80(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_tt_pad81(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_script_flag_tt_pad89(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void set_vivian_love_and_pad32(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void trigger_event_resource_400(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);
void trigger_event_resource_400_again(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3);

s32 get_script_flag_tt_pad81(void);
s32 get_script_flag_sbs14_pad22(void);
s32 get_script_flag_sbs20_pad07(void);
s32 invoke_callback_event_11(void);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
u8 *select_event_data_table(s32 unused, s32 selector);

/* Each scene selects one initializer between the dependency and object list updates. */
void initialize_active_event_data(void);
void init_town_event_counter(void);
void clear_bar_top_flag_and_set_buffer(void);
void restore_pending_town_event(void);
void init_scene_and_position_record_pointers(void);
void update_sbs48_pad15_flag(void);
void install_table_and_test_entries(void);
void init_entry_pointers(void);
void init_scene_pointers(void);
void update_cheril_door_and_nurse_flags(void);
void process_history_and_bind_pointers(void);
void process_history_and_copy_entry_value(void);
void select_data_by_kind_and_index(void);
void select_scene_action_data(void);
void select_scene_data_table_by_entry_index(void);
void toggle_active_scene_event(void);
void bind_selected_runtime_pointer(void);

s32 check_event_value_in_list(s32 target_value);
s32 forward_context_request_to_handler(struct TownObjectSet *entry, s32 entry_index);
s32 forward_context_request_to_handler_c_68(struct TownObjectSet *entry, s32 entry_index);
void *select_response_setting_nico_and_ghosh(struct TownObjectSet *dispatch_value, s32 unused, s32 dispatch_context);
void *select_sero_end_response(struct TownObjectSet *object, s32 unused, s32 eventCode);
void set_ending_event_state(void);

s32 *clear_event_resource_state_and_get_buffer(s32 unused_selected_entry);
void set_script_flag_sbs14_pad22(void);
u8 *get_event_data_pointer(void);

void forward_stored_pair(void);
void clear_script_flag_sbs14_pad02(void);

s32 query_priority_event_state(void);

/* The two event-state callbacks of invoke_event_state_callback: its slot returns a generic pointer (one returns a
 * counter resource, the other a byte table). */
void *advance_event_state_and_get_resource(void);
void *reset_event_entry_and_get_resource(void);

extern s8 D_8001ED72;
extern s8 D_8001F092;
struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;
void D_800CA0D4(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Choice predicates of TownSceneChoice.predicate, installed by scene data and called by find_first_eligible_entry. */
s32 store_prepared_buffer_if_mode_three(struct TownObjectSet *set, s32 index);
s32 store_selected_buffer_if_mode_five(struct TownObjectSet *set, s32 index);
s32 store_value_pair_if_mode_four(struct TownObjectSet *set, s32 index);
s32 store_value_pair_if_mode_six(struct TownObjectSet *set, s32 index);
/* Choice text selector of TownSceneChoice.text, called by save_context_and_dispatch_entry_type. */
char *select_message_text_by_pad14(struct TownObjectSet *unused_set, s32 unused_1, s32 dialogue_id);
/* Map-exit callback (MapChangeCallback) that change_map stores and calls. */
struct MapRuntimeState;
void advance_dispatch_state_on_request(struct MapRuntimeState *unused_transition, void *unused_map_data);

/* The scene choice table calls the predicate before the selected entry action. */
s32 check_open_end_script_flag(struct TownObjectSet *unused_0, s32 unused_1);
s32 run_event_14(struct TownObjectSet *unused_0, s32 unused_1);
void *invoke_event_state_callback(struct TownObjectSet *unused_0, s32 unused_1, s32 unused_2);
s32 select_indexed_event_value(struct TownObjectSet *unused_0, s32 unused_1, s32 selector);

void clear_sbs10_pad22_and_pad30(struct MapRuntimeState *unused_0, void *unused_1);

s32 check_town_event_flags_clear(s32 grid_y, s32 grid_x);
void dispatch_state_entry_event_8(void);

#endif
