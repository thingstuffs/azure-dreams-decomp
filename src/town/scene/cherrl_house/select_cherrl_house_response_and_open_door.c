#include "town/scene/event_lookup_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/event/cherrl_entry_positions.h"
#include "town/scene/position_entries.h"

/* Always set F_s24_door_open. If either Ft_name_to_cheril or F_cheriru_first_nadia2 is set, update the entry flags
 * and return the selected response, otherwise return zero. */
u8 *select_cherrl_house_response_and_open_door(SceneObjectSet *set, s32 unused, s32 person_id) {
    set_script_flag_bit(F_s24_door_open);
    if ((get_script_flag_mask(Ft_name_to_cheril) == 0) &&
        (get_script_flag_mask(F_cheriru_first_nadia2) == 0)) {
        return NULL;
    }
    return update_entry_flags_and_get_response(cherrl_house_name_response_entries, scene_state_required_flags, set,
                                               person_id);
}
