#include "common.h"
#include "town/scene/library_scene_data.h"
#include "town/scene/flags.h"
#include "town/scene.h"
#include "town/scene/entry_requests.h"

/* Call set_indexed_entry_flag, then return the address of library_entry_flag_response. */
s32 *set_entry_flag_and_get_response(SceneObjectSet *first_input, s32 second_input) {
    set_indexed_entry_flag(first_input, second_input);
    return &library_entry_flag_response;
}
