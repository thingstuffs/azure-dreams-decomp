#include "engine/window/cursor_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"

#include "engine/window/model.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/node.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/window_node_list_data.h"
#include "engine/window.h"
#include "engine/object.h"

/* Initializes and links a task, then sets up its source record, state, and rendering data. */
void create_cursor_object(ObjectNodeHeader *task_buffer, WindowModel *record, WindowOverlayBody *window, s16 state_value, struct ScriptController *owner) {
    MessageWindow *message;
    WindowCursorBody *state;
    SpriteFrameState *render_data;
    ObjectNodeHeader *task;

    task = initialize_runtime_node_storage(0x11, task_buffer, 0x49, &window_node_list_storage);
    task->update_callback = update_cursor_callback;
    register_node(task, &draw_linked_sprite_nodes);
    state = NODE_BODY(task);
    render_data = task->sprite;
    state->overlay = window;
    state->enabled = 1;
    state->cursor_offset = state_value;
    init_unit_scale_record(record, window->draw.render.model);
    state->render.model = record;
    record->ordering_depth = 6;
    state->render.model->offset_x = 0x10C;
    message = window->message;
    state->render.model->offset_y =
        cursor_variant_values[message->controller->mode];
    state->render.image = 0;
    state->render.draw_callback = 0;
    prepend_embedded_object_node(owner, state);
    render_data->color.word = 0x808080;
    select_record_entry_and_value(render_data, &cursor_sprite_source, 0);
}
