#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/scene.h"


// If the set's entry flag is set, moves it to the chosen row's script flag and returns 1; else returns 0.
s32 apply_choice_flag_if_entry_flagged(SceneObjectSet *set, s32 entryIndex)
{
    s32 processed;

    if (get_script_flag_mask(set->entry_flag) == 0) {
        processed = 0;
    } else {
        set_script_flag_bit(set->choices.rows[entryIndex].script_flag);
        clear_script_flag_bit(set->entry_flag);
        processed = 1;
    }
    return processed;
}
