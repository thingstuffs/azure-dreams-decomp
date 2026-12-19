#include "script_symbols.h"
#include "common.h"
#include "town/scene/event/position_response_data.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"

/* Selects data based on the 0xFB1 check and forwards it with the caller's parameters. */
void *apply_naoruru_hospital_position(TownObjectSet *callerValue, s32 unused, s32 callerData) {
    void *response;

    set_script_flag_bit(Ft_nyu);
    if (get_script_flag_mask(Fr_hospital_naoruru) == 0) {
        response = apply_entry_position(hospital_naoruru_clear_position, &scene_request_context, callerValue, callerData);
    } else {
        response = apply_entry_position(hospital_naoruru_set_position, &scene_request_context, callerValue, callerData);
    }
    return response;
}
