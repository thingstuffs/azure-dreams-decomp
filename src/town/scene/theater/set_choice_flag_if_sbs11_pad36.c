#include "script_symbols.h"
#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/player/state.h"

/* If F_sbs11_pad36 is set, sets the script flag of the entry and returns 1, else returns 0. */
s32 set_choice_flag_if_sbs11_pad36(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_sbs11_pad36) != 0) {
        set_indexed_choice_flag(set, entry_index);
        return 1;
    }
    return 0;
}
