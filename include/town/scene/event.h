#ifndef TOWN_SCENE_EVENT_H
#define TOWN_SCENE_EVENT_H

#include "common.h"

struct TownObjectSet;

s32 get_script_flag_tt_pad81(void);
s32 get_script_flag_sbs14_pad22(void);
s32 get_script_flag_sbs20_pad07(void);
s32 invoke_callback_event_11(void);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
u8 *select_event_data_table(s32 unused, s32 selector);

void initialize_active_event_data(void);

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

#endif
