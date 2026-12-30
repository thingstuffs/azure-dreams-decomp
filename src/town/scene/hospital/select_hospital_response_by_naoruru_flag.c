#include "script_symbols.h"
#include "common.h"
#include "town/scene/event/position_response_data.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"

/* Set Ft_nyu, then return the response for the naoruru hospital entries that flag Fr_hospital_naoruru selects. */
u8 *select_hospital_response_by_naoruru_flag(SceneObjectSet *set, s32 unused, s32 person_id) {
    void *response;

    set_script_flag_bit(Ft_nyu);
    if (get_script_flag_mask(Fr_hospital_naoruru) == 0) {
        response = update_entry_flags_and_get_response(hospital_naoruru_clear_position,
                                                       hospital_position_required_flags, set, person_id);
    } else {
        response = update_entry_flags_and_get_response(hospital_naoruru_set_position, hospital_position_required_flags,
                                                       set, person_id);
    }
    return response;
}
