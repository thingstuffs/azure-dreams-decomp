#ifndef MODULES_TOWN_OVL_3EF1C8_H
#define MODULES_TOWN_OVL_3EF1C8_H
#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene/grid_entry_query.h"
#include "shared/game_work.h"
#include "shared/record_ptrs.h"
#include "shared/town_event_state.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "town/scene/entry_requests.h"
#include "town/scene/position_entry.h"
#include "town/scene/response_checks.h"

struct TownObjectSet;

extern u8 fur_shop_predicate_pair_ids;
extern s32 fur_shop_first_state_count_response;
extern s32 fur_shop_second_state_count_response;
extern s32 fur_shop_third_state_count_response;
extern s32 fur_shop_predicate_state_count_response;
extern s32 fur_shop_state_count_fallback_response;
extern s32 fur_shop_override_flag_response;
extern s32 fur_shop_count_override_response_entries;
extern s32 scene_override_context;
extern s32 scene_result_fallback;
extern s32 fur_shop_progress_threshold_response_entries;
extern s32 fur_shop_progress_threshold_response;
extern s32 fur_shop_count_threshold_response_entries;
extern s32 fur_shop_count_threshold_response;
extern s32 scene_response_context;
extern s32 fur_shop_entry_flag_interaction_response_entries;
struct InputRecord;
extern struct InputRecord fur_shop_map_change_input;
extern ScenePositionEntry fur_shop_selector_nine_response_entries[];
extern s32 fur_shop_below_threshold_response;
extern s32 fur_shop_selector_one_response;
extern s32 fur_shop_other_selector_response;
extern s32 fur_shop_flagged_selector_response;
extern s32 fur_shop_dialogue_override_entries;
extern s32 fur_shop_dialogue_flag_override_response;
extern s32 fur_shop_threshold_fallback_response_entries;
extern s32 fur_shop_flagged_entry_response;
extern s32 fur_shop_entry_flag_response_entries;
extern s32 fur_shop_entry_flag_clear_response;
extern s8 fur_shop_entry_flag_set_response;
extern s8 fur_shop_latched_below_threshold_response;
extern s8 fur_shop_latched_repeat_response;
extern s32 fur_shop_latched_interaction_response_entries;
extern s8 fur_shop_latched_first_response;
extern s8 fur_shop_latched_entry_flag_set_response;
extern s32 progress_entry_reset_word;
extern s32 fur_shop_flag_override_response_entries;
extern s32 fur_shop_unflagged_override_response;
extern s32 fur_shop_fur_love_response_entries;
extern s32 fur_shop_non_love_mode_response;
extern s32 accepted_progress_interaction_data;
extern s32 follow_up_progress_interaction_data;
extern s16 progress_choice_reset_flag;
extern s32 initial_progress_choice_data;
extern s32 ready_progress_choice_data;
extern s32 selected_progress_choice_data;
s32 func_8001A510(s32 code);
void func_8001A418(s32 code);
void func_8001A490(s32 code);
s32 func_8001A7F8(void);
s32 func_80019A04(void *table, s32 key, s32 context);
s32 *func_80019ABC(void *table, void *state, s32 key, s32 context);
s32 func_80019880(void);
/* Placed copy of check_callback_record_bytes. */
s32 func_800196F4(s32 expected_second, s32 expected_first);
void func_80018F74(s32 value0, s32 value1, s32 value2, s32 value3);
/* Placed copy of find_entry_index_by_grid_bytes. */
s32 func_8001979C(s32 match_byte_1, s32 match_byte_0);
void func_800187AC(void);
s32 func_80019814(void *object, s32 index);
#include "town/scene.h"
void *select_response_with_count_override(struct TownObjectSet *set, s32 check_value, s32 selector);
void *select_lookup_with_progress_threshold(struct TownObjectSet *set, s32 check_value, s32 selector);
void *select_lookup_with_count_threshold(struct TownObjectSet *set, s32 check_value, s32 selector);
void invoke_handler_with_code_7_a_0(void);
s32 check_progress_interaction_accepted(void);
void *select_interaction_result_with_refresh(struct TownObjectSet *set, s32 check_value, s32 selector);
void invoke_handler_with_code_7_a_1(void);
void invoke_alternate_handler_with_code_7_a_1(void);
#include "town/scene/record_services.h"

void invoke_handler_with_code_47_d(void);
s32 *select_response_by_selector_and_flags(struct TownObjectSet *set, s32 check_value, s32 selector);
#include "town/scene/dialogue.h"
void *select_lookup_or_threshold_fallback(struct TownObjectSet *set, s32 check_value, s32 lookup_value);
void *select_object_response_by_status(struct TownObjectSet *set, s32 check_mode, s32 selection);
s8 *get_progress_byte_pointer(void);
void *select_one_time_interaction_response(struct TownObjectSet *set, s32 check_value, s32 selection);
void *select_event_response_with_flag_overrides(struct TownObjectSet *set, s32 check_value, s32 selector);
void *select_mode_nine_lookup(struct TownObjectSet *set, s32 check_value, s32 selector);
s32 check_ready_or_run_followup(void);
void mark_progress_state_ready(void);
s32 install_progress_interaction_once(struct TownObjectSet *set, s32 index);
s32 install_progress_interaction_or_apply(struct TownObjectSet *set, s32 index);
void *lookup_entry_with_fallback_e(struct TownObjectSet *object, s32 check_value, s32 selector);
void apply_takoyaki_reward_entry(struct TownObjectSet *handler_id, s32 handler_arg);
void invoke_handler_with_code_780(void);
void invoke_alternate_handler_with_code_780(void);


void set_fur_love_flag(void);
void invoke_alternate_handler_with_code_79_e(void);
void invoke_handler_with_code_79_e(void);
void prepare_progress_choice_table(void);
void *select_choice_data_by_kind(s32 unused0, s32 unused1, s32 dataKind);
void invoke_handler_with_code_798(void);
void invoke_handler_with_code_799(void);
void set_fur_kenkatyu_flag(void);
void clear_fur_kenkatyu_flag(void);
#include "town/scene/fixed_position.h"
s32 start_callback_with_fixed_parameters(void);
/* Incomplete inherited argument-list evidence; retain the caller register passthrough. */

#endif
