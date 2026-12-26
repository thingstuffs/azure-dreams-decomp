#include "common.h"
#include "town/player.h"
#include "town/player/script_flags.h"
#include "town/scene/record_actions.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Set the indexed entry flag using its identifier and entry pointer. */
void set_indexed_entry_flag(SceneObjectSet *set, s32 entry_index) {
    set_script_flag_bit(set->choices.rows[entry_index].script_flag);
}
