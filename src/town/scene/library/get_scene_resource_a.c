#include "common.h"
#include "town/scene/resource.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/library_scene_data.h"

/* Call set_indexed_entry_flag, then return the address of library_flagged_entry_script. */
u8 *mark_choice_and_get_library_script(SceneObjectSet *first_input, s32 second_input) {
    set_indexed_entry_flag(first_input, second_input);
    return library_flagged_entry_script;
}
