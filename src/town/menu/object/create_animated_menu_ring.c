#include "common.h"
#include "town/menu/motion.h"
#include "shared/object_node.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "town/menu/object.h"
#include "town/shop/position/update_position_displacement_dispatch_active_entity_handler_g01131.h"

/* Allocate an object, copy its initial data, and set its callbacks. */
ObjectNodeHeader *create_animated_menu_ring(ObjectPosition *source)
{
    ObjectNodeHeader *obj;
    MenuRingAnimationState *state;
    ObjectPosition *data;

    obj = allocate_list_node(0x10, &scene_object_list_anchor.next);
    if (obj == 0) {
        return 0;
    }

    data = obj->position;
    data->x.v = source->x.v;
    data->y.v = source->y.v;
    data->z.v = source->z.v;
    obj->update_callback = invoke_menu_motion_handler;
    state = (MenuRingAnimationState *)NODE_BODY(obj);
    state->update = initialize_animated_menu_ring;
    return obj;
}
