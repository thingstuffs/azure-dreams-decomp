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
void create_cursor_object(ObjectNodeHeader *task_buffer, WindowModel *model, WindowOverlayBody *window, s16 state_value, struct ScriptController *owner) {
    WindowCursorBody *state;
    SpriteFrameState *render_data;
    ObjectNodeHeader *task;

    task = initialize_runtime_node_storage(0x11, task_buffer, 0x49, &window_node_list_storage.task.header.next);
    task->update_callback = update_cursor_callback;
    register_node(task, &draw_linked_sprite_nodes);
    state = NODE_BODY(task);
    render_data = task->sprite;
    state->head.parent = &window->head;
    state->head.active = 1;
    state->head.index = state_value;
    init_unit_scale_record(model, window->head.draw.render.model);
    state->head.draw.render.model = model;
    model->ordering_depth = 6;
    state->head.draw.render.model->offset_x = 0x10C;
    state->head.draw.render.model->offset_y =
        cursor_variant_values[window->message->controller->mode];
    state->head.draw.render.image = 0;
    state->head.draw.render.draw_callback = 0;
    prepend_embedded_object_node(owner, &state->head);
    render_data->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(render_data, &cursor_sprite_source, 0);
}
