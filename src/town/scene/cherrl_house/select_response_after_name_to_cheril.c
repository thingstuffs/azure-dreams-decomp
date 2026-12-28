#include "town/scene/event_lookup_data.h"
#include "script_symbols.h"
#include "common.h"
#include "town/scene/state_data.h"
#include "town/scene/event.h"
#include "town/player/state.h"
#include "town/scene/motion.h"
#include "town/scene.h"
#include "town/scene/event/cherrl_entry_positions.h"


/* Sets F_s24_door_open and applies the entry position if either response flag is set. */
void *select_cherrl_house_response_and_open_door(SceneObjectSet *primary_input, s32 unused, s32 secondary_input)
{
    set_script_flag_bit(F_s24_door_open);
    if ((get_script_flag_mask(Ft_name_to_cheril) == 0) &&
        (get_script_flag_mask(F_cheriru_first_nadia2) == 0)) {
        return 0;
    }
    return update_entry_flags_and_get_response(&cherrl_house_name_response_entries, scene_state_required_flags, primary_input, secondary_input);
}
