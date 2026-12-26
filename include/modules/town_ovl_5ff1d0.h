#ifndef MODULES_TOWN_OVL_5FF1D0_H
#define MODULES_TOWN_OVL_5FF1D0_H
#include "common.h"

struct SceneObjectSet;
s32 func_80017978(s32 value, s32 data);
s32 func_80018604(void);
s32 func_80017A54(s32 *table, s32 key, s32 index);
s32 *func_80017B0C(s32 *table, s32 *state, s32 key, s32 index);
extern s32 monster_shop_entry_38_override_response;
s32 test_and_set_mama_ret_first(void);
void set_shared_buffer_pointer(void);
s32 process_entry_if_floor_5_reached(struct SceneObjectSet *check_value, s32 check_data);
void start_casino_slot_and_update_flags(void);
void clear_script_flag_sbs07_pad27(void);
s32 *lookup_entry_with_special_override(struct SceneObjectSet *lookup_key, s32 unused, s32 person_id);
s32 process_entry_if_floor_10_reached(struct SceneObjectSet *check_value, s32 check_data);
s32 process_entry_if_floor_20_reached(struct SceneObjectSet *check_value, s32 check_data);

#endif
