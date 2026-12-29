#include "script_symbols.h"
#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"

/* Set the current object set's flag if Ft_s07_mia_bikou_end is set. Then try to set the chosen row's flag and clear
 * its set's flag. */
s32 apply_entry_mia_bikou_end(SquareSceneEntry *entry, s32 entry_index) {
    if (get_script_flag_mask(Ft_s07_mia_bikou_end) != 0) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_unblocked(entry, entry_index);
}
