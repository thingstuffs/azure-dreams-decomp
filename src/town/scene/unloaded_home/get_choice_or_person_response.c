#include "shared/town_person_ids.h"
#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"
#include "town/scene/motion.h"
#include "town/scene/mode_data.h"
#include "town/scene/position_entries.h"

/* Returns the speaker's response: the player's follows scene_choice_index, anyone else's comes from the lookup
 * table. */
u8 *get_choice_or_person_response(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *result;

    if (person_id != TOWN_PERSON_PLAYER) {
        result = update_entry_flags_and_get_response(scene_mode_lookup_response_entries,
                                                     scene_mode_lookup_required_flags, set, person_id);
    } else {
        result = choice_mode_response_pointers[scene_choice_index];
    }
    return result;
}
