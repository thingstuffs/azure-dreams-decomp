#include "script_symbols.h"
#include "common.h"
#include "town.h"
#include "town/scene/object.h"
#include "town/player.h"
#include "town/player/state.h"
#include "town/scene.h"

/* Clears F_sbs34_pad15, conditionally sets the object's entry_flag and passes the object to process_checked_entry. */
s32 process_entry_with_listed_flag(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(F_sbs34_pad15);
    if ((record_value_table_contains(5) != 0) || (town_pair_table_has_first(5) != 0)) {
        set_script_flag_bit(set->entry_flag);
    }
    return process_checked_entry(set, entry_index);
}
