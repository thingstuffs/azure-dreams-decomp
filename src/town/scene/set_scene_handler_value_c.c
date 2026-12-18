#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"
#include "town/data.h"


/* Stores the supplied value in scene_stored_handler_value. */
void set_scene_handler_value_c(s32 handler_value) {
    scene_stored_handler_value = handler_value;
}
