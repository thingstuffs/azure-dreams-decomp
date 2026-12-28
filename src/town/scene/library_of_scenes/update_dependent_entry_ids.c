#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"


/* If the checked flag is set, sets both dependent flags, else clears only the first one; then sets the checked flag. */
void update_dependent_script_flags(s16 checked_id, s16 first_id, s16 second_id)
{
    if (get_script_flag_mask(checked_id) != 0) {
        set_script_flag_bit(first_id);
        set_script_flag_bit(second_id);
    } else {
        clear_script_flag_bit(first_id);
    }
    set_script_flag_bit(checked_id);
}
