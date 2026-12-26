#include "common.h"

#include "engine/message.h"
#include "engine/node.h"
#include "engine/script/vm.h"
#include "engine/window/message.h"
#include "engine/window/choice_info.h"
#include "engine/window.h"
#include "sdk/libgpu.h"
#include "slus/data.h"
#include "slus/window_node_list_data.h"
#include "engine/object.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Link the menu overlay to the window, clear the image and select the mode-specific draw parameters. */
void create_window_overlay_object(ObjectNodeHeader *node_addr, WindowModel *display, MessageWindowImage *image, WindowObjectBody *parent,
                                  s32 option, ScriptController *owner) {
    ObjectNodeHeader *node;
    WindowOverlayBody *overlay;
    SpriteFrameState *render_data;
    MessageWindow *message;

    node = initialize_runtime_node_storage(0x11, node_addr, 0x49, &window_node_list_storage.task.header.next);
    node->update_callback = update_window_state;
    register_node(node, draw_linked_sprite_nodes);

    overlay = NODE_BODY(node);
    render_data = node->sprite;
    overlay->head.parent = &parent->head;
    overlay->head.active = 1;
    overlay->head.index = option;
    ClearImage(&image->rect, 0, 0, 0);

    init_unit_scale_record(display, parent->head.draw.render.model);
    overlay->head.draw.render.model = display;
    overlay->head.draw.render.image = image;
    overlay->head.draw.render.draw_callback = draw_window_rects;
    copy_window_params(&overlay->head.draw, window_overlay_parameter_template);
    prepend_embedded_object_node(owner, &overlay->head);

    overlay->handler = scroll_window_y;
    message = &owner->window;
    render_data->color.word = COLOR_NEUTRAL;
    render_data->source = window_overlay_default_render_data;
    render_data->frame_entry = 0;
    render_data->frame_index = 0;
    render_data->frame_ticks = 0;
    overlay->message = message;

    overlay->head.draw.textured.size.height = window_overlay_field_12_values[message->controller->mode];
    overlay->head.draw.solid.size.height = window_overlay_field_2e_values[message->controller->mode];
    overlay->head.draw.solid.texture_size.height = window_overlay_field_36_values[message->controller->mode];
    copy_window_offset_rectangle(&overlay->head.draw.textured, overlay->message);
    render_data->source = window_overlay_render_variants[message->controller->mode];
    overlay->head.draw.render.model->translation_y =
        window_overlay_model_values[message->controller->mode];
}
