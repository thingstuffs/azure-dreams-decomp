#include "modules/town_ovl_64f118.h"
#include "town/player.h"
#include "town/scene/motion.h"
#include "town/scene.h"

/*
 * Selects one of four eight-byte flag records using the signed remainder of func_80017434 divided
 * by four, then forwards it with pop_house_entry_required_flags and the supplied values.
 */
void *select_count_cycled_response(TownObjectSet *forwardedValue, s32 unused, s32 forwardedData) {
    s32 biasedSelectionValue;
    s32 selectionValue;

    selectionValue = get_town_state_count();
    biasedSelectionValue = selectionValue;
    return apply_entry_position(((selectionValue - ((biasedSelectionValue / 4) * 4)) * 8) + pop_house_cycled_position_entries, pop_house_entry_required_flags,
        forwardedValue, forwardedData);
}
