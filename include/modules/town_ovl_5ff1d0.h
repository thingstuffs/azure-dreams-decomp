#ifndef MODULES_TOWN_OVL_5FF1D0_H
#define MODULES_TOWN_OVL_5FF1D0_H
#include "common.h"

struct SceneObjectSet;
extern u8 monster_shop_entry_38_override_response[];
s32 test_and_set_mama_ret_first(void);
void set_shared_buffer_pointer(void);
s32 process_entry_if_floor_5_reached(struct SceneObjectSet *set, s32 entry_index);
void start_casino_slot_and_update_flags(void);
void clear_script_flag_sbs07_pad27(void);
u8 *select_response_with_master_override(struct SceneObjectSet *set, s32 unused, s32 person_id);
s32 process_entry_if_floor_10_reached(struct SceneObjectSet *set, s32 entry_index);
s32 process_entry_if_floor_20_reached(struct SceneObjectSet *set, s32 entry_index);

#endif
