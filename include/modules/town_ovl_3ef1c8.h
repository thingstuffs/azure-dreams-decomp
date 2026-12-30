#ifndef MODULES_TOWN_OVL_3EF1C8_H
#define MODULES_TOWN_OVL_3EF1C8_H
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/game_work.h"
#include "shared/record_ptrs.h"
#include "shared/town_event_state.h"
#include "shared/town_pointees.h"
#include "shared/town_root.h"
#include "town/scene/entry_requests.h"
#include "town/scene/position_entry.h"
#include "town/scene/response_checks.h"

struct SceneObjectSet;

extern u8 fur_shop_predicate_pair_ids[]; /* a 0 ends the list */
extern u8 fur_shop_first_depth_response[];
extern u8 fur_shop_second_depth_response[];
extern u8 fur_shop_third_depth_response[];
extern u8 fur_shop_fourth_depth_response[];
extern u8 fur_shop_depth_fallback_response[];
extern u8 fur_shop_override_flag_response[];
extern ScenePositionEntry fur_shop_depth_override_response_entries[];
extern s16 fur_shop_override_required_flags[];
extern u8 scene_result_fallback[];
extern ScenePositionEntry fur_shop_progress_threshold_response_entries[];
extern u8 fur_shop_progress_threshold_response[];
extern ScenePositionEntry fur_shop_depth_ten_response_entries[];
extern u8 fur_shop_depth_ten_response[];
extern s16 fur_shop_response_required_flags[];
extern ScenePositionEntry fur_shop_entry_flag_interaction_response_entries[];
struct InputRecord;
extern struct InputRecord fur_shop_exit_map_change_input;
extern ScenePositionEntry fur_shop_selector_nine_response_entries[];
extern u8 fur_shop_below_threshold_response[];
extern u8 fur_shop_selector_one_response[];
extern u8 fur_shop_other_selector_response[];
extern u8 fur_shop_flagged_selector_response[];
extern ScenePositionEntry fur_shop_dialogue_override_entries[];
extern u8 fur_shop_dialogue_flag_override_response[];
extern ScenePositionEntry fur_shop_threshold_fallback_response_entries[];
extern u8 fur_shop_flagged_entry_response[];
extern ScenePositionEntry fur_shop_entry_flag_response_entries[];
extern u8 fur_shop_entry_flag_clear_response[];
extern u8 fur_shop_entry_flag_set_response[];
extern u8 fur_shop_latched_below_threshold_response[];
extern u8 fur_shop_latched_repeat_response[];
extern ScenePositionEntry fur_shop_latched_interaction_response_entries[];
extern u8 fur_shop_latched_first_response[];
extern u8 fur_shop_latched_entry_flag_set_response[];
extern s32 fur_shop_first_response_used;
extern ScenePositionEntry fur_shop_flag_override_response_entries[];
extern u8 fur_shop_unflagged_override_response[];
extern ScenePositionEntry fur_shop_fur_love_response_entries[];
extern u8 fur_shop_other_person_response[];
extern TownSpawnEntry accepted_progress_spawn_entries[];
extern TownSpawnEntry follow_up_progress_spawn_entries[];
extern s16 progress_choice_reset_flag;
extern struct SceneObjectSet general_store_initial_object_sets[];
extern struct SceneObjectSet general_store_ready_object_sets[];
extern struct SceneObjectSet *general_store_active_sets;
s32 func_8001A510(s32 code);
void func_8001A418(s32 code);
void func_8001A490(s32 code);
s32 func_8001A7F8(void);
s32 func_80019A04(void *table, s32 key, s32 context);
s32 *func_80019ABC(void *table, void *state, s32 key, s32 context);
s32 func_80019880(void);
/* Placed copy of is_held_item. */
s32 func_800196F4(s32 expected_second, s32 expected_first);
void func_80018F74(s32 value0, s32 value1, s32 value2, s32 value3);
/* Placed copy of find_carried_item_index. */
s32 func_8001979C(s32 match_byte_1, s32 match_byte_0);
void func_800187AC(void);
s32 func_80019814(void *object, s32 index);
#include "town/scene.h"
u8 *select_fur_shop_response_with_floor_override(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *select_lookup_with_progress_threshold(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *select_fur_shop_response_by_floor_ten(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
void clear_script_flag_sbs22_pad36(void);
s32 has_held_or_carried_octopus_dumplings(void);
u8 *select_interaction_result_with_refresh(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
void set_script_flag_sbs22_pad37(void);
void clear_script_flag_sbs22_pad37(void);
#include "town/scene/record_services.h"

void set_script_flag_sbs04_pad07(void);
u8 *select_response_by_selector_and_flags(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
#include "town/scene/dialogue.h"
u8 *select_lookup_or_threshold_fallback(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *select_object_response_by_status(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *get_fur_shop_flag_set_response(void);
u8 *select_one_time_interaction_response(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *select_event_response_with_flag_overrides(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
u8 *select_fur_love_response_for_fur(struct SceneObjectSet *set, s32 entry_index, s32 person_id);
void mark_progress_state_ready(void);
s32 install_progress_interaction_once(struct SceneObjectSet *set, s32 index);
s32 install_progress_interaction_or_apply(struct SceneObjectSet *set, s32 index);
u8 *select_fur_shop_response_with_floor_override_e(struct SceneObjectSet *object, s32 check_value, s32 selector);
s32 apply_takoyaki_reward_entry(struct SceneObjectSet *set, s32 entry_index);
void set_script_flag_sbs22_pad04(void);
void clear_script_flag_sbs22_pad04(void);

void set_script_flag_fur_love(void);
void clear_script_flag_sbs22_pad34(void);
void set_script_flag_sbs22_pad34(void);
void prepare_progress_choice_table(void);
u8 *select_choice_data_by_kind(s32 unused0, s32 unused1, s32 person_id);
void set_script_flag_sbs22_pad28(void);
void set_script_flag_sbs22_pad29(void);
void set_script_flag_fur_kenkatyu(void);
void clear_script_flag_fur_kenkatyu(void);
#include "town/scene/fixed_position.h"
#include "town/map/variant_data.h"
s32 load_scene_sound_sequence_26(void);

#endif
