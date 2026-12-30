#include "common.h"
#include "shared/record_ptrs.h"
#include "town/player/script_flags.h"
#include "town/scene/flags.h"
#include "shared/town_root.h"
#include "town/scene.h"

#include "town/scene/object/active_sets.h"

/* Set the script flag of the current object set. 46 of the further places of this source clear the flag
 * instead. */
void set_current_entry_script_flag(void) {
    SceneObjectSet *set = &active_object_sets[town_scene_root->object_set_index];

    set_script_flag_bit(set->entry_flag);
}
