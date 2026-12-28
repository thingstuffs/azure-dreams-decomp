#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/event.h"
#include "town/scene.h"


/* Clear F_sbs11_pad25, set the entry's flag and return the result of applying the choice. */
s32 apply_entry_values_and_set_record_flag(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(F_sbs11_pad25);
    set_script_flag_bit(set->entry_flag);
    return apply_choice_flag_if_unblocked(set, entry_index);
}
