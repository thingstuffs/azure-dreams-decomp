/* Hospital: picks one of three response groups at random and clears two flags; select_hospital_response_by_random_index answers
 * from that group later. */
#ifndef TOWN_SCENE_HOSPITAL_RANDOM_RESPONSE_GROUPS_H
#define TOWN_SCENE_HOSPITAL_RANDOM_RESPONSE_GROUPS_H

#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "town/scene/position_entries.h"

struct SceneObjectSet;


extern s32 hospital_random_entry_index;
extern ScenePositionEntry hospital_random_response_entries[];
#include "town/data.h"
#include "shared/town_root.h"
extern s32 func_80018BD0(s32);

u8 *select_hospital_response_by_random_index(struct SceneObjectSet *set, s32 unusedValue, s32 person_id);
s32 reset_hospital_flags_and_pick_entry(void);

#endif
