#include "shared/object_node.h"
#include "common.h"
#include "town/map/resource.h"
#include "town/map.h"

/* Allocate a building object, install the texture and palette update, and clear its tick and selection kind. */
void create_building_resource_object(void) {
    ObjectNodeHeader *object;
    BuildingSelectionHandlerBody *body;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        body = NODE_BODY(object);
        object->update_callback = advance_building_texture_and_palette;
        body->animation_tick.s = 0;
        body->selection_kind = 0;
    }
}
