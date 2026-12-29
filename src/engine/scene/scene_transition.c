/* Reset the card server flag and create resource transitions by callback index. */
#include "engine/scene.h"
#include "slus.h"
#include "slus/resource_transition_task.h"

/* Clear the card server initialization flag. */
void clear_card_server_initialized_flag(void) {
    card_server_initialized = 0;
}

/* Create a resource transition using callback 0. */
struct ObjectNodeHeader *create_resource_transition_for_descriptor_check(struct ObjectNodeHeader *object)
{
    return scene_create_resource_transition(object, 0);
}

/* Create a resource transition using callback 1. */
struct ObjectNodeHeader *create_resource_transition_card(struct ObjectNodeHeader *object) {
    return scene_create_resource_transition(object, 1);
}

/* Return a resource transition using callback 2. */
struct ObjectNodeHeader *create_resource_transition_task(struct ObjectNodeHeader *owner)
{
    return scene_create_resource_transition(owner, 2);
}
