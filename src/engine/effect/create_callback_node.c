#include "common.h"

#include "engine/effect.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "slus/data.h"
#include "engine/node/scene_slot.h"

/* Create the fade manager node in its static storage, install its step runner, and clear its step. */
void create_fade_manager_node(void) {
    ObjectNodeHeader *node;
    FadeManagerBody *manager;

    node = initialize_scene_object_in_buffer(0x15, &callback_node_storage, SCENE_NODE_WORDS);
    node->update_callback = &update_fade_manager;
    manager = NODE_BODY(node);
    manager->step = 0;
}
