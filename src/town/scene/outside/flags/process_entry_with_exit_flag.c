#include "town/scene.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"


/* Apply the entry's flag while exit flag 0x138E is set, then process its values. */
s32 apply_choice_marking_when_selfy_rescued(SceneObjectSet *set, s32 entry_index)
{
    if (get_script_flag_mask(0x138E) != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_unblocked(set, entry_index);
}
