#include "town/scene/record_queries.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "shared/town_event_state.h"
#include "town/scene.h"








#include "shared/object_node.h"

/* Returns the entry index for a key, asserting at main.c line 54 if absent. */
s32 find_event_entry_or_assert(s32 (*entries)[7], s32 target_key)
{
    s32 entry_index;

    for (entry_index = 0; entries[entry_index][2] != 0; entry_index++) {
        if (entries[entry_index][0] == target_key) {
            break;
        }
    }
    if (entries[entry_index][2] == 0) {
        town_scene_root->services->assert_printf(main_assert_format, main_source_file_name, 0x36);
        town_scene_root->services->assert_exit(1);
    }
    return entry_index;
}
