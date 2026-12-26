#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/event.h"
#include "town/scene.h"


/* Apply operation 0x5BC and the record code, then dispatch the record and context; returns the dispatch result to the choice predicate caller. */
s32 apply_entry_values_and_set_record_flag(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(F_sbs11_pad25);
    set_script_flag_bit(set->entry_flag);
    return apply_selected_entry_values(set, entry_index);
}
