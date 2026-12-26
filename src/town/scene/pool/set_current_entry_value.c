#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"


/* Store the value in the first word of the current state entry. A pool script passes the place in itself where it
 * goes on at the next visit, and there it passes zero; restore_pending_town_event takes the value. */
void set_current_entry_value(s32 value, s32 unused_1, s32 unused_2, s32 unused_3) {
    TownResourceContext *root = town_scene_root;

    root->event_data[root->entry_index].progress.value = value;
}
