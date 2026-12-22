#include "town/data.h"
#include "town/scene/position_entries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/flags.h"
#include "town/scene/motion.h"
#include "town/scene/gym_scene_data.h"


/* Resolve the scene entry, using its alternate text when its flag is set. */
char *resolve_scene_entry_text(TownObjectSet *context, s32 unused, s32 selection)
{
    char *result;
    ScenePositionEntry *entries = gym_entry_response_entries;

    result = apply_entry_position(entries, gym_required_entry_flags, context, selection);
    if (resolve_entry_flag(entries, context, selection)) {
        switch (selection) {
        case 52:
            return gym_selection_52_override_response;
        case 41:
        case 42:
            return gym_selection_41_42_override_response;
        case 16:
            return gym_selection_16_override_response;
        case 45:
            return gym_selection_45_override_response;
        case 69:
            return gym_selection_69_override_response;
        }
    }
    return result;
}
