#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/mode_data.h"


/* Returns the selected table value for mode 1, or delegates the lookup for other modes. */
void *lookup_selected_value_by_mode(SceneObjectSet *lookupInput, s32 unused, s32 person_id) {
    void *result;

    if (person_id != TOWN_PERSON_PLAYER) {
        result = apply_entry_position(scene_mode_lookup_response_entries, scene_mode_lookup_required_flags, lookupInput, person_id);
    } else {
        result = choice_mode_response_pointers[scene_choice_index];
    }
    return result;
}
