#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/state_data.h"
#include "town/scene.h"

/* Call set_indexed_entry_flag when the current entry byte is at least two, then clear it and return success. */
s32 consume_ready_entry(TownObjectSet *first_input, s32 second_input)
{
    TownResourceContext *state_before;
    TownResourceContext *state_after;

    state_before = town_scene_root;
    if (((TownEntryStatus *)state_before->event_data)[state_before->entry_index].ready_count < 2U) {
        return 0;
    }
    set_indexed_entry_flag(first_input, second_input);
    state_after = town_scene_root;
    ((TownEntryStatus *)state_after->event_data)[state_after->entry_index].ready_count = 0;
    return 1;
}
