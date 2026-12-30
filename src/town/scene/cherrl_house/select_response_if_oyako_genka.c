#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/position_entries.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene.h"
#include "town/scene/event_lookup_data.h"

// If F_oyako_genka is set, update the entry flags and return the selected Cherrl house response. Otherwise return zero.
u8 *select_response_if_oyako_genka(SceneObjectSet *set, s32 unusedInput, s32 person_id) {
    void *result;

    if (get_script_flag_mask(F_oyako_genka) != 0) {
        result = update_entry_flags_and_get_response(cherrl_house_oyako_genka_response_entries,
                                                     scene_state_required_flags, set, person_id);
    } else {
        result = NULL;
    }
    return result;
}
