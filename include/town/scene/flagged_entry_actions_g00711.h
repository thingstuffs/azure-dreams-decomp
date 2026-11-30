#ifndef TOWN_SCENE_FLAGGED_ENTRY_ACTIONS_G00711_H
#define TOWN_SCENE_FLAGGED_ENTRY_ACTIONS_G00711_H
/* Process flagged entries and clear scene history. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_80471198. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "script_symbols.h"
#include "shared/town_event_buffer.h"

#include "town/scene/active_object_records_g00710.h"
void func_8001844C(s32 entry_code);
#include "modules/town_ovl_3ef1c8.h"

/* Functions defined in this translation unit. */
void clear_state_history_and_head_indices(void);
#include "town/scene.h"

#endif
