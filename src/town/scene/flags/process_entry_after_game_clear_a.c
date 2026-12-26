#include "town/scene/flags.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Runs the game-clear setup when Ft_game_clr is set, then forwards the target and value to process_checked_entry. */
s32 process_entry_after_game_clear_a(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ft_game_clr) != 0) {
        func_80016A78();
    }
    return process_checked_entry(set, entry_index);
}
