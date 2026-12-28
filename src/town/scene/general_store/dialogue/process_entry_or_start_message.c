#include "modules/town_ovl_3ef1c8.h"
#include "town/scene/dialogue.h"
#include "town/scene/event.h"
#include "town/scene.h"

/* Returns 1 if apply_choice_flag_if_entry_flagged accepts the row; else reserves town stream 0x11 and returns 0. */
s32 apply_flagged_choice_or_reserve_sequence(SceneObjectSet *set, s32 entry_index) {
    if (apply_choice_flag_if_entry_flagged(set, entry_index) != 0) {
        return 1;
    }
    invoke_callback_event_11();
    return 0;
}
