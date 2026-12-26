#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/theater_event_data.h"


/* Returns the response for a player inside the target region, or the one for a player outside it. */
void *get_scene_result_address(SceneObjectSet *unused_set, s32 unused, s32 unused_entry_index) {
    if (is_player_in_target_region() != 0) {
        return theater_in_region_response;
    }
    return theater_out_of_region_response;
}
