#include "shared/town_person_ids.h"
#include "town/data.h"
#include "town/scene/position_entries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/gym_scene_data.h"


/* Look up the gym response. On repeats, substitute alternate text for IDs 16, 41, 42, 45, 52 and 69. */
u8 *resolve_scene_entry_text(SceneObjectSet *set, s32 unused, s32 person_id)
{
    u8 *result;
    ScenePositionEntry *entries = gym_entry_response_entries;

    result = update_entry_flags_and_get_response(entries, gym_required_entry_flags, set, person_id);
    if (resolve_entry_flag(entries, set, person_id)) {
        switch (person_id) {
        case TOWN_PERSON_HUNTER_52:
            return gym_selection_52_override_response;
        case TOWN_PERSON_BIG_BROTHER_KM:
        case TOWN_PERSON_LITTLE_BROTHER_KM:
            return gym_selection_41_42_override_response;
        case TOWN_PERSON_BARRY:
            return gym_selection_16_override_response;
        case TOWN_PERSON_AUNT:
            return gym_selection_45_override_response;
        case TOWN_PERSON_MAN:
            return gym_selection_69_override_response;
        }
    }
    return result;
}
