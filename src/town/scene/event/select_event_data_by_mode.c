#include "town/scene/event_lookup_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

extern u8 scene_event_data[];
#include "modules/town_ovl_3fe0d0_p00.h"

/* Select fixed data by mode or look up data using the current table index. */
void *select_event_data_by_mode(struct TownObjectSet *unused_set, s32 entry_index, s32 mode)
{
    if (mode == 4) {
        return scene_event_data;
    } else if (mode == 5) {
        return scene_mode_event_data;
    } else {
        return home_saved_entry_event_data_pointers[town_event_state->saved_entry];
    }
}
