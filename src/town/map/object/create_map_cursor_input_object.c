#include "shared/object_node.h"
#include "common.h"
#include "town/map.h"
#include "town/map/object.h"

/* Creates the object that moves the map cursor by controller input. */
void create_map_cursor_input_object(void) {
    ObjectNodeHeader *object;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &update_map_cursor_from_input;
    }
}
