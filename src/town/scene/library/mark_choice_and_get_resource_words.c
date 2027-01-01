#include "common.h"
#include "town/scene/event/dispatch_resources.h"
#include "town/scene/resource.h"
#include "town/scene/flags.h"
#include "town/scene.h"

/* Call set_indexed_choice_flag, then return scene_flagged_resource_words. */
u8 *mark_choice_and_get_resource_words(SceneObjectSet *set, s32 entry_index) {
    set_indexed_choice_flag(set, entry_index);
    return scene_flagged_resource_words;
}
