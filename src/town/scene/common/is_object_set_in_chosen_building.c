#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"

/* Whether the object set stands in the building that choose_event_building stored; six bits of its flags are the building. */
s32 is_object_set_in_chosen_building(SceneObjectSet *set) {
    GameState *game = town_scene_root->town_state;
    s32 building_number = (set->flags >> OBJECT_SET_GROUP_SHIFT) & OBJECT_SET_GROUP_MASK;

    return game->town_progress[0].progress.value == building_number;
}
