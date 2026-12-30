#ifndef TOWN_SCENE_GENERAL_STORE_FURNITURE_PURCHASES_AND_REMOVAL_H
#define TOWN_SCENE_GENERAL_STORE_FURNITURE_PURCHASES_AND_REMOVAL_H
/* Mark selected furniture as bought or clear the goods history for Remove All Furniture. */

#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "script_symbols.h"
#include "shared/town_event_buffer.h"

#include "town/scene/active_object_records_g00710.h"
void func_8001844C(s32 entry_code);
#include "modules/town_ovl_3ef1c8.h"

void clear_state_history_and_head_indices(void);
#include "town/scene.h"

#endif
