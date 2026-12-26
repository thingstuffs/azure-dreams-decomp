#include "common.h"
#include "town/scene/event/dispatch_resources.h"
#include "town/scene/resource.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Call set_indexed_entry_flag, then return scene_flagged_resource_words. */
s32 *get_scene_resource_b(SceneObjectSet *first_input, s32 second_input) {
    set_indexed_entry_flag(first_input, second_input);
    return scene_flagged_resource_words;
}
