#include "common.h"
#include "engine/script.h"
#include "town/map/object.h"
#include "shared/object_node.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"

/* extern */


/* Initialize the object value and handler when service_script_controller returns zero. */
void select_title_handler_when_script_idle(MapSecondaryCallbackState *object, ObjectNodeHeader *value_1, s32 value_2, s32 value_3) {
    if (service_script_controller() == 0) {
        object->current_z = 0x400;
        object->select_title = select_title_object_handler;
    }
}
