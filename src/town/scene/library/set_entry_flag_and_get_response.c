#include "common.h"
#include "town/scene/library_scene_data.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"

/* Call set_indexed_choice_flag, then return the address of library_entry_flag_response. */
u8 *set_entry_flag_and_get_response(SceneObjectSet *set, s32 entry_index) {
    set_indexed_choice_flag(set, entry_index);
    return library_entry_flag_response;
}
