/* Initialize the global interface and select its byte entry.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/ll34_594800_80016000:80018FB4.
 * Only the strong PD gap is included; complete file edges remain unknown.
 */
#ifndef TOWN_SCENE_INTERFACE_SETUP_G00740_H
#define TOWN_SCENE_INTERFACE_SETUP_G00740_H

#include "common.h"
#include "script_symbols.h"
#include "shared/record_ptrs.h"
#include "town/scene/position_entries.h"

struct TownObjectSet;

#define FIELD(expr, type_ptr, offset) (*(type_ptr)((u8 *)(expr) + (offset)))

extern s32 hospital_random_entry_index;
extern ScenePositionEntry hospital_random_response_entries[];
#include "town/data.h"
#include "shared/town_root.h"
extern s32 func_80018BD0(s32);

/* Functions defined in this translation unit. */
void apply_selected_entry_position(struct TownObjectSet *firstValue, s32 unusedValue, s32 secondValue);
s32 reset_hospital_flags_and_pick_entry(void);

#endif
