#include "town/scene/event_lookup_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

extern u8 scene_event_data[];
#include "modules/town_ovl_3fe0d0_p00.h"

/* Select data by mode, calling advance_event_dispatch_state for mode one. */
void *select_event_data_advancing_on_mode_one(struct TownObjectSet *unused_set, s32 entry_index, s32 mode) {
    if (mode == 1) {
        advance_event_dispatch_state();
        return home_mode_one_event_response;
    } else if (mode == 4) {
        return scene_event_data;
    } else {
        return scene_mode_event_data;
    }
}
