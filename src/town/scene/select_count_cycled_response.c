#include "modules/town_ovl_64f118.h"
#include "town/player.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/*
 * Selects one of four eight-byte flag records using the signed remainder of func_80017434 divided
 * by four, then forwards it with pop_house_entry_required_flags and the supplied values.
 */
void *select_count_cycled_response(SceneObjectSet *forwardedValue, s32 unused, s32 forwardedData) {
    s32 selectionValue;

    selectionValue = get_deepest_floor();
    return apply_entry_position(((selectionValue - ((selectionValue / 4) * 4)) * 8) + pop_house_cycled_position_entries, pop_house_entry_required_flags,
        forwardedValue, forwardedData);
}
