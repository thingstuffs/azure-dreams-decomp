#include "common.h"
#include "town/scene.h"
#include "town/scene/paired_scene_data.h"

/* Returns a pointer to paired_scene_shared_choice_response. */
u8 *get_shared_choice_response(void) {
    return paired_scene_shared_choice_response;
}
