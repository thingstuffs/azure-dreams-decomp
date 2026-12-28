#include "modules/town_ovl_64f118.h"
#include "town/player.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/* Returns the pop house response for the speaker, from one of four groups chosen by the deepest floor modulo four. */
void *select_pop_house_response_by_floor_cycle(SceneObjectSet *forwardedValue, s32 unused, s32 forwardedData) {
    s32 selectionValue;

    selectionValue = get_deepest_floor();
    return update_entry_flags_and_get_response(((selectionValue - ((selectionValue / 4) * 4)) * 8) + pop_house_cycled_position_entries, pop_house_entry_required_flags,
        forwardedValue, forwardedData);
}
