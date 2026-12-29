#include "engine/window/attached_message_window.h"
#include "engine/object/render_words.h"
#include "slus/window_node_list_data.h"

#include "common.h"
#include "engine/object.h"

WindowPoint attached_window_default_page = { 0x3E0, 0x1DE };
WindowSize attached_window_default_texture_size = { 0x30, 0x10 };


/* Registers an attached message-window node with fade, drawing and update callbacks and variant data. */
void initialize_attached_message_window_node(ObjectNodeHeader *node_storage, WindowModel *attached_object, WindowObjectBody *parent, s16 object_id, ScriptController *owner)
{
    s32 color;
    ObjectNodeHeader *node;
    AttachedMessageWindowBody *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    node = initialize_runtime_node_storage(0x11, node_storage, SCENE_NODE_WORDS,
                                           &window_node_list_storage.task.header.next);
    node->update_callback = dispatch_window_fade_and_update_extents;
    register_node(node, draw_linked_sprite_nodes);

    object = NODE_BODY(node);
    position = node->position;
    sprite = node->sprite;
    object->head.parent = &parent->head;
    object->head.active = 1;
    object->head.index = object_id;

    init_unit_scale_record(attached_object, parent->head.draw.render.model);

    object->head.draw.render.model = attached_object;
    object->head.draw.render.image = 0;
    object->head.draw.render.draw_callback = draw_window_rects;
    copy_window_params(&object->head.draw, &attached_node_default_parameters);
    prepend_embedded_object_node(owner, &object->head);

    color = COLOR_NEUTRAL;
    object->head.draw.textured.page = attached_window_default_page;
    object->handler = install_speaker_name_plate_handler;
    object->head.draw.textured.texture_size = attached_window_default_texture_size;
    position->x.w.i = 0;
    sprite->color.word = color;
    sprite->source = attached_node_default_render_data;
    sprite->frame_entry = 0;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    object->owner = owner;
    object->speaker_id = owner->speaker_id;
    object->head.draw.render.model->translation.vy =
        attached_window_y_translations[object->owner->window_mode];
}
