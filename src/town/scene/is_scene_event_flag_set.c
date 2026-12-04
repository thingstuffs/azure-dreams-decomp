#include "common.h"
#include "town/scene/script_hooks.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/player/state.h"

/* Queries the script flag identified by scene_event_test_id. */
s32 is_scene_event_flag_set(void) {
    return get_script_flag_mask(scene_event_test_id);
}
