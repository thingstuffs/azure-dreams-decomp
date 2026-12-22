#include "town/scene/position_entries.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/casino_scene_data.h"


void *resolve_entry_with_override_49(TownObjectSet *context, s32 unused, s32 selection) {
    ScenePositionEntry *entries = casino_room_response_entries;
    void *result = apply_entry_position(entries, casino_room_required_entry_flags, context, selection);

    if (selection == 49 && resolve_entry_flag(entries, context, 49)) {
        return casino_room_selection_49_override_response;
    }
    return result;
}
