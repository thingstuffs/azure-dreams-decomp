#include "town/scene/flags.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Runs the game-clear setup when Ft_game_clr is set, then forwards the target and value to apply_choice_flag_if_entry_flagged. */
s32 apply_flagged_choice_with_game_clear_step(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ft_game_clr) != 0) {
        func_80016A78();
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
