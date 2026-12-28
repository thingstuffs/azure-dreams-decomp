#include "shared/object_node.h"
#include "common.h"
#include "town/map/object.h"
#include "town/map.h"

/* Creates a map object whose update does nothing. */
void create_idle_map_object(void) {
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &no_op_map_callback;
    }
}
