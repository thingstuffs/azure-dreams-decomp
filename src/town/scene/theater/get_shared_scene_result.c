#include "common.h"
#include "town/scene/entry_requests.h"
#include "town.h"
#include "town/scene/theater_event_data.h"

/* Returns a pointer to theater_in_region_response. */
u8 *get_shared_scene_result(void) {
    return theater_in_region_response;
}
