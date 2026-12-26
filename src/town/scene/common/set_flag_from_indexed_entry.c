#include "town/player/state.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town/scene.h"
#include "town/scene/object.h"

/* Set the script flag named by the indexed entry's identifier. */
void set_flag_from_indexed_entry(SceneObjectSet *set, s32 entry_index) {
    set_script_flag_bit(set->choices.rows[entry_index].script_flag);
}
