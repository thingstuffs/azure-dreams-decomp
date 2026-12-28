#include "town/data.h"
#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"


/* Store the supplied values in theater_saved_choice_row and theater_saved_choice_index. */
void store_scene_value_pair(SceneObjectSet *set, s32 choice_index) {
    theater_saved_choice_row = set;
    theater_saved_choice_index = choice_index;
}
