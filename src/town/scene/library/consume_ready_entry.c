#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/event.h"
#include "town/scene/flags.h"
#include "town/scene/state_data.h"
#include "town/scene.h"

/* Call set_indexed_choice_flag when the current entry byte is at least two, then clear it and return success. */
s32 consume_ready_entry(SceneObjectSet *set, s32 choice_index) {
    if (town_scene_root->event_data[town_scene_root->entry_index].status.ready_count < 2) {
        return 0;
    }
    set_indexed_choice_flag(set, choice_index);
    town_scene_root->event_data[town_scene_root->entry_index].status.ready_count = 0;
    return 1;
}
