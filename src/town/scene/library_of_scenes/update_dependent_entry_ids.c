#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"


/* Updates two dependent IDs according to the checked ID's status, then updates the checked ID. */
void update_dependent_entry_ids(s16 checked_id, s16 first_id, s16 second_id)
{
    if (get_script_flag_mask(checked_id) != 0) {
        set_script_flag_bit(first_id);
        set_script_flag_bit(second_id);
    } else {
        clear_script_flag_bit(first_id);
    }
    set_script_flag_bit(checked_id);
}
