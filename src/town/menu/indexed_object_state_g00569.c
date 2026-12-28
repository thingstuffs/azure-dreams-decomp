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
    s32 checkIndex;

    adjustedInput.x.v = origin->x.v;
    adjustedInput.y.v = origin->y.v;
    adjustedInput.z.v = origin->z.v - 0x240000;

    for (checkIndex = 0; checkIndex < 12; checkIndex++) {
        if (create_scattered_motion_object(&adjustedInput, checkIndex) == 0) {
            break;
        }
    }
}

/* Creates an object at the origin that will set up scattered motion for the given variant; returns it, or 0 if none
 * could be allocated. */
void *create_scattered_motion_object(ObjectPosition *origin, s32 initial_value)
{
    ObjectNodeHeader *object;
    ObjectPosition *object_data;
    RandomizedEffectMotionBody *body;

    object = allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    object_data = object->position;
    object_data->x.v = origin->x.v;
    object_data->y.v = origin->y.v;
    object_data->z.v = origin->z.v;
    object->update_callback = invoke_motion_burst_callback;
    body = NODE_BODY(object);
    body->callback = initialize_scattered_effect_sprite;
    body->variant = initial_value;
    return object;
}
