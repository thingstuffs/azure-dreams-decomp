#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene.h"




/* Apply a choice: if the set passes its flag check, set the row's script flag, clear the set's flag and return 1;
 * else return 0. */
s32 apply_choice_flag_if_unblocked(SceneObjectSet *set, s32 entry_index) {
    if (check_record_flag_if_unblocked(set) != 0) {
        set_script_flag_bit(set->choices.rows[entry_index].script_flag);
        clear_script_flag_bit(set->entry_flag);
        return 1;
    }
    return 0;
}
