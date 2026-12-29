#include "town/person/four_slot_object_owner_g00628.h"
#include "shared/object_node.h"

void advance_storage_open_ramp(StorageMenuObject *object)
{
    object->links.display->scale_y = (object->open_step << 12) / 5;
    object->open_step++;
    if (object->open_step >= 6) {
        NODE_HEADER(object)->update_callback = update_storage_cursor_and_fade_indicators;
    }
}
