#include "common.h"
#include "town/scene/resource.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"

/* Call set_indexed_choice_flag, then return the address of library_flagged_entry_script. */
u8 *mark_choice_and_get_library_script(SceneObjectSet *set, s32 entry_index) {
    set_indexed_choice_flag(set, entry_index);
    return library_flagged_entry_script;
}
