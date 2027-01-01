/* Reset the card server flag and create resource transitions by callback index. */
#include "engine/effect/resource_transition.h"
#include "engine/scene.h"
#include "slus.h"
#include "slus/resource_transition_task.h"

/* Clear the card server initialization flag. */
void clear_card_server_initialized_flag(void) {
    card_server_initialized = 0;
}

struct ObjectNodeHeader *create_resource_transition_for_descriptor_check(struct ObjectNodeHeader *object) {
    return scene_create_resource_transition(object, TRANSITION_FROM_TITLE);
}

struct ObjectNodeHeader *create_resource_transition_card(struct ObjectNodeHeader *object) {
    return scene_create_resource_transition(object, TRANSITION_FROM_SCENE_ANCHOR);
}

struct ObjectNodeHeader *create_resource_transition_task(struct ObjectNodeHeader *owner) {
    return scene_create_resource_transition(owner, TRANSITION_FROM_FLOOR_EXIT_PROMPT);
}
