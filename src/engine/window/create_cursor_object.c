#include "engine/window/cursor_source.h"
#include "engine/window/cursor_body.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"

#include "records/Rec_D_80081FDC.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/node.h"
#include "slus.h"
#include "slus/data.h"
#include "slus/window_node_list_data.h"
#include "engine/window.h"
#include "engine/object.h"






/* Initializes and links a task, then sets up its source record, state, and rendering data. */
void create_cursor_object(void *task_buffer, Rec_D_80081FDC *record, WindowOverlayBody *window, s16 state_value, void *setup_arg) {
    WindowCursorSource *cursor_source = &window->source;
    MessageWindow *message;
    WindowCursorBody *state;
    SpriteFrameState *render_data;
    ObjectNodeHeader *task;
    s16 *variant_table;

    task = initialize_runtime_node_storage(0x11, task_buffer, 0x49, &window_node_list_storage);
    task->update_callback = update_cursor_callback;
    register_node(task, &draw_linked_sprite_nodes);
    state = NODE_BODY(task);
    render_data = task->sprite;
    state->script = cursor_source;
    state->enabled = 1;
    state->cursor_offset = state_value;
    init_unit_scale_record(record, cursor_source->initial_value);
    state->render.model = record;
    record->unk_60 = 6;
    state->render.model->unk_10 = 0x10C;
    variant_table = (s16 *)&cursor_variant_values;
    message = window->message;
    state->render.model->unk_14 =
        variant_table[message->controller->mode];
    state->render.field_04 = 0;
    state->render.draw_callback = 0;
    prepend_embedded_object_node(setup_arg, state);
    render_data->color.word = 0x808080;
    select_record_entry_and_value(render_data, &cursor_sprite_source, 0);
}
