#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

extern u8 scene_event_data[];
#include "town/data.h"
extern u8 D_8002576F[];

/* Select data by mode, calling advance_event_dispatch_state for modes other than four and five. */
void *select_event_data_unless_mode_four(struct TownObjectSet *entry, s32 entry_index, s32 mode) {
    u8 *selected_data;

    if (mode == 5) {
        selected_data = scene_mode_event_data;
        return selected_data;
    }
    if (mode != 4) {
        advance_event_dispatch_state();
        selected_data = D_8002576F;
    } else {
        selected_data = scene_event_data;
    }
    return selected_data;
}
