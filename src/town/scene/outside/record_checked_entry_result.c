#include "script_symbols.h"
#include "common.h"

#include "town/scene/entry_requests.h"
#include "town/player/script_flags.h"
#include "town/data.h"
#include "town/scene.h"

/* Return apply_choice_flag_if_entry_flagged's result, noting a failure in town_entry_check_zero and clearing Ftt_pad73 then. */
s32 record_checked_entry_result(SceneObjectSet *set, s32 entry_index) {
    s32 result;

    result = apply_choice_flag_if_entry_flagged(set, entry_index);
    if (result != 0) {
        town_entry_check_zero[0] = 0;
    } else {
        town_entry_check_zero[0] = 1;
        clear_script_flag_bit(Ftt_pad73);
    }
    return result;
}
