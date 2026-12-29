#include "common.h"
#include "town/scene/choice_data.h"
#include "town/scene.h"



/* Returns the default response of the current scene choice; the arguments are not used. */
void *get_current_choice_default_response(struct SceneObjectSet *unused_set, s32 unused_index, s32 unused_selector) {
    s32 index = scene_choice_index;
    return choice_default_response_pointers[index];
}
