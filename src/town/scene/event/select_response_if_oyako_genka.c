#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene.h"

extern ScenePositionEntry cherrl_house_oyako_genka_response_entries;

// Returns the applied entry position result while F_oyako_genka is set, or zero otherwise.
s32 select_response_if_oyako_genka(TownObjectSet *firstInput, s32 unusedInput, s32 secondInput) {
    s32 result;

    if (get_script_flag_mask(F_oyako_genka) != 0) {
        result = apply_entry_position(&cherrl_house_oyako_genka_response_entries, &scene_state_dispatch_context, firstInput, secondInput);
    } else {
        result = 0;
    }
    return result;
}
