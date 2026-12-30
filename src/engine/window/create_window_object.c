#include "engine/window/create_window_object.h"
#include "engine/window/cursor_body.h"
#include "slus/window_node_list_data.h"
#include "shared/entity.h"
#include "engine/message.h"
#include "engine/window.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/direction.h"

/* Registers a window node, attaches it to its owner, and initializes its model, transform and appearance. */
void create_window_object(ObjectNodeHeader *object_addr, WindowModel *model, ScriptController *controller) {
    WindowObjectBody *window;
    ObjectPosition *transform;
    SpriteFrameState *appearance;
    ObjectNodeHeader *object;

    object = init_runtime_node_storage(NODE_WITH_PLAIN_SPRITE, object_addr, SCENE_NODE_WORDS,
                                       &window_node_list_storage.task.header.next);
    current_window_object = object;
    object->update_callback = invoke_window_object_callback;
    register_node(object, &draw_linked_sprite_nodes);
    transform = object->position;
    appearance = object->sprite;
    init_unit_scale_record(model, NULL);
    window = NODE_BODY(object);
    window->head.draw.render.model = model;
    model->ordering_depth = 6;
    window->head.draw.render.model->offset.vx = 0;
    window->head.draw.render.model->rotation.vx = ANGLE_QUARTER_TURN;
    window->head.draw.render.image = NULL;
    window->head.draw.render.draw_callback = NULL;
    prepend_embedded_object_node(controller, &window->head);
    window->handler = init_window_object;
    transform->x.w.i = -134;
    transform->y.w.i = 120;
    transform->z.w.i = 512;
    appearance->color.word = COLOR_NEUTRAL;
    appearance->source = &window_default_render_data[0];
    appearance->frame_entry = NULL;
    appearance->frame_index = 0;
    appearance->frame_ticks = 0;
    window->controller = controller;
    window->head.draw.render.model->offset.vy =
        window_mode_y_offsets[controller->window_mode];
    appearance->source =
        window_variant_render_data[window->controller->window_mode];
}
ObjectNodeHeader *current_window_object = NULL;
