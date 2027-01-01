#ifndef INCLUDE_TOWN_SCENE_ENTRY_REQUESTS_H
#define INCLUDE_TOWN_SCENE_ENTRY_REQUESTS_H

#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene/object.h"

struct SceneObjectSet;

s32 process_current_cell_and_clear(struct SceneObjectSet *set, s32 entry_index);
s32 apply_choice_or_reserve_sequence(struct SceneObjectSet *set, s32 entry_index);
s32 apply_flagged_choice_reserve_unless_pad20(struct SceneObjectSet *set, s32 entry_index);
s32 forward_choice_flag_if_entry_flagged_general_store_e(struct SceneObjectSet *set, s32 entry_index);
u8 *select_hospital_response_by_naoruru_flag(struct SceneObjectSet *set, s32 unused, s32 person_id);
u8 *set_entry_flag_and_get_response(struct SceneObjectSet *set, s32 entry_index);
s32 process_entry_unless_sbs22_pad28(struct SceneObjectSet *set, s32 entry_index);
s32 apply_choice_or_mark_by_sbs22_pad28(struct SceneObjectSet *set, s32 entry_index);
s32 pass_entry_unless_pad29_set(struct SceneObjectSet *set, s32 entry_index);
s32 pass_entry_unless_pad28_set(struct SceneObjectSet *set, s32 entry_index);
s32 pass_entry_if_pad28_or_pad29(struct SceneObjectSet *set, s32 entry_index);
s32 forward_choice_flag_if_entry_flagged_general_store(struct SceneObjectSet *set, s32 entry_index);
s32 process_entry_if_sbs22_pad29(struct SceneObjectSet *set, s32 entryIndex);
u8 *get_gym_fixed_entry_record(void);
s32 apply_choice_with_sbs22_pad28_29_bypass(struct SceneObjectSet *set, s32 entry_index);
s32 run_sbs22_pad28_hooks_or_mark_choice(SceneObjectSet *set, s32 entry_index);
s32 snap_player_beside_actor(void);
void remove_carried_item_and_compact_list(s32 slotIndex);
s32 record_checked_entry_result(struct SceneObjectSet *set, s32 entry_index);
void set_indexed_choice_flag_b(struct SceneObjectSet *set, s32 entry_index);

s32 process_entry_set_pad36_on_failure(struct SceneObjectSet *set, s32 entry_index);

u8 *get_second_weapon_shop_followup_script(void);
u8 *get_shared_scene_result(void);
u8 *select_response_with_aunt_and_uncle_overrides(struct SceneObjectSet *set, s32 unused, s32 person_id);
s32 forward_unblocked_choice_g(struct SceneObjectSet *set, s32 entry_index);
u8 *apply_scene_record_value(struct SceneObjectSet *set, s32 unused, s32 lookup_key);
void sell_selected_weapon_shop_items(void);
s32 forward_choice_flag_if_entry_flagged_weapon_shop_b(struct SceneObjectSet *set, s32 entry_index);
s32 forward_choice_flag_if_entry_flagged_weapon_shop_c(struct SceneObjectSet *set, s32 entry_index);
s32 forward_choice_flag_if_entry_flagged_weapon_shop_d(struct SceneObjectSet *set, s32 entry_index);
s32 forward_unblocked_choice_k(struct SceneObjectSet *set, s32 entry_index);
s32 apply_flagged_choice_after_library_step(struct SceneObjectSet *set, s32 entry_index);
void store_scene_value_pair(struct SceneObjectSet *set, s32 choice_index);
s32 store_pair_and_process_entry(struct SceneObjectSet *row, s32 entry_index);

s32 store_pair_and_test_entry_flags(struct SceneObjectSet *set, s32 entry_index);

u8 *select_race_track_response(struct SceneObjectSet *set, s32 unused, s32 person_id);

void remove_carried_item_and_compact_list_b(s32 slot_index);

s32 are_all_script_flags_set(s16 *flag_ids);

/* Set the current town scene entry state byte to 3. */
void set_selected_entry_state_3(void);

extern u8 race_track_entry_50_override_response[];
extern u8 race_track_entry_21_override_response[];
extern u8 grandpa_house_kind_46_override_response[];
extern ScenePositionEntry scene_operation_5be_entries[];
void request_home_bath_rescan(void);

/* request_vivian_outing_rescan.c */
void request_vivian_outing_rescan(void);

#endif
