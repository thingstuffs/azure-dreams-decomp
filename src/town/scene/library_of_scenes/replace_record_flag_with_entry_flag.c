#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "town/scene.h"


/* Clear the set's entry flag, set the indexed row's script flag and return 1. */
s32 replace_record_flag_with_entry_flag(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(set->entry_flag);
    set_script_flag_bit(set->choices.rows[entry_index].script_flag);
    return 1;
}
