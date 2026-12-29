/* Scene transition helpers from the resident collector. */
#include "engine/scene.h"
#include "slus.h"
#include "slus/resource_transition_task.h"

/* Clear the first word of the global state. */
void clear_card_server_initialized_flag(void) {
    card_server_initialized = 0;
}

/* Create an object task with mode zero. */
struct ObjectNodeHeader *create_resource_transition_for_descriptor_check(struct ObjectNodeHeader *object)
{
    return scene_create_resource_transition(object, 0);
}

/* Create an object task with mode one. */
struct ObjectNodeHeader *create_resource_transition_card(struct ObjectNodeHeader *object) {
    return scene_create_resource_transition(object, 1);
}

/* Create an object task with mode two and return it. */
struct ObjectNodeHeader *create_resource_transition_task(struct ObjectNodeHeader *owner)
{
    return scene_create_resource_transition(owner, 2);
}
