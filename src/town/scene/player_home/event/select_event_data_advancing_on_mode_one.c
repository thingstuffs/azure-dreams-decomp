#include "shared/town_person_ids.h"
#include "town/scene/event_lookup_data.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/event.h"

#include "modules/town_ovl_3fe0d0_p00.h"

/* Return the speaker's fixed response; for the player, also advance the event dispatch. */
void *select_event_data_and_advance_for_player(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    if (person_id == TOWN_PERSON_PLAYER) {
        advance_event_dispatch_state();
        return home_mode_one_event_response;
    } else if (person_id == TOWN_PERSON_WREATH) {
        return scene_default_script;
    } else {
        return scene_mode_event_data;
    }
}
