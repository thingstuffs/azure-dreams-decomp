#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"


// Returns the applied entry position result while F_oyako_genka is set, or zero otherwise.
void *select_response_if_oyako_genka(SceneObjectSet *firstInput, s32 unusedInput, s32 secondInput) {
    void *result;

    if (get_script_flag_mask(F_oyako_genka) != 0) {
        result = update_entry_flags_and_get_response(&cherrl_house_oyako_genka_response_entries, scene_state_required_flags, firstInput, secondInput);
    } else {
        result = 0;
    }
    return result;
}
