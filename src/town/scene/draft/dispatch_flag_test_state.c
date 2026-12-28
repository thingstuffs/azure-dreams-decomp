#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"
#include "town/data.h"

/* Dispatch the selected state callback with the current context value. */
void dispatch_current_choice_text(void) {
    s32 set_id = town_scene_root->object_set_index;
    u8 state_index = installed_object_sets[set_id].flags;

    installed_object_sets[set_id].choices.rows[state_index].text(&installed_object_sets[set_id], state_index, town_scene_root->slot);
}
