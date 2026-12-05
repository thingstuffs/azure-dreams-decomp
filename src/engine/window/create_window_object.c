#include "slus/owned_80035484.h"
#include "slus/window_node_list_data.h"
#include "shared/entity.h"
#include "engine/message.h"
#include "engine/window.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

/* Registers a window node, attaches it to its owner, and initializes its model, transform and appearance. */
void create_window_object(void *object_addr, WindowModelPrefix *model, ScriptController *config) {
    S_func_80035484_1 *state;
    ObjectPosition *transform;
    SpriteFrameState *appearance;
    ObjectNodeHeader *object;

    object = initialize_runtime_node_storage(0x11, object_addr, 0x49, &window_node_list_storage);
    current_window_object = object;
    object->update_callback = invoke_window_object_callback;
    register_node(object, &draw_linked_sprite_nodes);
    transform = object->position;
    appearance = object->sprite;
    init_unit_scale_record(model, 0);
    state = NODE_BODY(object);
    state->model = model;
    model->unk_60 = 6;
    state->model->unk_10 = 0;
    state->model->rotation_x = 0x400;
    state->unk_04 = 0;
    state->unk_08 = 0;
    prepend_embedded_object_node(config, state);
    state->initialize = init_window_object;
    transform->x.w.i = -0x86;
    transform->y.w.i = 0x78;
    transform->z.w.i = 0x200;
    appearance->color.word = 0x808080;
    appearance->source = &window_default_render_data[0];
    appearance->frame_entry = 0;
    appearance->frame_index = 0;
    appearance->frame_ticks = 0;
    state->controller = config;
    state->model->unk_14 =
        window_variant_model_values[config->mode];
    appearance->source =
        window_variant_render_data[state->controller->mode];
}
void * current_window_object = 0;
