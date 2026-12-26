#include "common.h"
#include "town/scene/data_access.h"
#include "town.h"


/* Stores the supplied value in D_8001E960. */
void set_scene_handler_value_e(s32 handler_value) {
    scene_handler_e_value = handler_value;
}
