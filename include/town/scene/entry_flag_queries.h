#ifndef INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H
#define INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H

#include "common.h"

struct TownObjectSet;

struct ScriptContext;
struct ScriptEntry8;

/* find_eligible_entry skips the choice when its predicate returns nonzero. */
s32 has_fixed_town_pair_entry(struct TownObjectSet *unused_0, s32 unused_1);
s32 read_current_state_value(struct TownObjectSet *unused_0, s32 unused_1);

s32 set_entry_flag_if_viv_theater_ok(struct TownObjectSet *set, s32 entry_index);
s32 set_sbs24_pad04_if_ready(void);
s32 set_taiin_if_ready(void);

extern u16 scene_entry_first_value_flag_alias[];
extern u8 hal_house_slot_override_response[9];
extern u8 hal_house_slot_pad19_override_response[9];
extern u8 hal_house_record_7_override_response[9];
extern u8 grandpa_variant_45_pad03_clear_response[];
extern char bar_casino_build_response_text[];
extern char bar_state_flags_selector_18_message[];
extern char bar_status_flags_selector_18_message[];
extern u8 D_00000DC4[];
extern u8 D_00000F48[];
extern u8 carpenter_action_flag_response[];
extern u8 town_map_selfi_kenka_override_response[];
extern u8 D_80700714[];
struct InputRecord;

extern u8 grandpa_house_required_entry_flags[];

#endif
