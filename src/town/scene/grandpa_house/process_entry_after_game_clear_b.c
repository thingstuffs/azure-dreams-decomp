#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Calls set_current_entry_script_flag if the game has been cleared, then returns what
 * apply_choice_flag_if_entry_flagged does for the row. */
s32 apply_flagged_choice_after_game_clear_step(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ft_game_clr) != 0) {
        set_current_entry_script_flag();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
