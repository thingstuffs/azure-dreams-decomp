#include "common.h"
#include "town/scene/script_hooks.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"


/* Keeps a place in the pool script in the saved entry of the pool scene. A pool script passes the place in itself where it
 * goes on at the next visit, and there it passes zero; restore_pending_town_event takes the place. */
void set_current_entry_value(u8 *place) {
    TownResourceContext *root = town_scene_root;

    root->event_data[root->entry_index].pending_script = place;
}
