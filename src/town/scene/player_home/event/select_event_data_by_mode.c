#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "town/scene/event/home_dispatch_data.h"
#include "shared/town_event_state.h"
#include "common.h"
#include "town/scene/event.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Returns fixed event data for Wreath or Weedy, else the entry for the saved entry number. */
void *select_saved_entry_event_data_by_person(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id)
{
    if (person_id == TOWN_PERSON_WREATH) {
        return scene_default_script;
    } else if (person_id == TOWN_PERSON_WEEDY) {
        return scene_mode_event_data;
    } else {
        return home_saved_entry_event_data_pointers[town_event_state->saved_entry];
    }
}
