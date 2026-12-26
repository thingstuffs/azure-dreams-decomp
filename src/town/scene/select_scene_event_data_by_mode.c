#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene.h"

/* Like select_record_by_mode, this reads only the third argument. */

#include "modules/town_ovl_3fe0d0_p00.h"

/* Returns scene_event_data for selector four or scene_mode_event_data for all other selectors. */
u8 *select_scene_event_data_by_mode(struct SceneObjectSet *unused_set, s32 entry_index, s32 person_id) {
    if (person_id == TOWN_PERSON_WREATH) {
        return scene_event_data;
    }
    return scene_mode_event_data;
}
