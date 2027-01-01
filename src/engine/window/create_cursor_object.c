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

/* Creates a window's cursor sprite, placed by the message controller's mode. */
void create_cursor_object(ObjectNodeHeader *task_buffer, WindowModel *model, WindowOverlayBody *window, s16 child_index,
                          struct ScriptController *owner) {
    WindowCursorBody *cursor;
    SpriteFrameState *render_data;
    ObjectNodeHeader *task;

    task = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, task_buffer, SCENE_NODE_WORDS,
                                     &window_node_list_storage.task.header.next);
    task->update_callback = update_cursor_callback;
    register_node(task, &draw_linked_sprite_nodes);
    cursor = NODE_BODY(task);
    render_data = task->sprite;
    cursor->head.parent = &window->head;
    cursor->head.active = 1;
    cursor->head.index = child_index;
    init_unit_scale_record(model, window->head.draw.render.model);
    cursor->head.draw.render.model = model;
    model->ordering_depth = 6;
    cursor->head.draw.render.model->offset.vx = 268;
    cursor->head.draw.render.model->offset.vy =
        cursor_mode_y_offsets[window->message->controller->window_mode];
    cursor->head.draw.render.image = NULL;
    cursor->head.draw.render.draw_callback = NULL;
    prepend_embedded_object_node(owner, &cursor->head);
    render_data->color.word = COLOR_NEUTRAL;
    select_record_entry_and_value(render_data, &cursor_sprite_source, 0);
}
