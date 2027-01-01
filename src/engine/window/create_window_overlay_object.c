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
void create_window_overlay_object(ObjectNodeHeader *node_addr, WindowModel *display, MessageWindowImage *image,
                                  WindowObjectBody *parent, s32 child_index, ScriptController *owner) {
    ObjectNodeHeader *node;
    WindowOverlayBody *overlay;
    SpriteFrameState *render_data;
    MessageWindow *message;

    node = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, node_addr, SCENE_NODE_WORDS,
                                     &window_node_list_storage.task.header.next);
    node->update_callback = update_window_overlay;
    register_node(node, draw_linked_sprite_nodes);

    overlay = NODE_BODY(node);
    render_data = node->sprite;
    overlay->head.parent = &parent->head;
    overlay->head.active = 1;
    overlay->head.index = child_index;
    ClearImage(&image->rect, 0, 0, 0);

    init_unit_scale_record(display, parent->head.draw.render.model);
    overlay->head.draw.render.model = display;
    overlay->head.draw.render.image = image;
    overlay->head.draw.render.draw_callback = draw_window_rects;
    copy_window_params(&overlay->head.draw, window_overlay_parameter_template);
    prepend_embedded_object_node(owner, &overlay->head);

    overlay->handler = rotate_overlay_y_toward_zero;
    message = &owner->window;
    render_data->color.word = COLOR_NEUTRAL;
    render_data->source = window_overlay_default_render_data;
    render_data->frame_entry = NULL;
    render_data->frame_index = 0;
    render_data->frame_ticks = 0;
    overlay->message = message;

    overlay->head.draw.textured.size.height = window_overlay_textured_heights[message->controller->window_mode];
    overlay->head.draw.gradient.size.height = window_overlay_gradient_heights[message->controller->window_mode];
    overlay->head.draw.gradient.texture_size.height =
        window_overlay_gradient_texture_heights[message->controller->window_mode];
    copy_window_offset_rectangle(&overlay->head.draw.textured, overlay->message);
    render_data->source = window_overlay_render_variants[message->controller->window_mode];
    overlay->head.draw.render.model->translation.vy =
        window_overlay_y_translations[message->controller->window_mode];
}
