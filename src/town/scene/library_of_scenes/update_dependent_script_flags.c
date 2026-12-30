#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"


/* If the checked flag is set, sets both dependent flags, else clears only the first one; then sets the checked flag. */
void update_dependent_script_flags(s16 source_flag, s16 repeat_flag, s16 target_flag)
{
    if (get_script_flag_mask(source_flag) != 0) {
        set_script_flag_bit(repeat_flag);
        set_script_flag_bit(target_flag);
    } else {
        clear_script_flag_bit(repeat_flag);
    }
    set_script_flag_bit(source_flag);
}
