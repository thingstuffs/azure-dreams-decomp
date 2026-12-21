#ifndef INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H
#define INCLUDE_TOWN_SCENE_ENTRY_FLAG_QUERIES_H

#include "common.h"

struct TownObjectSet;

struct ScriptContext;
struct ScriptEntry8;

/* find_eligible_entry skips the choice when its predicate returns nonzero. */
s32 has_fixed_town_pair_entry(struct TownObjectSet *unused_0, s32 unused_1);
s32 read_current_state_value(struct TownObjectSet *unused_0, s32 unused_1);

s32 set_entry_flag_if_viv_theater_ok(struct TownObjectSet *target, s32 value);
s32 set_sbs24_pad04_if_ready(void);
s32 set_taiin_if_ready(void);

extern u16 scene_entry_first_value_flag_alias[];
extern u8 D_80018CC0[9];
extern u8 D_80018D9F[9];
extern u8 D_80018E42[9];
extern u8 D_8001A212[];
extern char D_8001BF7C[];
extern char bar_casino_build_response_text[];
extern char D_80021EE4[];
extern char D_80022694[];
extern u8 D_00000DC4[];
extern u8 D_00000F48[];
extern u8 D_8001897D[];
extern u8 town_map_selfi_kenka_override_response[];
extern u8 D_80700714[];
struct InputRecord;

extern u8 grandpa_house_required_entry_flags[];

#endif
