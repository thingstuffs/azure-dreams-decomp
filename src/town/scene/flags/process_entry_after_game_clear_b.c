#include "script_symbols.h"
#include "common.h"
#include "town/scene/flags.h"
#include "town/player/state.h"
#include "town/scene.h"

/* If flag 0x3EC is set, call func_800178D0 first; then return func_80017978(target, value) to the choice predicate caller. */
s32 process_entry_after_game_clear_b(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(Ft_game_clr) != 0) {
        func_800178D0();
    }
    return process_checked_entry(set, entry_index);
}
