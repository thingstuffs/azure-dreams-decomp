#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene.h"

/* Forward an object and its entry index to apply_choice_flag_if_entry_flagged. */
s32 forward_scene_entry_index_a(SceneObjectSet *set, s32 entry_index) {
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
