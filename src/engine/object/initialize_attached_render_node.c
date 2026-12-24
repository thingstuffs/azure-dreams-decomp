#include "engine/window/attached_message_window.h"
#include "engine/object/render_words.h"
#include "slus/window_node_list_data.h"

#include "common.h"
#include "engine/object.h"

WindowPoint attached_node_initial_word_14 = { 0x3E0, 0x1DE };
WindowSize attached_node_initial_word_18 = { 0x30, 0x10 };


/* Registers an attached message-window node with fade, drawing and update callbacks and variant data. */
void initialize_attached_message_window_node(ObjectNodeHeader *node_storage, WindowModel *attached_object, WindowObjectBody *parent, s16 object_id, ScriptController *owner)
{
    s32 color;
    ObjectNodeHeader *node;
    AttachedMessageWindowBody *object;
    ObjectPosition *aux_state;
    SpriteFrameState *render_state;

    node = initialize_runtime_node_storage(0x11, node_storage, 0x49, &window_node_list_storage);
    node->update_callback = dispatch_window_fade_and_update_extents;
    register_node(node, draw_linked_sprite_nodes);

    object = NODE_BODY(node);
    aux_state = node->position;
    render_state = node->sprite;
    object->parent_window = parent;
    object->active = 1;
    object->object_id = object_id;

    init_unit_scale_record(attached_object, parent->render.model);

    object->draw.render.model = attached_object;
    object->draw.render.image = 0;
    object->draw.render.draw_callback = draw_window_rects;
    copy_window_params(&object->draw, &attached_node_default_parameters);
    prepend_embedded_object_node(owner, object);

    color = COLOR_NEUTRAL;
    object->draw.textured.page = attached_node_initial_word_14;
    object->handler = install_speaker_name_plate_handler;
    object->draw.textured.texture_size = attached_node_initial_word_18;
    aux_state->x.w.i = 0;
    render_state->color.word = color;
    render_state->source = attached_node_default_render_data;
    render_state->frame_entry = 0;
    render_state->frame_index = 0;
    render_state->frame_ticks = 0;
    object->owner = owner;
    object->speaker_id = owner->camera_target_slot;
    object->draw.render.model->translation_y =
        attached_node_variant_data[object->owner->mode];
}
