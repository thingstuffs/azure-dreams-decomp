#include "script_symbols.h"
#include "common.h"
#include "town/player/state.h"
#include "town/scene.h"

extern void func_80016A78(void);

/* Runs the game-clear setup when Ft_game_clr is set, then forwards the target and value to process_checked_entry. */
void process_entry_after_game_clear_a(TownObjectSet *target, s32 value) {
    if (get_script_flag_mask(Ft_game_clr) != 0) {
        func_80016A78();
    }
    process_checked_entry(target, value);
}
