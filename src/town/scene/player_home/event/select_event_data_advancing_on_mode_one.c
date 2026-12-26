#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Select data by mode, calling advance_event_dispatch_state for mode one. */
void *select_event_data_advancing_on_mode_one(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    if (person_id == TOWN_PERSON_PLAYER) {
        advance_event_dispatch_state();
        return home_mode_one_event_response;
    } else if (person_id == TOWN_PERSON_WREATH) {
        return scene_event_data;
    } else {
        return scene_mode_event_data;
    }
}
