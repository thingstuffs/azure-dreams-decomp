#include "shared/entity.h"
/* Creates a sequence of indexed objects from copied position data and preset state references. */
#include "town/menu/indexed_object_state_g00569.h"
#include "shared/object_node.h"
#include "town/menu.h"
#include "town/menu/randomized_effect_motion_g00570.h"
#include "town/menu/state_callbacks_api.h"

/* Lowers the third coordinate by 0x240000 and creates up to twelve indexed objects, stopping on failure. */
void spawn_randomized_motion_burst(ObjectPosition *origin) {
    ObjectPosition adjustedInput;
    s32 variant;

    adjustedInput.x.v = origin->x.v;
    adjustedInput.y.v = origin->y.v;
    adjustedInput.z.v = origin->z.v - 0x240000;

    for (variant = 0; variant < 12; variant++) {
        if (create_scattered_motion_object(&adjustedInput, variant) == NULL) {
            break;
        }
    }
}

/* Creates an object at the origin that will set up scattered motion for the given variant; returns it, or 0 if none
 * could be allocated. */
ObjectNodeHeader *create_scattered_motion_object(ObjectPosition *origin, s32 variant) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    RandomizedEffectMotionBody *body;

    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == NULL) {
        return NULL;
    }
    position = object->position;
    position->x.v = origin->x.v;
    position->y.v = origin->y.v;
    position->z.v = origin->z.v;
    object->update_callback = invoke_motion_burst_callback;
    body = NODE_BODY(object);
    body->callback = init_scattered_effect_sprite;
    body->variant = variant;
    return object;
}
