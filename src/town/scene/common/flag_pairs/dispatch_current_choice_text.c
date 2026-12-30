#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/flags.h"

#include "town/scene/object.h"
#include "town/data.h"

/* Call the current choice's text function with its set, choice index and scene slot. */
void dispatch_current_choice_text(void) {
    s32 set_id = town_scene_root->object_set_index;
    u8 choice_index = installed_object_sets[set_id].flags;

    installed_object_sets[set_id].choices.rows[choice_index].text(&installed_object_sets[set_id], choice_index,
                                                                  town_scene_root->slot);
}
