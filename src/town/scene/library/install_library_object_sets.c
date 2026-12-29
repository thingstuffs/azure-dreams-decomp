#include "common.h"
#include "town/scene/hooks/entry_buffer_data.h"
#include "town/scene/milestone_rewards.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"

/* Makes the object sets of the library the active ones. */
void install_library_object_sets(void) {
    library_active_object_sets = library_object_sets;
}
