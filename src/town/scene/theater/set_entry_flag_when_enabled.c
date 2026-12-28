#include "town/scene.h"
#include "town/player.h"
#include "town/scene/flags.h"
#include "town/player/state.h"


/* Set the indexed entry flag while the fixed script flag is enabled. */
s32 set_choice_flag_if_sbs11_pad36(SceneObjectSet *set, s32 entry_index)
{
    if (get_script_flag_mask(0x5C7) != 0) {
        set_indexed_entry_flag(set, entry_index);
        return 1;
    }
    return 0;
}
