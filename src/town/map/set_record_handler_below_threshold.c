#include "common.h"
#include "engine/resource.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"
#include "town/map/camera.h"


/* Set the record parameter and handler when the global value check is below 0xE0000. */
void set_record_handler_below_threshold(MapSecondaryCallbackState *state) {
    ObjectPosition *base = &town_position_reference_state;

    if (estimate_vector_length(base->velocity_x.v, base->velocity_y.v) <= 0xDFFFF) {
        state->current_z = 0x400;
        state->select_title = select_title_object_handler;
    }
}
