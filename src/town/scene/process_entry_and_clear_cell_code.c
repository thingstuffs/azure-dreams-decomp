#include "common.h"
#include "town/scene/mode_data.h"
#include "town/scene.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/state_data.h"

/* Publishes the selected entry byte and clears it if process_checked_entry returns nonzero. */
s32 process_entry_and_clear_cell_code(TownObjectSet *context, s32 entry_index) {
    s32 handlerResult;

    scene_cell_dispatch_code = ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state;
    handlerResult = process_checked_entry(context, entry_index);
    if (handlerResult != 0) {
        ((TownEntryStatus *)town_scene_root->event_data)[town_scene_root->entry_index].state = 0;
    }
    return handlerResult;
}
