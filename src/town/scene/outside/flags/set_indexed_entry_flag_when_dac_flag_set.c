#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"

/* If Ftt_pad124 is set, flag the indexed choice and return 1. Otherwise return 0. */
s32 set_indexed_entry_flag_when_dac_flag_set(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ftt_pad124) != 0) {
        set_indexed_choice_flag(set, entry_index);
        return 1;
    }
    return 0;
}
