#include "town/player/state.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"
#include "town/scene/state_data.h"

/* Invoke operation 0x514 and set the current entry counter to two. */
void run_scene_operation_514(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    set_script_flag_bit(F_sbs07_pad29);
    ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].counter = 2;
}
