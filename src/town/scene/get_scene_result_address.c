#include "town/scene/record_queries.h"
#include "common.h"
#include "town/scene.h"
#include "town/scene/theater_event_data.h"


/* Returns the shared result address when the input check succeeds. */
void *get_scene_result_address(TownObjectSet *check_input_a, s32 check_input_b, s32 check_input_c) {
    if (lookup_with_override_fallback(check_input_a, check_input_b, check_input_c) != 0) {
        return theater_override_match_response;
    }
    return theater_override_miss_response;
}
