#include "common.h"
#include "town/menu/motion.h"
#include "shared/object_node.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "town/menu/object.h"
#include "town/shop/position/update_position_displacement_dispatch_active_entity_handler_g01131.h"

/* Allocate an expanding menu ring object at the origin; return it, or 0. */
ObjectNodeHeader *create_fading_ring(ObjectPosition *origin)
{
    ObjectNodeHeader *obj;
    MenuRingAnimationState *ring;
    ObjectPosition *position;

    obj = allocate_list_node(NODE_POSITION, &scene_object_list_anchor.next);
    if (obj == 0) {
        return 0;
    }

    position = obj->position;
    position->x.v = origin->x.v;
    position->y.v = origin->y.v;
    position->z.v = origin->z.v;
    obj->update_callback = invoke_body_update;
    ring = NODE_BODY(obj);
    ring->update = initialize_fading_ring;
    return obj;
}
