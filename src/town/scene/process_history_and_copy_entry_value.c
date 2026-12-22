#include "town/scene/history.h"
#include "town/scene/event.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags/call_reset_dispatch_state_flags_g01229.h"

#include "town/scene.h"
#include "town/data.h"

/* Call process_history_entries_by_mode, then copy the table entry selected by the current index. */
void process_history_and_copy_entry_value(void)
{
    process_history_entries_by_mode();
    history_active_sets[0] = history_entry_set_values[town_scene_root->entry_index];
}
