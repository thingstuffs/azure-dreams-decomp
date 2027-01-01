#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"

#include "town/scene/record_actions.h"
#include "town/scene.h"
#include "town/scene/flags.h"

/*
 * Sets the indexed choice's script flag and returns one only while F_s24_door_open has a nonzero
 * script flag mask.
 */
s32 set_entry_flag_if_s24_door_open(SceneObjectSet *set, s32 entry_index) {
    if (get_script_flag_mask(F_s24_door_open) != 0) {
        set_indexed_choice_flag(set, entry_index);
        return 1;
    }
    return 0;
}
