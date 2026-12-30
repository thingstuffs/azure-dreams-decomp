#include "shared/town_person_ids.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/state_data.h"
#include "town/scene/library_scene_data.h"

#include "town/data.h"

/* Update the speaker's flags, count a ready response for Mia if her repeat flag is clear, and return the shared
 * response. */
const u8 *select_library_response_counting_mia_ready(SceneObjectSet *set, s32 unused, s32 person_id) {
    update_script_flags_by_key(library_entry_count_response_entries, set, person_id);
    if (person_id == TOWN_PERSON_MIA &&
        resolve_entry_flag(library_entry_count_response_entries, set, TOWN_PERSON_MIA) == 0) {
        town_scene_root->event_data[town_scene_root->entry_index].status.ready_count++;
    }
    return library_shared_response;
}
