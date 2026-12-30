#include "script_symbols.h"
#include "common.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"

/* Returns Cherrl's hospital response for the person, from the table that F_chriru_hospital_trg chooses; the middle
 * argument is not used. */
u8 *select_cherrl_hospital_response(SceneObjectSet *set, s32 unusedValue, s32 person_id) {

    void *response;

    if (get_script_flag_mask(F_chriru_hospital_trg) != 0) {
        response = update_entry_flags_and_get_response(hospital_cherrl_trigger_set_position,
                                                       hospital_position_required_flags, set, person_id);
    } else {
        response = update_entry_flags_and_get_response(hospital_cherrl_trigger_clear_position,
                                                       hospital_position_required_flags, set, person_id);
    }
    return response;
}
