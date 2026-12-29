#include "common.h"
#include "shared/game_state.h"
#include "shared/object_node.h"
#include "shared/object_index_slots.h"

#include "engine/message.h"
#include "engine/message/data.h"
#include "engine/scene.h"
#include "engine/window.h"
#include "sdk/libc.h"
#include "slus/window_node_list_data.h"

/* Sets up the message window task: clears object slots and script variables, sets the text speed and leaves the
 * window inactive. */
void initialize_message_window_runtime_task(void)
{
    ObjectNodeHeader *task;
    MessageWindowLinks *links;
    ScriptController *controller;
    ScriptController *linked_controller;
    u8 *default_script;
    s32 index;

    task = initialize_scene_object_in_buffer(0, &window_node_list_storage, SCENE_NODE_WORDS);
    links = NODE_BODY(task);
    task->update_callback = sync_message_window_state;
    links->controller = &runtime_script_state;
    links->window = &runtime_script_state.window;

    for (index = 0; index < 107; index++) {
        memset(&object_index_slots[index], 0, sizeof(object_index_slots[index]));
    }

    for (index = 15; index >= 0; index--) {
        runtime_script_state.script_data.variables[index] = 0;
    }

    do {
        controller = &runtime_script_state;
    } while (0);
    default_script = message_window_default_script;
    controller->script_data.default_script = default_script;
    controller->script_start = 0;
    linked_controller = links->controller;
    linked_controller->text_speed = GAME_STATE->message_speed;
    init_message_window(links->controller, 3);
    links->window->skip_disabled = 0;
    links->window->active = 0;
    links->window->previous_active = links->window->active;
}
